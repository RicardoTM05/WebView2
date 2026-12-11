/*
** Copyright (C) 2025 nstechbytes. All rights reserved.
*/

// Rainmeter plugin entry points (Initialize/Reload/Update/Finalize...), the Measure
// object and small shared helpers. Other areas live in:
//   Layout.cpp   - WebView bounds, DPI/zoom, clickthrough, child window handling
//   Input.cpp    - skin window subclass, Ctrl keyboard hook, drag handling
//   Events.cpp   - JS event dispatch (monitor, work area, drag payloads)
//   Commands.cpp - ExecuteBang, CallJS and the other section variables

#include "Plugin.h"
#include "Utils.h"
#include "PathUtils.h"
#include "../API/RainmeterAPI.h"
#include <ShlObj.h>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "version.lib")

static bool g_comInitialized = false;

wil::com_ptr_nothrow<ITypeLib> g_typeLib;

// Loads the type library embedded in this DLL straight from the module.
// Rainmeter calls plugins on its UI thread only, so no locking is needed.
static void EnsureTypeLib(void* rm)
{
	if (g_typeLib) return;

	HMODULE module = nullptr;
	if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		reinterpret_cast<LPCWSTR>(&EnsureTypeLib), &module))
	{
		RmLog(rm, LOG_ERROR, L"WebView2: Could not locate the plugin module to load its type library.");
		return;
	}

	wchar_t path[MAX_PATH];
	const DWORD len = GetModuleFileNameW(module, path, MAX_PATH);
	if (len == 0 || len >= MAX_PATH)
	{
		RmLog(rm, LOG_ERROR, L"WebView2: Could not resolve the plugin path to load its type library.");
		return;
	}

	const HRESULT hr = LoadTypeLibEx(path, REGKIND_NONE, &g_typeLib);
	if (FAILED(hr))
	{
		g_typeLib.reset();
		RmLogF(rm, LOG_ERROR, L"WebView2: Failed to load the embedded type library (HRESULT: 0x%08X). RainmeterAPI will be unavailable.", static_cast<unsigned>(hr));
	}
}

Measure::Measure()
{
	if (!g_comInitialized)
	{
		HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
		if (SUCCEEDED(hr) || hr == RPC_E_CHANGED_MODE)
			g_comInitialized = true;
	}
}

std::wstring GetHostName(const std::wstring& input, bool origin)
{
	std::wstring result;
	result.reserve(input.size());

	for (wchar_t ch : input)
	{
		if (origin && (ch == L'/' || ch == L'\\'))
		{
			break;
		}

		if ((ch >= L'a' && ch <= L'z') ||
			(ch >= L'A' && ch <= L'Z') ||
			(ch >= L'0' && ch <= L'9'))
		{
			result.push_back(ch);
		}
		else
		{
			result.push_back(L'-');
		}
	}

	result = ToLower(result) + L".rm";

	// Appending ".rm" avoids a 2 second delay before loading the virtual host.
	// More info: https://github.com/MicrosoftEdge/WebView2Feedback/issues/2381

	return result;
}

bool UriStartsWithOrigin(const wchar_t* uri, const std::wstring& origin)
{
	if (!uri || origin.empty()) return false;
	const size_t n = origin.length();
	if (_wcsnicmp(uri, origin.c_str(), n) != 0) return false;
	const wchar_t c = uri[n];
	return c == L'\0' || c == L'/' || c == L':' || c == L'?' || c == L'#';
}

bool IsLocalHostUrl(std::wstring_view url)
{
	const size_t schemeEnd = url.find(L"://");
	if (schemeEnd == std::wstring_view::npos)
		return false;

	const size_t hostBegin = schemeEnd + 3;

	// IPv6 addresses are enclosed in brackets, e.g. http://[::1]:8000/
	if (hostBegin < url.size() && url[hostBegin] == L'[')
	{
		const size_t closingBracket = url.find(L']', hostBegin + 1);
		if (closingBracket == std::wstring_view::npos)
			return false;

		std::wstring_view host = url.substr(hostBegin + 1, closingBracket - hostBegin - 1);
		return host == L"::1";
	}

	const size_t hostEnd = url.find_first_of(L"/:?#", hostBegin);

	std::wstring_view host = url.substr(
		hostBegin,
		hostEnd == std::wstring_view::npos
		? url.size() - hostBegin
		: hostEnd - hostBegin);

	return host == L"localhost" ||
		host == L"127.0.0.1";
}

bool IsTrustedLocalUri(const Measure* m, const wchar_t* uri)
{
	if (!uri) return false;
	if (_wcsnicmp(uri, L"file://", 7) == 0) return true;
	if (IsLocalHostUrl(uri)) return true;
	if (m->isVirtualHostEnabled && UriStartsWithOrigin(uri, m->hostUri)) return true;
	return false;
}

// The version comes from this DLL's own VERSIONINFO resource (WebView2.rc), so there is a single place to
// change it. Read once, then cached. Returns "" if the resource can't be read.
const std::wstring& GetPluginVersion()
{
	static const std::wstring version = []() -> std::wstring
		{
			HMODULE module = nullptr;
			if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				reinterpret_cast<LPCWSTR>(&GetPluginVersion), &module)) return L"";

			const HRSRC res = FindResourceW(module, MAKEINTRESOURCEW(VS_VERSION_INFO), RT_VERSION);
			if (!res) return L"";

			const HGLOBAL loaded = LoadResource(module, res);
			const void* block = loaded ? LockResource(loaded) : nullptr;
			if (!block) return L"";

			VS_FIXEDFILEINFO* info = nullptr;
			UINT len = 0;
			if (!VerQueryValueW(block, L"\\", reinterpret_cast<LPVOID*>(&info), &len) || !info || len < sizeof(VS_FIXEDFILEINFO))
				return L"";

			return std::to_wstring(HIWORD(info->dwFileVersionMS)) + L"." + std::to_wstring(LOWORD(info->dwFileVersionMS)) + L"." +
				std::to_wstring(HIWORD(info->dwFileVersionLS)) + L"." + std::to_wstring(LOWORD(info->dwFileVersionLS));
		}();

	return version;
}

// Keeps this DLL loaded for the life of the process. WebView2 callbacks and the RainmeterAPI host objects are
// built from this module's code, and the runtime can release them after the last measure is finalized: if
// Rainmeter unloaded the DLL first, that release would run unmapped code and crash. Must run before anything
// else in Initialize.
// TODO: Replace the pin with a delayed self-unload: count live COM objects (callbacks and host objects), hold a
// module reference while any exist, and drop it from a worker thread with FreeLibraryAndExitThread after a grace
// period. Release g_typeLib explicitly before that (not from a global destructor under the loader lock).
static void PinModule()
{
	HMODULE module = nullptr;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&PinModule), &module);
}

PLUGIN_EXPORT void HandleSkinSettingChange(void* data, void* rm, RmSkinSettingChange change)
{
	Measure* measure = static_cast<Measure*>(data);
	if (!measure || measure->isStopping || !measure->webViewController)
		return;

	// A change of the skin's DPI or zoom also needs the WebView itself to follow; do it before the event so the payload is current.
	if (change == RmSkinSettingChange::Scale)
	{
		SyncWebViewScale(measure);
		SyncWebViewBounds(measure);
		SyncWindowState(measure);
	}

	DispatchSkinSettingChange(measure, static_cast<int>(change));
}

PLUGIN_EXPORT void Initialize(void** data, void* rm)
{
	PinModule();

	Measure* measure = new Measure;
	*data = measure;

	EnsureTypeLib(rm);

	measure->rm = rm;
	measure->skin = RmGetSkin(rm);
	measure->skinWindow = RmGetSkinWindow(rm);
	measure->measureName = RmGetMeasureName(rm);
	measure->skinName = RmGetSkinName(rm);
	measure->meterName = RmReadString(rm, L"MeterName", L"");
	measure->hostSecurity = RmReadInt(rm, L"HostSecurity", 1) >= 1;
	measure->hostOrigin = RmReadInt(rm, L"HostOrigin", 1) >= 1;

	measure->hostName = GetHostName(measure->skinName, measure->hostOrigin);
	measure->hostUri = (measure->hostSecurity ? L"https://" : L"http://") + measure->hostName;

	GetUserDefaultLocaleName(measure->osLocale, LOCALE_NAME_MAX_LENGTH);

	if (!measure->skinWindow) return;

	wil::unique_cotaskmem_string runtimeVersion = nullptr;

	HRESULT hr = GetAvailableCoreWebView2BrowserVersionString(nullptr, &runtimeVersion);
	if (SUCCEEDED(hr) && runtimeVersion != nullptr) measure->isRuntimeInstalled = true;
	else
	{
		PromptRuntimeDownload(measure->skinWindow, L"WebView2 Runtime is not installed.", L"WebView2 Runtime Error");
		measure->FailWebView(hr, L"WebView2: WebView2 Runtime is not installed.");
		return;
	}

	measure->autoStart = RmReadInt(rm, L"AutoStart", 1) >= 1;

	// #SETTINGSPATH# already ends with a backslash.
	std::wstring settingsPath = RmReplaceVariables(rm, L"#SETTINGSPATH#");
	while (!settingsPath.empty() && (settingsPath.back() == L'\\' || settingsPath.back() == L'/')) settingsPath.pop_back();
	measure->userDataFolder = settingsPath + L"\\Plugins\\WebView2";

	measure->configPath = measure->userDataFolder + L"\\UserSettings.ini";
	measure->extensionsPath = measure->userDataFolder + L"\\Extensions\\Extensions.ini";

	// Creates the missing parents too: #SETTINGSPATH#Plugins doesn't always exist.
	SHCreateDirectoryExW(nullptr, (measure->userDataFolder + L"\\Extensions").c_str(), nullptr);
}

// Copies `src` into `dst` only when they differ and reports whether it did.
// Reload runs on every update when DynamicVariables=1, so the unchanged case must not allocate.
static bool AssignIfChanged(std::wstring& dst, LPCWSTR src)
{
	if (!src) src = L"";
	if (dst == src) return false;
	dst = src;
	return true;
}

static std::wstring ResolveUrl(void* rm, const std::wstring& option, const std::wstring& hostPath, const std::wstring& hostUri)
{
	if (option.empty()) return {};

	std::wstring urlStr = option;

	if (urlStr.find(L"://") != std::wstring::npos) return urlStr;

	if (IsRelativePath(urlStr))
	{
		if (hostPath.empty())
		{
			if (LPCWSTR absolutePath = RmPathToAbsolute(rm, urlStr.c_str()))
			{
				urlStr = absolutePath;
			}

			ToForwardSlashes(urlStr);

			if (urlStr.find(L"file:///") != 0)
			{
				urlStr = L"file:///" + urlStr;
			}
		}
		else
		{
			if (urlStr[0] != L'\\')
				urlStr = hostUri + L"/" + urlStr;
			else
				urlStr = hostUri + urlStr;
		}
	}

	return urlStr;
}

PLUGIN_EXPORT void Reload(void* data, void* rm, double* /*maxValue*/)
{
	Measure* measure = static_cast<Measure*>(data);

	measure->disabled = RmReadInt(rm, L"Disabled", 0) >= 1;
	if (!measure->isRuntimeInstalled || measure->disabled) return;

	const int    newWidth = RmReadInt(rm, L"W", 0);
	const int    newHeight = RmReadInt(rm, L"H", 0);
	const int    newX = RmReadInt(rm, L"X", 0);
	const int    newY = RmReadInt(rm, L"Y", 0);
	const int	 newMargin = RmReadInt(rm, L"Margin", 0);
	const int	 newClickthrough = RmReadInt(rm, L"Clickthrough", 2);
	const int	 apiAccessOption = RmReadInt(rm, L"ApiAccess", 0);
	const int	 newApiAccess = apiAccessOption <= 0 ? 0 : (apiAccessOption == 1 ? 1 : 2); // 0 = off, 1 = main frame, 2 = main frame and iframes
	const double newZoomFactor = RmReadFormula(rm, L"ZoomFactor", 1.0);
	const bool	 newVisible = RmReadInt(rm, L"Hidden", 0) <= 0;
	const bool	 newNotifications = RmReadInt(rm, L"Notifications", 0) >= 1;
	const bool	 newNewWindow = RmReadInt(rm, L"NewWindow", 0) >= 1;
	const bool	 newZoomControl = RmReadInt(rm, L"ZoomControl", 1) >= 1;
	const bool	 newAssistiveFeatures = RmReadInt(rm, L"AssistiveFeatures", 1) >= 1;
	const bool	 newHostSecurity = RmReadInt(rm, L"HostSecurity", 1) >= 1;
	const bool	 newHostOrigin = RmReadInt(rm, L"HostOrigin", 1) >= 1;
	const bool	 newIsFileAccessEnabled = RmReadInt(rm, L"FileAccess", 0) >= 1;

	const bool	 meterNameChanged = AssignIfChanged(measure->meterName, RmReadString(rm, L"MeterName", L""));
	const bool	 hostPathChanged = AssignIfChanged(measure->hostPath, RmReadString(rm, L"HostPath", L""));
	const bool	 userAgentChanged = AssignIfChanged(measure->userAgent, RmReadString(rm, L"UserAgent", L""));
	const bool	 urlOptionChanged = AssignIfChanged(measure->rawUrl, RmReadString(rm, L"Url", L""));
	const bool	 customEventsChanged = AssignIfChanged(measure->customEventsRaw, RmReadString(rm, L"CustomEvents", L""));
	const uint32_t newCustomEvents = customEventsChanged ? ParseEventMask(rm, measure->customEventsRaw.c_str()) : measure->eventsEnabled;
	const bool	 hostFlagsChanged = (newHostSecurity != measure->hostSecurity || newHostOrigin != measure->hostOrigin);
	const bool	 hostChanged = hostPathChanged || hostFlagsChanged;

	std::wstring oldHostName;
	if (hostChanged) oldHostName = measure->hostName;

	if (hostFlagsChanged)
	{
		measure->hostName = GetHostName(measure->skinName, newHostOrigin);
		measure->hostUri = (newHostSecurity ? L"https://" : L"http://") + measure->hostName;
	}

	// The resolved URL depends only on the raw option, HostPath and the host URI.
	if (urlOptionChanged || hostChanged) measure->url = ResolveUrl(rm, measure->rawUrl, measure->hostPath, measure->hostUri);

	AssignIfChanged(measure->onWebViewLoadAction, RmReadString(rm, L"OnWebViewLoadAction", L"", FALSE));
	AssignIfChanged(measure->onWebViewFailAction, RmReadString(rm, L"OnWebViewFailAction", L"", FALSE));
	AssignIfChanged(measure->onWebViewStopAction, RmReadString(rm, L"OnWebViewStopAction", L"", FALSE));
	AssignIfChanged(measure->onStateChangeAction, RmReadString(rm, L"OnStateChangeAction", L"", FALSE));
	AssignIfChanged(measure->onUrlChangeAction, RmReadString(rm, L"OnUrlChangeAction", L"", FALSE));
	AssignIfChanged(measure->onPageLoadStartAction, RmReadString(rm, L"OnPageLoadStartAction", L"", FALSE));
	AssignIfChanged(measure->onPageLoadingAction, RmReadString(rm, L"OnPageLoadingAction", L"", FALSE));
	AssignIfChanged(measure->onPageDOMLoadAction, RmReadString(rm, L"OnPageDOMLoadAction", L"", FALSE));
	AssignIfChanged(measure->onPageLoadFinishAction, RmReadString(rm, L"OnPageLoadFinishAction", L"", FALSE));
	AssignIfChanged(measure->onPageFirstLoadAction, RmReadString(rm, L"OnPageFirstLoadAction", L"", FALSE));
	AssignIfChanged(measure->onPageReloadAction, RmReadString(rm, L"OnPageReloadAction", L"", FALSE));
	AssignIfChanged(measure->onPageLoadFailAction, RmReadString(rm, L"OnPageLoadFailAction", L"", FALSE));
	AssignIfChanged(measure->onTitleChangeAction, RmReadString(rm, L"OnTitleChangeAction", L"", FALSE));
	if (AssignIfChanged(measure->onFaviconChangeAction, RmReadString(rm, L"OnFaviconChangeAction", L"", FALSE)) &&
		!measure->onFaviconChangeAction.empty()) RequestFavicon(measure);

	// DefaultFavicon: an empty option stays empty, since RmPathToAbsolute would turn it into the skin's folder.
	// Copied first: RmReadString and RmPathToAbsolute may share Rainmeter's return buffer.
	const LPCWSTR defaultFaviconOption = RmReadString(rm, L"DefaultFavicon", L"");
	const std::wstring defaultFavicon = defaultFaviconOption ? defaultFaviconOption : L"";
	const LPCWSTR defaultFaviconPath = defaultFavicon.empty() ? L"" : RmPathToAbsolute(rm, defaultFavicon.c_str());
	AssignIfChanged(measure->defaultFavicon, defaultFaviconPath);

	// W/H/X/Y/Margin: an option only overrides the effective value when the option itself changed.
	// Otherwise a size set from JavaScript (UpdateWebViewArea) would be reset to the skin's value
	// (typically 0) on every Reload, e.g. after [!SetOption ...][!UpdateMeasure ...].
	bool dimensionsChanged = meterNameChanged;
	auto applyDimension = [&](int newValue, int& optionValue, int& value)
		{
			if (newValue == optionValue) return;
			optionValue = newValue;
			value = newValue;
			dimensionsChanged = true;
		};
	applyDimension(newWidth, measure->optWidth, measure->width);
	applyDimension(newHeight, measure->optHeight, measure->height);
	applyDimension(newX, measure->optX, measure->x);
	applyDimension(newY, measure->optY, measure->y);
	applyDimension(newMargin, measure->optMargin, measure->margin);

	const bool visibilityChanged = (newVisible != measure->visible);
	const bool zoomFactorChanged = (newZoomFactor != measure->zoomFactor);
	const bool zoomControlChanged = (newZoomControl != measure->zoomControl);
	const bool clickthroughChanged = (newClickthrough != measure->clickthrough);
	const bool apiAccessChanged = (newApiAccess != measure->apiAccess);

	measure->zoomFactor = newZoomFactor;
	measure->zoomControl = newZoomControl;
	measure->visible = newVisible;
	measure->clickthrough = newClickthrough;
	measure->notifications = newNotifications;
	measure->newWindow = newNewWindow;
	measure->hostSecurity = newHostSecurity;
	measure->hostOrigin = newHostOrigin;
	measure->assistiveFeatures = newAssistiveFeatures;
	measure->isFileAccessEnabled = newIsFileAccessEnabled;
	measure->apiAccess = newApiAccess;

	if (customEventsChanged) SetCustomEvents(measure, newCustomEvents); // stores the mask; also applies it when the WebView is running

	if (!measure->initialized && measure->autoStart)
	{
		if (measure->isCreationInProgress) return;

		CreateWebView2(measure);
		measure->autoStart = false;
		return;
	}

	if (clickthroughChanged)
	{
		SyncCtrlHook(measure); // installs/removes the global Ctrl hook as needed (and refreshes the Ctrl state)
		ApplyClickthrough(measure);
	}

	if (zoomFactorChanged && measure->webViewController)
	{
		SyncWebViewScale(measure);
	}

	if (dimensionsChanged && measure->webViewController)
	{
		UpdateWindowBounds(measure);
	}

	if (hostChanged && measure->webView3)
	{
		if (!oldHostName.empty()) measure->webView3->ClearVirtualHostNameToFolderMapping(oldHostName.c_str());

		if (!measure->hostPath.empty())
		{
			measure->webView3->SetVirtualHostNameToFolderMapping(measure->hostName.c_str(), measure->hostPath.c_str(), COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_ALLOW);
			measure->isVirtualHostEnabled = true;
		}
		else measure->isVirtualHostEnabled = false;
	}
	if (apiAccessChanged && measure->webView) SetApiAccess(measure, measure->apiAccess);

	if (visibilityChanged && measure->webViewController)
	{
		measure->webViewController->put_IsVisible(measure->visible);

		if (!measure->visible) {

			if (measure->isWebViewFocused) SetFocus(nullptr); // a hidden WebView can't keep the keyboard focus

			if (measure->webView3) {
				measure->webView3->TrySuspend(Callback<ICoreWebView2TrySuspendCompletedHandler>(
					[](HRESULT errorCode, BOOL isSuccessful) -> HRESULT {
						return S_OK;
					})
					.Get());
			}
		}
		else if (measure->webView3)
		{
			measure->webView3->Resume();
		}
		if (measure->visible) ApplyClickthrough(measure, false);   // the Ctrl state may have changed while hidden
		SyncWindowState(measure);
	}

	if (zoomControlChanged && measure->webViewSettings) measure->webViewSettings->put_IsZoomControlEnabled(measure->zoomControl);

	if (userAgentChanged && measure->webViewSettings2) measure->webViewSettings2->put_UserAgent(measure->userAgent.c_str());
}

// Constant script: no per-tick string building, and no result is serialized back (nothing reads it).
// Only sent when the page has an OnUpdate (checked once per loaded document, see NavigationCompleted).
static const wchar_t kOnUpdateScript[] = L"void(typeof window.OnUpdate==='function'&&window.OnUpdate())";

PLUGIN_EXPORT double Update(void* data)
{
	Measure* measure = (Measure*)data;

	// Call JavaScript OnUpdate callback. Skipped while hidden: the WebView is suspended then, and
	// ExecuteScript calls would only pile up in its queue until it resumes.
	if (measure->hasOnUpdate && measure->initialized && measure->webView && measure->visible && !measure->isStopping)
	{
		measure->webView->ExecuteScript(kOnUpdateScript, nullptr);
	}

	return measure->state;
}

PLUGIN_EXPORT LPCWSTR GetString(void* data)
{
	Measure* measure = (Measure*)data;
	return measure->currentUrl.c_str();
}

PLUGIN_EXPORT void Finalize(void* data)
{
	Measure* measure = (Measure*)data;
	if (!measure) return;

	// Invalidate callbacks still in flight (environment/controller creation, script completions...).
	// A controller that arrives after this point is closed by its own callback.
	*measure->lifetime = false;

	// No On...Action runs from here on (see Measure::RunAction).
	measure->isFinalizing = true;

	if (measure->initialized) StopWebView2(measure);

	DetachSkinSubclass(measure);
	ReleaseWebViewWindow(measure);

	// Finalize can run inside the drag's modal loop (e.g. a refresh from a timer).
	// Tell the subclass frame the measure is about to disappear.
	if (measure->dragAliveFlag)
	{
		*measure->dragAliveFlag = false;
		measure->dragAliveFlag = nullptr;
	}

	delete measure;
}
