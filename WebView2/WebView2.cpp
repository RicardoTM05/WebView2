/*
** Copyright (C) 2025 nstechbytes. All rights reserved.
*/

#include "Plugin.h"
#include "Utils.h"
#include "HostObjectRmAPI.h"
#include "../API/RainmeterAPI.h"
#include <WebView2EnvironmentOptions.h>
#include <ShlObj.h>
#include <algorithm>
#include "PathUtils.h"

// Browser extensions are scanned once per process, by the first WebView that finishes creating.
static bool g_extensions_checked = false;

static bool IsDirectory(const std::wstring& path)
{
	const DWORD attributes = GetFileAttributesW(path.c_str());
	return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
}

void CreateWebView2(Measure* measure)
{
	if (!measure || !measure->skinWindow)
	{
		if (measure && measure->rm)
			RmLog(measure->rm, LOG_ERROR, L"WebView2: Invalid measure or skin window");
		return;
	}

	if (measure->initialized)
	{
		RmLog(measure->rm, LOG_ERROR, L"WebView2: Already started");
		return;
	}

	if (measure->isCreationInProgress)
	{
		RmLog(measure->rm, LOG_ERROR, L"WebView2: Initialization already in progress");
		return;
	}

	measure->isCreationInProgress = true;
	measure->lifetime = std::make_shared<bool>(true); // new token for this creation attempt

	// LoadFile adds to what's already loaded (a failed creation keeps it), so each attempt starts from an empty file.
	measure->userSettingsFile.Reset();
	measure->userSettingsFile.SetUnicode();
	measure->userSettingsFile.LoadFile(measure->configPath.c_str());
	measure->userSettingsChanged = false;

	bool fluentBars = GetIniBool(measure->userSettingsFile, measure->userSettingsChanged, L"Environment", L"FluentOverlayScrollBars", true);
	bool trackingPrevention = GetIniBool(measure->userSettingsFile, measure->userSettingsChanged, L"Environment", L"TrackingPrevention", true);
	bool extensions = GetIniBool(measure->userSettingsFile, measure->userSettingsChanged, L"Environment", L"Extensions", false);
	measure->extensionsEnabled = extensions;
	std::wstring language = GetIniString(measure->userSettingsFile, measure->userSettingsChanged, L"Environment", L"BrowserLocale", L"system");
	// Available browser flags: https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/webview-features-flags?tabs=win32cpp#available-webview2-browser-flags
	std::wstring browserArgs = GetIniString(measure->userSettingsFile, measure->userSettingsChanged, L"Environment", L"BrowserArguments", L"--allow-file-access-from-files"); // Browser Flags

	auto environmentOptions = Microsoft::WRL::Make<CoreWebView2EnvironmentOptions>();

	environmentOptions->put_AdditionalBrowserArguments(browserArgs.c_str());

	if (_wcsicmp(language.c_str(), L"system") == 0)
		environmentOptions->put_Language(measure->osLocale);
	else
		environmentOptions->put_Language(language.c_str());

	Microsoft::WRL::ComPtr<ICoreWebView2EnvironmentOptions5> environmentOptions5;
	if (environmentOptions.As(&environmentOptions5) == S_OK)
	{
		environmentOptions5->put_EnableTrackingPrevention(trackingPrevention);
	}
	Microsoft::WRL::ComPtr<ICoreWebView2EnvironmentOptions6> environmentOptions6;
	if (environmentOptions.As(&environmentOptions6) == S_OK)
	{
		environmentOptions6->put_AreBrowserExtensionsEnabled(extensions);
	}
	Microsoft::WRL::ComPtr<ICoreWebView2EnvironmentOptions8> environmentOptions8;
	if (environmentOptions.As(&environmentOptions8) == S_OK)
	{
		environmentOptions8->put_ScrollBarStyle(fluentBars ? COREWEBVIEW2_SCROLLBAR_STYLE_FLUENT_OVERLAY : COREWEBVIEW2_SCROLLBAR_STYLE_DEFAULT);
	}

	HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
		nullptr, measure->userDataFolder.c_str(), environmentOptions.Get(),
		Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
			[measure, life = measure->lifetime](HRESULT result, ICoreWebView2Environment* env) -> HRESULT
			{
				if (!*life) return S_OK; // measure stopped or finalized while the environment was being created
				return measure->CreateEnvironmentHandler(result, env);
			}
		).Get()

	);

	if (!SUCCEEDED(hr))
	{
		if (hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND))
		{
			PromptRuntimeDownload(measure->skinWindow, L"Failed to start creation process.\n\nMake sure WebView2 Runtime is installed.", L"Missing Dependency");
			measure->FailWebView(hr, L"WebView2: Failed to start environment creation process. Make sure WebView2 Runtime is installed.");
		}
		else
		{
			measure->FailWebView(hr, L"WebView2: Failed to create webview environment.");
		}
	}
}

// Keystrokes can only be simulated safely while the keyboard focus really is inside this skin:
// SendInput goes to whatever window has the focus, so anywhere else it would type into another application.
static bool KeyboardFocusIsInSkin(const Measure* m)
{
	if (m->isWebViewFocused) return true;
	if (!m->skinWindow) return false;

	GUITHREADINFO info = { sizeof(info) };
	if (!GetGUIThreadInfo(0, &info) || !info.hwndFocus) return false;

	return info.hwndFocus == m->skinWindow || IsChild(m->skinWindow, info.hwndFocus);
}

static void SendCtrlKey(WORD key)
{
	INPUT inputs[4] = {};

	inputs[0].type = INPUT_KEYBOARD;
	inputs[0].ki.wVk = VK_CONTROL;

	inputs[1].type = INPUT_KEYBOARD;
	inputs[1].ki.wVk = key;

	inputs[2].type = INPUT_KEYBOARD;
	inputs[2].ki.wVk = key;
	inputs[2].ki.dwFlags = KEYEVENTF_KEYUP;

	inputs[3].type = INPUT_KEYBOARD;
	inputs[3].ki.wVk = VK_CONTROL;
	inputs[3].ki.dwFlags = KEYEVENTF_KEYUP;

	SendInput(4, inputs, sizeof(INPUT));
}

static const wchar_t kViewSourcePrefix[] = L"view-source:";
static constexpr size_t kViewSourcePrefixLength = _countof(kViewSourcePrefix) - 1;

static bool IsViewSourceUrl(const wchar_t* url)
{
	return url && wcsncmp(url, kViewSourcePrefix, kViewSourcePrefixLength) == 0;
}

// A context menu command that runs `onSelected` when clicked (null if the item can't be created).
template <typename F>
static wil::com_ptr_nothrow<ICoreWebView2ContextMenuItem> MakeMenuCommand(ICoreWebView2Environment9* env, const wchar_t* label, F onSelected)
{
	wil::com_ptr_nothrow<ICoreWebView2ContextMenuItem> item;
	if (FAILED(env->CreateContextMenuItem(label, nullptr, COREWEBVIEW2_CONTEXT_MENU_ITEM_KIND_COMMAND, &item)) || !item) return nullptr;

	item->add_CustomItemSelected(
		Callback<ICoreWebView2CustomItemSelectedEventHandler>(
			[onSelected](ICoreWebView2ContextMenuItem*, IUnknown*) -> HRESULT
			{
				onSelected();
				return S_OK;
			}).Get(), nullptr);
	return item;
}

static wil::com_ptr_nothrow<ICoreWebView2ContextMenuItem> MakeMenuSeparator(ICoreWebView2Environment9* env)
{
	wil::com_ptr_nothrow<ICoreWebView2ContextMenuItem> item;
	env->CreateContextMenuItem(L"Separator", nullptr, COREWEBVIEW2_CONTEXT_MENU_ITEM_KIND_SEPARATOR, &item);
	return item;
}

// Completion handler for an extension's Enable/Remove: logs a failure unless the measure is already gone.
template <typename THandler>
static ComPtr<THandler> LogFailureHandler(void* rm, std::shared_ptr<bool> life, const wchar_t* what)
{
	return Callback<THandler>(
		[rm, life, what](HRESULT hr) -> HRESULT
		{
			if (*life && FAILED(hr)) RmLogF(rm, LOG_ERROR, L"WebView2: %s failed (HRESULT: 0x%08X).", what, static_cast<unsigned>(hr));
			return S_OK;
		});
}

// Answers a permission request for this time only: the answer isn't stored in the profile.
static void AnswerPermission(ICoreWebView2PermissionRequestedEventArgs* args, COREWEBVIEW2_PERMISSION_STATE state)
{
	args->put_State(state);

	wil::com_ptr_nothrow<ICoreWebView2PermissionRequestedEventArgs3> args3;
	if (SUCCEEDED(args->QueryInterface(IID_PPV_ARGS(&args3)))) args3->put_SavesInProfile(FALSE);
}

static void ReleaseWebViewObjects(Measure* m)
{
	m->webViewController.reset();
	m->webViewController3.reset();
	m->webView.reset();
	m->webView3.reset();
	m->webView6.reset();
	m->webViewSettings.reset();
	m->webViewSettings2.reset();
	m->webViewEnvironment.reset();
}

void PromptRuntimeDownload(HWND owner, const wchar_t* message, const wchar_t* title)
{
	// Once per Rainmeter session: without this, every measure would show its own prompt, and a refresh
	// would show them all again. Each measure still logs its failure. The flag is set before the box
	// opens, because the box's message loop can initialize other measures while it's open.
	static bool shown = false;
	if (shown) return;
	shown = true;

	const std::wstring text = std::wstring(message) + L"\n\nWould you like to be redirected to the WebView2 Runtime download page?";
	if (MessageBoxW(owner, text.c_str(), title, MB_ICONERROR | MB_YESNO) == IDYES)
		ShellExecuteW(nullptr, L"open", L"https://developer.microsoft.com/microsoft-edge/webview2/", nullptr, nullptr, SW_SHOWNORMAL);
}

// WebErrorStatus names, in COREWEBVIEW2_WEB_ERROR_STATUS order (the WinRT enum's member names).
static const wchar_t* WebErrorStatusName(COREWEBVIEW2_WEB_ERROR_STATUS status)
{
	static const wchar_t* const kNames[] =
	{
		L"Unknown", L"CertificateCommonNameIsIncorrect", L"CertificateExpired", L"ClientCertificateContainsErrors",
		L"CertificateRevoked", L"CertificateIsInvalid", L"ServerUnreachable", L"Timeout", L"ErrorHttpInvalidServerResponse",
		L"ConnectionAborted", L"ConnectionReset", L"Disconnected", L"CannotConnect", L"HostNameNotResolved",
		L"OperationCanceled", L"RedirectFailed", L"UnexpectedError", L"ValidAuthenticationCredentialsRequired",
		L"ValidProxyAuthenticationRequired"
	};
	const int index = static_cast<int>(status);
	return index >= 0 && index < static_cast<int>(_countof(kNames)) ? kNames[index] : L"Unknown";
}

// $URL$ and $Title$ come from the web page and go inside a bang: quotes and brackets in them would end the bang's
// parameter or the bang itself, letting a page add bangs of its own, and a # could turn part of them into a variable.
static std::wstring PlaceholderValue(const std::wstring& value)
{
	std::wstring result = value;
	for (wchar_t& c : result)
	{
		if (c == L'"') c = L'\'';
		else if (c == L'[') c = L'(';
		else if (c == L']') c = L')';
		else if (c == L'#') c = L'\xFF03'; // fullwidth #: Rainmeter would expand #...# as a variable
	}
	return result;
}

// Replaces the placeholders in one pass, in any letter case ($URL$, $url$, $Url$...). The values are never searched
// again: a page title that contains "$URL$" stays as it is.
struct Placeholder { const wchar_t* token; const std::wstring& value; };
static std::wstring ReplacePlaceholders(const std::wstring& text, std::initializer_list<Placeholder> placeholders)
{
	std::wstring out;
	out.reserve(text.size());
	for (size_t pos = 0; pos < text.size();)
	{
		bool replaced = false;
		if (text[pos] == L'$')
		{
			for (const Placeholder& p : placeholders)
			{
				const size_t length = wcslen(p.token);
				if (_wcsnicmp(text.c_str() + pos, p.token, length) == 0)
				{
					out += p.value;
					pos += length;
					replaced = true;
					break;
				}
			}
		}
		if (!replaced) out += text[pos++];
	}
	return out;
}

// The favicon file's name: skin and measure, with anything but letters and digits turned into '-', plus a short hash
// of the real names, so skins whose names only differ in those characters ("My Skin", "My-Skin") get their own file.
static std::wstring FaviconFileStem(const Measure* m)
{
	const std::wstring skin = m->skinName ? m->skinName : L"";
	const std::wstring measure = m->measureName ? m->measureName : L"";

	std::wstring stem = skin + L"-" + measure;
	for (wchar_t& c : stem)
		if (!iswalnum(c)) c = L'-';

	// FNV-1a over the lowercase names (Rainmeter's names are case-insensitive), folded to 16 bits.
	uint32_t hash = 2166136261u;
	for (wchar_t c : skin + L"\\" + measure)
	{
		hash ^= static_cast<uint32_t>(towlower(c));
		hash *= 16777619u;
	}
	wchar_t suffix[8];
	swprintf_s(suffix, L"-%04x", static_cast<unsigned>((hash >> 16) ^ (hash & 0xFFFF)));
	return stem + suffix;
}

// Saves the page's favicon as a PNG for an Image meter, in the data folder's Favicons\ folder: one file per skin and
// measure, overwritten by each new icon. No stream, or an empty one (the page has no icon), deletes it and leaves
// faviconPath empty.
static void SaveFavicon(Measure* m, IStream* stream)
{
	const std::wstring previous = m->faviconPath;
	m->faviconPath.clear();

	if (stream)
	{
		const std::wstring folder = m->userDataFolder + L"\\Favicons";
		SHCreateDirectoryExW(nullptr, folder.c_str(), nullptr); // creates the missing parents too; an existing folder is fine

		const std::wstring path = folder + L"\\" + FaviconFileStem(m) + L".png";
		HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file != INVALID_HANDLE_VALUE)
		{
			LARGE_INTEGER start{};
			stream->Seek(start, STREAM_SEEK_SET, nullptr);

			bool ok = true;
			ULONGLONG total = 0;
			BYTE buffer[8192];
			ULONG read = 0;
			while (SUCCEEDED(stream->Read(buffer, sizeof(buffer), &read)) && read > 0)
			{
				DWORD written = 0;
				if (!WriteFile(file, buffer, read, &written, nullptr) || written != read) { ok = false; break; }
				total += read;
			}
			CloseHandle(file);

			if (ok && total > 0) m->faviconPath = path;
			else DeleteFileW(path.c_str());
		}
	}

	if (!previous.empty() && previous != m->faviconPath) DeleteFileW(previous.c_str());
}

// Icons are only saved for skins that use them: once the skin has used Favicon(), or when OnFaviconChangeAction
// is set. Other skins never write to the Favicons folder.
static bool FaviconsWanted(const Measure* m)
{
	return m->faviconRequested || !m->onFaviconChangeAction.empty();
}

static void ClearFavicon(Measure* m)
{
	if (m->faviconPath.empty()) return;
	SaveFavicon(m, nullptr);
	m->RunAction(m->onFaviconChangeAction);
}

// Saves the page's icon. A page without one has no FaviconUri: GetFavicon would still hand back WebView2's default
// globe, which isn't the page's icon. keepCurrent keeps the saved file when the page has an icon (it's the same one).
static void FetchFavicon(Measure* m, bool keepCurrent)
{
	if (!m->webView || m->isStopping || !FaviconsWanted(m)) return;

	auto webView15 = m->webView.try_query<ICoreWebView2_15>();
	if (!webView15) return;

	wil::unique_cotaskmem_string uri;
	if (FAILED(webView15->get_FaviconUri(&uri)) || !uri || !*uri.get())
	{
		ClearFavicon(m);
		return;
	}
	if (keepCurrent && !m->faviconPath.empty()) return;

	const uint64_t navigation = m->navigationId;
	webView15->GetFavicon(COREWEBVIEW2_FAVICON_IMAGE_FORMAT_PNG,
		Callback<ICoreWebView2GetFaviconCompletedHandler>(
			[m, life = m->lifetime, navigation](HRESULT hr, IStream* stream) -> HRESULT
			{
				if (!*life || m->navigationId != navigation) return S_OK; // stopped, or another navigation started

				STATSTG stat{};
				const bool hasIcon = SUCCEEDED(hr) && stream && SUCCEEDED(stream->Stat(&stat, STATFLAG_NONAME)) && stat.cbSize.QuadPart > 0;
				if (!hasIcon)
				{
					ClearFavicon(m);
					return S_OK;
				}
				SaveFavicon(m, stream);
				m->RunAction(m->onFaviconChangeAction);
				return S_OK;
			}).Get());
}

void RequestFavicon(Measure* m)
{
	if (!m || m->faviconRequested) return;
	m->faviconRequested = true;
	FetchFavicon(m, true); // the page that is already loaded (nothing when the WebView isn't running yet)
}

// FaviconChanged only reports a change from Chromium's point of view, so a navigation doesn't always raise it: a
// page without an icon can keep the previous page's icon, and going back to a page after the error page (which
// clears ours) can bring its icon back silently. A navigation that ends without raising it brings the saved icon
// in line: a failed load shows the error page, which has none.
static void SyncFavicon(Measure* m, bool failed)
{
	if (!FaviconsWanted(m)) return;
	if (failed) ClearFavicon(m);
	else if (m->faviconNavigationId != m->navigationId) FetchFavicon(m, true);
}

void MarkNavigationCancelled(Measure* m, bool stopped)
{
	if (!m || !m->navigationInProgress) return;
	(stopped ? m->stoppedNavigationId : m->supersededNavigationId) = m->navigationId;
}

void Measure::RunAction(const std::wstring& action)
{
	// While the skin unloads or refreshes, its meters and measures may already be gone: running the action
	// would only log "not found" errors.
	if (action.empty() || !skin || isFinalizing) return;

	// Placeholders (any letter case): $URL$, $Title$, $Error$ (the last failed navigation's
	// WebErrorStatus name) and $Favicon$ (the path of the page's icon, or DefaultFavicon when it has none).
	if (action.find(L'$') == std::wstring::npos)
	{
		RmExecute(skin, action.c_str());
		return;
	}

	// $Error$ and $Favicon$ are the plugin's own values (a fixed name, a path), so they go in unchanged.
	const std::wstring url = PlaceholderValue(currentUrl);
	const std::wstring title = PlaceholderValue(currentTitle);
	const std::wstring expanded = ReplacePlaceholders(action,
		{ { L"$URL$", url }, { L"$Title$", title }, { L"$Error$", lastError }, { L"$Favicon$", FaviconValue() } });
	RmExecute(skin, expanded.c_str());
}

// Controller creation completion handler guarded by the measure's liveness token.
// If the measure was stopped or finalized meanwhile, the late controller is closed so its
// browser processes don't leak.
static ComPtr<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler> MakeControllerHandler(Measure* m)
{
	return Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
		[m, life = m->lifetime](HRESULT result, ICoreWebView2Controller* controller) -> HRESULT
		{
			if (!*life)
			{
				if (controller) controller->Close();
				return S_OK;
			}
			return m->CreateControllerHandler(result, controller);
		});
}

HRESULT Measure::CreateEnvironmentHandler(HRESULT result, ICoreWebView2Environment* env)
{
	if (!SUCCEEDED(result))
	{
		return FailWebView(result, L"WebView2: Failed to create webview environment.");
	}

	webViewEnvironment = env;

	auto webViewEnvironment10 = webViewEnvironment.try_query<ICoreWebView2Environment10>();
	if (!webViewEnvironment10)
	{
		RmLog(rm, LOG_WARNING, L"WebView2: Some features are not available in the WebView2 runtime version currently being used.");

		const HRESULT hr = webViewEnvironment->CreateCoreWebView2Controller(skinWindow, MakeControllerHandler(this).Get());
		if (FAILED(hr)) return FailWebView(hr, L"WebView2: Failed to create controller");
	}
	else
	{
		wil::com_ptr_nothrow<ICoreWebView2ControllerOptions> controllerOptions;
		HRESULT hr = webViewEnvironment10->CreateCoreWebView2ControllerOptions(&controllerOptions);
		if (FAILED(hr))
		{
			FailWebView(hr, L"WebView2: Failed to create controller options.");
			return S_OK;
		}

		std::wstring scriptLocale = GetIniString(userSettingsFile, userSettingsChanged, L"Controller", L"ScriptLocale", L"system");
		bool privateMode = GetIniBool(userSettingsFile, userSettingsChanged, L"Controller", L"PrivateMode", false);

		controllerOptions->put_ProfileName(L"rainmeter");
		controllerOptions->put_IsInPrivateModeEnabled(privateMode);
		wil::com_ptr_nothrow<ICoreWebView2ControllerOptions2> webViewControllerOptions2;
		if (SUCCEEDED(controllerOptions->QueryInterface(
			IID_PPV_ARGS(&webViewControllerOptions2))))
		{

			if (_wcsicmp(scriptLocale.c_str(), L"system") == 0)
			{
				webViewControllerOptions2->put_ScriptLocale(osLocale);
			}
			else
			{
				webViewControllerOptions2->put_ScriptLocale(scriptLocale.c_str());
			}
		}

		wil::com_ptr_nothrow<ICoreWebView2ControllerOptions3> controllerOptions3;
		if (SUCCEEDED(controllerOptions->QueryInterface(IID_PPV_ARGS(&controllerOptions3))))
		{
			COREWEBVIEW2_COLOR transparentColor = { 0, 0, 0, 0 };
			controllerOptions3->put_DefaultBackgroundColor(transparentColor);
		}

		hr = webViewEnvironment10->CreateCoreWebView2ControllerWithOptions(skinWindow, controllerOptions.get(), MakeControllerHandler(this).Get());
		if (FAILED(hr)) return FailWebView(hr, L"WebView2: Failed to create controller");
	}

	return S_OK;
}

static const wchar_t* kApiName = L"RainmeterAPI";

// Turns the plugin's web messages back into the single "CustomEvents" DOM event pages listen for: one DOM event
// per message, whose detail is the message's `d` object as it arrived (no copy). It runs at document creation,
// before the page's own scripts, so its message listener is the first one and can swallow the messages. Until
// the registration completes, events use the per-event script path (see DispatchEvent).
static const wchar_t kEventBridgeScript[] =
L"(function(){"
L"var wv=window.chrome&&window.chrome.webview;"
L"if(!wv||window!==window.top)return;"
L"var k=Symbol.for('rainmeter.eventBridge');"   // installed once per document (it can also be injected into the current one)
L"if(window[k])return;"
L"window[k]=true;"
L"wv.addEventListener('message',function(ev){"
L"var m=ev.data;"
L"if(!m||m.__rm!==1)return;"
L"ev.stopImmediatePropagation();"
L"window.dispatchEvent(new CustomEvent('CustomEvents',{detail:m.d}));"
L"});"
L"})();";

// Registers the bridge for every future document and, when `currentDocument` is set, injects it into the
// page that is already loaded (used when events are enabled at runtime).
static void AddEventBridge(Measure* m, bool currentDocument)
{
	if (!m->webView) return;

	if (m->eventScriptPending || !m->eventScriptId.empty())
	{
		// Already registered (or about to be): only make sure the loaded page has it too.
		if (currentDocument) m->webView->ExecuteScript(kEventBridgeScript, nullptr);
		return;
	}

	m->eventScriptPending = true;

	const HRESULT addHr = m->webView->AddScriptToExecuteOnDocumentCreated(
		kEventBridgeScript,
		Callback<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler>(
			[m, life = m->lifetime](HRESULT hr, LPCWSTR id) -> HRESULT
			{
				if (!*life) return S_OK;

				m->eventScriptPending = false;
				if (FAILED(hr) || !id || !m->webView) return S_OK;

				if (m->eventsEnabled)
				{
					m->eventScriptId = id;
					m->eventBridgeReady = true;
				}
				else // switched off while the call was in flight
				{
					m->webView->RemoveScriptToExecuteOnDocumentCreated(id);
				}
				return S_OK;
			}).Get());

	if (FAILED(addHr)) m->eventScriptPending = false;

	if (currentDocument) m->webView->ExecuteScript(kEventBridgeScript, nullptr);
}

static void RemoveEventBridge(Measure* m)
{
	m->eventBridgeReady = false;

	if (m->webView && !m->eventScriptId.empty())
		m->webView->RemoveScriptToExecuteOnDocumentCreated(m->eventScriptId.c_str());

	m->eventScriptId.clear();
}

// Applies a new set of enabled events. Without a running WebView it only stores the mask: the bridge is
// registered at creation and the page gets its "init" events when the first navigation completes.
void SetCustomEvents(Measure* m, uint32_t mask)
{
	if (!m) return;

	const uint32_t old = m->eventsEnabled;
	m->eventsEnabled = mask;

	if (!m->webView || m->isStopping || mask == old) return;

	if (mask == 0) RemoveEventBridge(m);
	else if (old == 0) AddEventBridge(m, true);

	// Forget the snapshots of events that were switched off so enabling them again starts from a fresh "init".
	const uint32_t removed = old & ~mask;
	if (removed & static_cast<uint32_t>(SkinEvent::Display)) m->displayState = DisplayState();
	if (removed & static_cast<uint32_t>(SkinEvent::Window)) m->windowState = WindowState();

	SendInitEvents(m, mask & ~old); // the page has not heard "init" for the newly enabled events yet
}

// Pages without chrome.webview (the browser's own edge:// pages) get nothing, instead of a TypeError in the console.
static const wchar_t* kApiScriptAllFrames = L"if (window.chrome && chrome.webview && chrome.webview.hostObjects) window.RainmeterAPI = chrome.webview.hostObjects.sync.RainmeterAPI;";
static const wchar_t* kApiScriptTopFrame = L"if (window === window.top && window.chrome && chrome.webview && chrome.webview.hostObjects) window.RainmeterAPI = chrome.webview.hostObjects.sync.RainmeterAPI;";

// Registers, for future documents, the script that matches the current ApiAccess level. Does nothing when
// ApiAccess is 0 or a script is already registered or in flight.
static void RegisterApiScript(Measure* m)
{
	if (!m->webView || m->apiAccess < 1 || m->apiScriptPending || !m->apiScriptId.empty())
		return;

	const int level = m->apiAccess;

	m->apiScriptPending = true;
	const HRESULT addScriptHr = m->webView->AddScriptToExecuteOnDocumentCreated(
		level >= 2 ? kApiScriptAllFrames : kApiScriptTopFrame,
		Callback<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler>(
			[m, life = m->lifetime, level](HRESULT hr, LPCWSTR id) -> HRESULT
			{
				if (!*life)
					return S_OK;

				m->apiScriptPending = false;

				if (FAILED(hr) || !id || !m->webView)
					return S_OK;

				if (m->apiAccess == level)
				{
					m->apiScriptId = id;
					return S_OK;
				}

				// ApiAccess changed while the call was in flight: this registration is stale.
				m->webView->RemoveScriptToExecuteOnDocumentCreated(id);
				RegisterApiScript(m); // registers the one that matches now (nothing when ApiAccess is 0)
				return S_OK;
			}).Get());

	if (FAILED(addScriptHr)) m->apiScriptPending = false;
}

// A new RainmeterAPI host object, wrapped as the VARIANT that AddHostObjectToScript* expects.
static wil::unique_variant MakeApiVariant(Measure* m)
{
	wil::com_ptr_nothrow<HostObjectRmAPI> hostObject = Microsoft::WRL::Make<HostObjectRmAPI>(m);

	wil::unique_variant variant; // stays empty if the object can't be made: adding it to the page then fails quietly
	if (hostObject && SUCCEEDED(hostObject.query_to<IDispatch>(&variant.pdispVal))) variant.vt = VT_DISPATCH;
	return variant;
}

static void AddApiToMainFrame(Measure* m)
{
	if (!m->webView || m->apiHostObjectAdded)
		return;

	wil::unique_variant variant = MakeApiVariant(m);
	if (FAILED(m->webView->AddHostObjectToScript(kApiName, &variant)))
		return;

	m->apiHostObjectAdded = true;

	RegisterApiScript(m);

	m->webView->ExecuteScript(kApiScriptTopFrame, nullptr);
}

static void RemoveApiFromMainFrame(Measure* m)
{
	if (!m->webView)
		return;

	if (m->apiHostObjectAdded)
	{
		m->webView->RemoveHostObjectFromScript(kApiName);
		m->apiHostObjectAdded = false;
	}

	if (!m->apiScriptId.empty())
	{
		m->webView->RemoveScriptToExecuteOnDocumentCreated(m->apiScriptId.c_str());
		m->apiScriptId.clear();
	}

	m->webView->ExecuteScript(L"try { delete window.RainmeterAPI; } catch (e) {}", nullptr);
}

// ApiAccess=2: iframes of any origin get the API. By design there is no origin restriction.
static void AddApiToFrame(Measure* m, ICoreWebView2Frame* frame)
{
	auto frame2 = wil::com_ptr_nothrow<ICoreWebView2Frame>(frame).try_query<ICoreWebView2Frame2>();
	if (!frame2) return;

	wil::unique_variant variant = MakeApiVariant(m);
	LPCWSTR origins = L"*";
	frame2->AddHostObjectToScriptWithOrigins(kApiName, &variant, 1, &origins);
}

static void RemoveApiFromFrame(ICoreWebView2Frame* frame)
{
	auto frame2 = wil::com_ptr_nothrow<ICoreWebView2Frame>(frame).try_query<ICoreWebView2Frame2>();
	if (frame2)
		frame2->RemoveHostObjectFromScript(kApiName); // E_INVALIDARG if not present - ignored
}

// Applies an ApiAccess level to the running WebView: 0 = off, 1 = main frame, 2 = main frame and all live iframes.
void SetApiAccess(Measure* m, int level)
{
	if (!m || !m->webView || m->isStopping)
		return;

	if (level <= 0)
	{
		RemoveApiFromMainFrame(m);
		for (auto& f : m->frames)
			RemoveApiFromFrame(f.get());
		return;
	}

	AddApiToMainFrame(m); // does nothing when the host object is already there

	// The document-created script differs per level (top frame only / every frame): replace it.
	// If a registration is still in flight, its completion handler notices the level changed and redoes it.
	if (!m->apiScriptId.empty())
	{
		m->webView->RemoveScriptToExecuteOnDocumentCreated(m->apiScriptId.c_str());
		m->apiScriptId.clear();
	}
	RegisterApiScript(m);

	for (auto& f : m->frames)
	{
		if (level >= 2) AddApiToFrame(m, f.get());
		else RemoveApiFromFrame(f.get());
	}
}

// Tracks an iframe (and, recursively, the iframes it creates) for ApiAccess and frame ancestors.
static void RegisterFrames(Measure* measure, ICoreWebView2Frame* rawFrame)
{
	wil::com_ptr_nothrow<ICoreWebView2Frame> frame = rawFrame;
	wil::com_ptr_nothrow<ICoreWebView2Frame2> frame2 = frame.try_query<ICoreWebView2Frame2>();
	if (!frame2) return;

	measure->frames.push_back(frame);

	frame->add_Destroyed(
		Microsoft::WRL::Callback<ICoreWebView2FrameDestroyedEventHandler>(
			[measure, life = measure->lifetime](ICoreWebView2Frame* sender, IUnknown*) -> HRESULT
			{
				if (!*life) return S_OK;
				auto& v = measure->frames;
				v.erase(std::remove_if(v.begin(), v.end(),
					[sender](const wil::com_ptr_nothrow<ICoreWebView2Frame>& f) { return f.get() == sender; }),
					v.end());
				return S_OK;
			}).Get(), nullptr);

	if (measure->apiAccess >= 2)
		AddApiToFrame(measure, frame.get());

	std::wstring origin = NormalizeUri(measure->currentUrl);

	frame2->add_NavigationStarting(
		Microsoft::WRL::Callback<ICoreWebView2FrameNavigationStartingEventHandler>(
			[origin](ICoreWebView2Frame* sender, ICoreWebView2NavigationStartingEventArgs* args) -> HRESULT
			{
				wil::com_ptr_nothrow<ICoreWebView2NavigationStartingEventArgs2> navigationStartArgs;
				if (SUCCEEDED(args->QueryInterface(IID_PPV_ARGS(&navigationStartArgs))))
					navigationStartArgs->put_AdditionalAllowedFrameAncestors(origin.c_str());
				return S_OK;
			}).Get(), nullptr);

	wil::com_ptr_nothrow<ICoreWebView2Frame7> frame7 = frame.try_query<ICoreWebView2Frame7>();
	if (frame7)
	{
		frame7->add_FrameCreated(
			Microsoft::WRL::Callback<ICoreWebView2FrameChildFrameCreatedEventHandler>(
				[measure, life = measure->lifetime](ICoreWebView2Frame* sender, ICoreWebView2FrameCreatedEventArgs* args) -> HRESULT
				{
					if (!*life) return S_OK;
					wil::com_ptr_nothrow<ICoreWebView2Frame> childFrame;
					if (FAILED(args->get_Frame(&childFrame)) || !childFrame) return S_OK;
					RegisterFrames(measure, childFrame.get());
					return S_OK;
				}).Get(), nullptr);
	}
}

HRESULT Measure::CreateControllerHandler(HRESULT result, ICoreWebView2Controller* controller)
{
	if (FAILED(result))
	{
		return FailWebView(result, L"WebView2: Failed to create controller");
	}

	if (!controller)
	{
		return FailWebView(S_FALSE, L"WebView2: Controller is null");
	}

	SetStateAndNotify(0);

	// A failed setup step abandons this controller instead of terminating Rainmeter.
	auto abandon = [this](HRESULT failure, const wchar_t* message) -> HRESULT
		{
			*lifetime = false; // drops callbacks still in flight for this attempt
			if (webViewController) webViewController->Close();
			ReleaseWebViewObjects(this);
			return FailWebView(failure, message);
		};

	webViewController = controller;
	const HRESULT coreHr = webViewController->get_CoreWebView2(&webView);
	if (FAILED(coreHr) || !webView) return abandon(FAILED(coreHr) ? coreHr : E_POINTER, L"WebView2: Failed to get CoreWebView2 from the controller.");

	// Rainmeter owns the DPI scale: stop WebView2 from following the monitor on its own.
	webViewController3 = webViewController.try_query<ICoreWebView2Controller3>();
	if (webViewController3) webViewController3->put_ShouldDetectMonitorScaleChanges(FALSE);

	appliedRasterScale = 0.0;
	appliedZoom = 0.0;
	SyncWebViewScale(this);
	UpdateWindowBounds(this);

	webViewController->put_IsVisible(visible);

	webViewController->add_MoveFocusRequested(
		Microsoft::WRL::Callback<ICoreWebView2MoveFocusRequestedEventHandler>(
			[this](ICoreWebView2Controller* sender, ICoreWebView2MoveFocusRequestedEventArgs* args) -> HRESULT
			{
				COREWEBVIEW2_MOVE_FOCUS_REASON reason = COREWEBVIEW2_MOVE_FOCUS_REASON_NEXT;
				args->get_Reason(&reason);

				if (reason == COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC)
					args->put_Handled(TRUE);

				return S_OK;
			}
		).Get(), nullptr
	);

	webViewController->add_GotFocus(
		Microsoft::WRL::Callback<ICoreWebView2FocusChangedEventHandler>(
			[this](ICoreWebView2Controller* sender, IUnknown* args) -> HRESULT
			{
				isWebViewFocused = true;
				return S_OK;
			}
		).Get(), nullptr
	);

	webViewController->add_LostFocus(
		Microsoft::WRL::Callback<ICoreWebView2FocusChangedEventHandler>(
			[this](ICoreWebView2Controller* sender, IUnknown* args) -> HRESULT
			{
				isWebViewFocused = false;
				return S_OK;
			}
		).Get(), nullptr
	);

	webViewController->add_AcceleratorKeyPressed(
		Microsoft::WRL::Callback<ICoreWebView2AcceleratorKeyPressedEventHandler>(
			[this](ICoreWebView2Controller* sender, ICoreWebView2AcceleratorKeyPressedEventArgs* args) -> HRESULT
			{
				if (assistiveFeatures) return S_OK;

				COREWEBVIEW2_KEY_EVENT_KIND kind = COREWEBVIEW2_KEY_EVENT_KIND_KEY_UP;
				args->get_KeyEventKind(&kind);
				if (kind != COREWEBVIEW2_KEY_EVENT_KIND_KEY_DOWN &&
					kind != COREWEBVIEW2_KEY_EVENT_KIND_SYSTEM_KEY_DOWN)
					return S_OK;

				wil::com_ptr_nothrow<ICoreWebView2AcceleratorKeyPressedEventArgs2> args2;
				args->QueryInterface(IID_PPV_ARGS(&args2));
				if (!args2) return S_OK;

				UINT key = 0;
				args->get_VirtualKey(&key);

				// Disable Assistive Features Shortcut Keys (Find, Print, Caret Browsing...), with or without modifiers
				switch (key)
				{
				case 'F':
				case 'G':
				case 'P':
				case VK_F3:
				case VK_F7:
					args2->put_IsBrowserAcceleratorKeyEnabled(FALSE);
					break;
				}
				return S_OK;
			}
		).Get(), nullptr
	);

	const HRESULT settingsHr = webView->get_Settings(&webViewSettings);
	if (FAILED(settingsHr) || !webViewSettings) return abandon(FAILED(settingsHr) ? settingsHr : E_POINTER, L"WebView2: Failed to get the WebView settings.");
	webViewSettings->put_IsScriptEnabled(TRUE);
	webViewSettings->put_AreDefaultScriptDialogsEnabled(TRUE);
	webViewSettings->put_IsWebMessageEnabled(TRUE);
	webViewSettings->put_AreHostObjectsAllowed(TRUE);
	webViewSettings->put_AreDevToolsEnabled(TRUE);
	webViewSettings->put_IsZoomControlEnabled(zoomControl);

	bool statusBar = GetIniBool(userSettingsFile, userSettingsChanged, L"Core", L"StatusBar", true);
	bool pinchZoom = GetIniBool(userSettingsFile, userSettingsChanged, L"Core", L"PinchZoom", true);
	bool swipeNavigation = GetIniBool(userSettingsFile, userSettingsChanged, L"Core", L"SwipeNavigation", true);
	bool reputationChecking = GetIniBool(userSettingsFile, userSettingsChanged, L"Core", L"SmartScreen", true);

	webViewSettings->put_IsStatusBarEnabled(statusBar);

	webViewSettings2 = webViewSettings.try_query<ICoreWebView2Settings2>();
	if (webViewSettings2 && !userAgent.empty())
	{
		webViewSettings2->put_UserAgent(userAgent.c_str());
	}

	auto settings5 = webViewSettings.try_query<ICoreWebView2Settings5>();
	if (settings5)
	{
		settings5->put_IsPinchZoomEnabled(pinchZoom);
	}

	auto settings6 = webViewSettings.try_query<ICoreWebView2Settings6>();
	if (settings6)
	{
		settings6->put_IsSwipeNavigationEnabled(swipeNavigation);
	}

	auto settings7 = webViewSettings.try_query<ICoreWebView2Settings7>();
	if (settings7)
	{
		settings7->put_HiddenPdfToolbarItems(COREWEBVIEW2_PDF_TOOLBAR_ITEMS_FULL_SCREEN);
	}

	auto settings8 = webViewSettings.try_query<ICoreWebView2Settings8>();
	if (settings8)
	{
		settings8->put_IsReputationCheckingRequired(reputationChecking); // SmartScreen reputation checking
	}

	auto settings9 = webViewSettings.try_query<ICoreWebView2Settings9>();
	if (settings9)
	{
		settings9->put_IsNonClientRegionSupportEnabled(TRUE); // Enable app-region css style support
	}

	wil::com_ptr_nothrow<ICoreWebView2Profile> profile;
	if (auto webView2_13 = webView.try_query<ICoreWebView2_13>()) webView2_13->get_Profile(&profile);
	if (profile)
	{

		std::wstring downloadsFolder = GetIniString(userSettingsFile, userSettingsChanged, L"Profile", L"DownloadsFolderPath", L"");
		std::wstring colorScheme = GetIniString(userSettingsFile, userSettingsChanged, L"Profile", L"ColorScheme", L"system");
		bool passAutoSave = GetIniBool(userSettingsFile, userSettingsChanged, L"Profile", L"PasswordAutoSave", false);
		bool generalAutoFill = GetIniBool(userSettingsFile, userSettingsChanged, L"Profile", L"GeneralAutoFill", true);

		profile->put_DefaultDownloadFolderPath(downloadsFolder.c_str());

		if (_wcsicmp(colorScheme.c_str(), L"light") == 0)
		{
			profile->put_PreferredColorScheme(COREWEBVIEW2_PREFERRED_COLOR_SCHEME_LIGHT);
		}
		else if (_wcsicmp(colorScheme.c_str(), L"dark") == 0)
		{
			profile->put_PreferredColorScheme(COREWEBVIEW2_PREFERRED_COLOR_SCHEME_DARK);
		}
		else
		{
			profile->put_PreferredColorScheme(COREWEBVIEW2_PREFERRED_COLOR_SCHEME_AUTO);
		}

		auto profile6 = profile.try_query<ICoreWebView2Profile6>();
		if (profile6)
		{
			profile6->put_IsPasswordAutosaveEnabled(passAutoSave);
			profile6->put_IsGeneralAutofillEnabled(generalAutoFill);
		}

		auto profile7 = profile.try_query<ICoreWebView2Profile7>();
		const std::wstring extensionsRoot = userDataFolder + L"\\Extensions";

		// Nothing to scan when extensions are off: the runtime would reject every AddBrowserExtension anyway.
		if (extensionsEnabled && profile7 && !g_extensions_checked && IsDirectory(extensionsRoot))
		{
			g_extensions_checked = true;

			profile7->GetBrowserExtensions(
				Callback<ICoreWebView2ProfileGetBrowserExtensionsCompletedHandler>(
					[this, life = lifetime, profile7, extensionsRoot]
					(HRESULT error, ICoreWebView2BrowserExtensionList* extensions) -> HRESULT
					{
						if (!*life) return S_OK;
						if (FAILED(error) || !extensions)
						{
							RmLogF(rm, LOG_ERROR, L"WebView2: GetBrowserExtensions failed (HRESULT: 0x%08X).", static_cast<unsigned>(error));
							return S_OK;
						}

						// LoadFile adds to what's already loaded, so a reload starts from an empty file
						extensionsFile.Reset();
						extensionsFile.SetUnicode();
						extensionsFile.LoadFile(extensionsPath.c_str());
						extensionsChanged = false;

						UINT extensionsCount = 0;
						extensions->get_Count(&extensionsCount);

						auto addExtension = [&](const std::wstring& path, const std::wstring& folderName)
							{
								// Plain local copy: nested lambdas can't reliably capture the outer lambda's init-capture (MSVC).
								// Safe: we only get here when the outer callback saw the token alive, so this is the same token.
								std::shared_ptr<bool> selfLife = this->lifetime;
								profile7->AddBrowserExtension(
									path.c_str(),
									Callback<ICoreWebView2ProfileAddBrowserExtensionCompletedHandler>(
										[this, selfLife, folderName]
										(HRESULT error, ICoreWebView2BrowserExtension* extension) mutable -> HRESULT
										{
											if (!*selfLife) return S_OK;
											if (FAILED(error))
											{
												if (error == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND))
													RmLogF(rm, LOG_ERROR, L"WebView2: Invalid extension path or manifest.json file is missing (\"%s\").", folderName.c_str());
												else if (error == HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED))
													RmLog(rm, LOG_ERROR, L"WebView2: Extensions are disabled.");
												else
													RmLogF(rm, LOG_ERROR, L"WebView2: Failed to add extension \"%s\" (HRESULT: 0x%08X).", folderName.c_str(), static_cast<unsigned>(error));

												return S_OK;
											}

											wil::unique_cotaskmem_string id;
											wil::unique_cotaskmem_string name;

											extension->get_Id(&id);
											extension->get_Name(&name);

											extensionsFile.SetValue(folderName.c_str(), L"ID", id.get());
											extensionsFile.SetValue(folderName.c_str(), L"Name", name.get());
											extensionsFile.SetValue(folderName.c_str(), L"Enabled", L"true");
											extensionsFile.SetValue(folderName.c_str(), L"Uninstall", L"false");
											extensionsFile.SaveFile(extensionsPath.c_str());
											extensionsChanged = false;

											extension->Enable(TRUE, LogFailureHandler<ICoreWebView2BrowserExtensionEnableCompletedHandler>(rm, selfLife, L"Enable extension").Get());

											RmLogF(rm, LOG_NOTICE, L"WebView2: \"%s\" extension installed.", name.get());
											return S_OK;
										}).Get());
							};

						// Each subfolder of Extensions is one extension. An unreadable folder just lists nothing.
						WIN32_FIND_DATAW entry{};
						const HANDLE find = FindFirstFileW((extensionsRoot + L"\\*").c_str(), &entry);
						for (BOOL more = find != INVALID_HANDLE_VALUE; more; more = FindNextFileW(find, &entry))
						{
							const std::wstring folderName = entry.cFileName;
							if (!(entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || folderName == L"." || folderName == L"..")
								continue;

							const std::wstring extensionPath = extensionsRoot + L"\\" + folderName;
							const std::wstring savedID = extensionsFile.GetValue(folderName.c_str(), L"ID", L"");

							if (savedID.empty())
							{
								addExtension(extensionPath, folderName);
								continue;
							}

							bool found = false;

							for (UINT i = 0; i < extensionsCount; ++i)
							{
								wil::com_ptr_nothrow<ICoreWebView2BrowserExtension> extension;
								extensions->GetValueAtIndex(i, &extension);

								wil::unique_cotaskmem_string id;
								extension->get_Id(&id);

								if (savedID != id.get())
									continue;

								found = true;

								wil::unique_cotaskmem_string name;
								BOOL enabled = FALSE;

								extension->get_Name(&name);
								extension->get_IsEnabled(&enabled);

								const BOOL enable = GetIniBool(extensionsFile, extensionsChanged, folderName.c_str(), L"Enabled", true);
								const BOOL remove = GetIniBool(extensionsFile, extensionsChanged, folderName.c_str(), L"Uninstall", false);

								if (remove)
								{
									extension->Remove(LogFailureHandler<ICoreWebView2BrowserExtensionRemoveCompletedHandler>(rm, life, L"Uninstall extension").Get());

									extensionsFile.Delete(folderName.c_str(), nullptr);
									extensionsFile.SaveFile(extensionsPath.c_str());
									extensionsChanged = false;

									RmLogF(rm, LOG_NOTICE, L"WebView2: \"%s\" extension removed.", name.get());
									break; // keep processing the remaining extensions and save the ini at the end
								}

								if (enabled != enable)
								{
									extension->Enable(enable, LogFailureHandler<ICoreWebView2BrowserExtensionEnableCompletedHandler>(rm, life, L"Enable extension").Get());

									RmLogF(rm, LOG_NOTICE, L"WebView2: \"%s\" extension %s.", name.get(), enable ? L"enabled" : L"disabled");
								}

								break;
							}

							if (!found)
								addExtension(extensionPath, folderName);
						}
						if (find != INVALID_HANDLE_VALUE) FindClose(find);

						if (extensionsChanged)
						{
							extensionsFile.SaveFile(extensionsPath.c_str());
							extensionsChanged = false;
						}

						return S_OK;
					}).Get());
		}
	}

	if (eventsEnabled) AddEventBridge(this, false);

	if (apiAccess) AddApiToMainFrame(this);

	webView3 = webView.try_query<ICoreWebView2_3>();
	if (webView3)
	{
		if (!hostPath.empty())
		{
			webView3->SetVirtualHostNameToFolderMapping(hostName.c_str(), hostPath.c_str(), COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_ALLOW);
			isVirtualHostEnabled = true;
		}
		else {
			isVirtualHostEnabled = false;
		}
	}
	wil::com_ptr_nothrow<ICoreWebView2_4> webView4 = webView.try_query<ICoreWebView2_4>();
	if (webView4) {
		webView4->add_FrameCreated(
			Microsoft::WRL::Callback<ICoreWebView2FrameCreatedEventHandler>(
				[this](ICoreWebView2* sender, ICoreWebView2FrameCreatedEventArgs* args) -> HRESULT
				{
					if (!isStopping)
					{
						wil::com_ptr_nothrow<ICoreWebView2Frame> frame;
						if (FAILED(args->get_Frame(&frame)) || !frame) return S_OK;

						BOOL isDestroyed = FALSE;
						frame->IsDestroyed(&isDestroyed);

						if (isDestroyed) return S_OK;

						RegisterFrames(this, frame.get());
					}
					return S_OK;
				}
			).Get(), nullptr
		);
	}

	// Lets the page embed sites that only allow framing from known ancestors: the page's origin is added to them.
	webView->add_FrameNavigationStarting(
		Microsoft::WRL::Callback<ICoreWebView2NavigationStartingEventHandler>(
			[this](ICoreWebView2* sender, ICoreWebView2NavigationStartingEventArgs* args) -> HRESULT
			{
				std::wstring nUri = NormalizeUri(currentUrl);

				wil::com_ptr_nothrow<ICoreWebView2NavigationStartingEventArgs2> navigationStartArgs;
				if (SUCCEEDED(args->QueryInterface(IID_PPV_ARGS(&navigationStartArgs))))
				{
					navigationStartArgs->put_AdditionalAllowedFrameAncestors(nUri.c_str());
				}
				return S_OK;
			}
		).Get(), nullptr
	);

	webView6 = webView.try_query<ICoreWebView2_6>();

	// The page's icon, saved as a file for an Image meter.
	if (auto webView15 = webView.try_query<ICoreWebView2_15>())
	{
		webView15->add_FaviconChanged(
			Callback<ICoreWebView2FaviconChangedEventHandler>(
				[this, life = lifetime](ICoreWebView2*, IUnknown*) -> HRESULT
				{
					if (!*life) return S_OK;
					faviconNavigationId = navigationId;

					FetchFavicon(this, false);
					return S_OK;
				}).Get(), nullptr);
	}

	wil::com_ptr_nothrow<ICoreWebView2_11> webView11 = webView.try_query<ICoreWebView2_11>();
	if (webView11) {
		webView11->add_ContextMenuRequested(
			Microsoft::WRL::Callback<ICoreWebView2ContextMenuRequestedEventHandler>(
				[this](ICoreWebView2* sender, ICoreWebView2ContextMenuRequestedEventArgs* args) -> HRESULT
				{
					wil::com_ptr_nothrow<ICoreWebView2ContextMenuItemCollection> items;
					args->get_MenuItems(&items);
					if (!items) return S_OK;

					UINT32 itemsCount = 0;
					items->get_Count(&itemsCount);

					wil::com_ptr_nothrow<ICoreWebView2ContextMenuTarget> target;
					args->get_ContextMenuTarget(&target);
					wil::unique_cotaskmem_string linkUri;
					if (target) target->get_LinkUri(&linkUri);

					wil::unique_cotaskmem_string documentTitle;
					webView->get_DocumentTitle(&documentTitle);
					const bool isViewSource = IsViewSourceUrl(documentTitle.get());

					auto env9 = webViewEnvironment.try_query<ICoreWebView2Environment9>();
					if (env9 && webView6)
					{
						auto insert = [&items](UINT32 index, const wil::com_ptr_nothrow<ICoreWebView2ContextMenuItem>& item)
							{
								if (item) items->InsertValueAtIndex(index, item.get());
							};

						// Web links only: a page could point a link at a local program (file:///...exe) or any other scheme
						// Windows would run, and RmExecute would run a link that looks like a bang.
						if (linkUri && (_wcsnicmp(linkUri.get(), L"http://", 7) == 0 || _wcsnicmp(linkUri.get(), L"https://", 8) == 0))
						{
							const std::wstring uri = linkUri.get();
							insert(1, MakeMenuCommand(env9.get(), L"Open link in default browser", [uri]()
								{
									ShellExecuteW(nullptr, L"open", uri.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
								}));
						}

						const auto taskManager = MakeMenuCommand(env9.get(), L"Task manager", [this]() { if (webView6) webView6->OpenTaskManagerWindow(); });

						const auto viewSource = isViewSource
							? MakeMenuCommand(env9.get(), L"Exit View Source", [this]()
								{
									wil::unique_cotaskmem_string source;
									if (webView && SUCCEEDED(webView->get_Source(&source)) && source) webView->Navigate(source.get());
								})
							: MakeMenuCommand(env9.get(), L"View page source", [this]()
								{
									// NewWindow=1: do what Ctrl+U does and let NewWindowRequested decide where the source opens.
									if (newWindow && KeyboardFocusIsInSkin(this))
									{
										SendCtrlKey('U');
										return;
									}

									// Otherwise (or when the keystrokes can't be sent safely) open it in this window.
									wil::unique_cotaskmem_string source;
									if (webView && SUCCEEDED(webView->get_Source(&source)) && source)
										webView->Navigate((std::wstring(kViewSourcePrefix) + source.get()).c_str());
								});

						const auto downloads = MakeMenuCommand(env9.get(), L"Downloads", [this]()
							{
								if (auto webView9 = webView.try_query<ICoreWebView2_9>()) webView9->OpenDefaultDownloadDialog();
							});

						const auto skinMenu = MakeMenuCommand(env9.get(), L"Skin menu", [this]() { RmExecute(skin, L"[!SkinMenu]"); });

						// A menu item object can only sit in the menu once: each separator is its own object.
						insert(itemsCount, skinMenu);
						insert(itemsCount, MakeMenuSeparator(env9.get()));
						insert(itemsCount, taskManager);
						insert(itemsCount, viewSource);
						const UINT32 downloadsIndex = itemsCount > 0 ? itemsCount - 1 : 0;
						insert(downloadsIndex, downloads);
						insert(downloadsIndex + 1, MakeMenuSeparator(env9.get()));
					}

					// Hide "Open link in new window" (NewWindow=0) and Find / Print (AssistiveFeatures=0). Walks the whole
					// menu backwards, so removing an item doesn't shift the ones still to check.
					if (!newWindow || !assistiveFeatures)
					{
						UINT32 count = 0;
						items->get_Count(&count);
						for (UINT32 i = count; i-- > 0;)
						{
							wil::com_ptr_nothrow<ICoreWebView2ContextMenuItem> current;
							if (FAILED(items->GetValueAtIndex(i, &current)) || !current) continue;

							wil::unique_cotaskmem_string name;
							if (FAILED(current->get_Name(&name)) || !name) continue;

							const bool hide = (!newWindow && wcscmp(name.get(), L"openLinkInNewWindow") == 0) ||
								(!assistiveFeatures && (wcscmp(name.get(), L"find") == 0 || wcscmp(name.get(), L"print") == 0));
							if (hide) items->RemoveValueAtIndex(i);
						}
					}

					return S_OK;
				}
			).Get(), nullptr
		);
	}

	// Popups the user didn't ask for are blocked. Other new windows open in this WebView, unless NewWindow=1.
	webView->add_NewWindowRequested(
		Callback<ICoreWebView2NewWindowRequestedEventHandler>(
			[this](ICoreWebView2* sender, ICoreWebView2NewWindowRequestedEventArgs* args) -> HRESULT
			{
				BOOL isUserInitiated = FALSE;
				args->get_IsUserInitiated(&isUserInitiated);

				if (!isUserInitiated)
				{
					args->put_Handled(TRUE);
					return S_OK;
				}

				wil::unique_cotaskmem_string uri;
				args->get_Uri(&uri);

				if (!uri)
				{
					args->put_Handled(TRUE);
					return S_OK;
				}

				const bool isViewSource = IsViewSourceUrl(uri.get());
				const bool isVirtualHost = isViewSource && wcsstr(uri.get() + kViewSourcePrefixLength, hostName.c_str()) != nullptr;

				// view-source: follows NewWindow. The virtual host only exists in this WebView, so its source always opens here.
				if (isViewSource)
				{
					if (newWindow && !isVirtualHost)
					{
						args->put_Handled(FALSE);
					}
					else
					{
						sender->Navigate(uri.get());
						args->put_Handled(TRUE);
					}
					return S_OK;
				}

				if (newWindow)
				{
					args->put_Handled(FALSE);
				}
				else
				{
					sender->Navigate(uri.get());
					args->put_Handled(TRUE);
				}

				return S_OK;
			}
		).Get(), nullptr
	);

	webView->add_PermissionRequested(
		Callback<ICoreWebView2PermissionRequestedEventHandler>(
			[this](ICoreWebView2* sender, ICoreWebView2PermissionRequestedEventArgs* args) -> HRESULT
			{
				COREWEBVIEW2_PERMISSION_KIND kind;
				args->get_PermissionKind(&kind);

				wil::unique_cotaskmem_string uri;
				args->get_Uri(&uri);

				if (kind == COREWEBVIEW2_PERMISSION_KIND_NOTIFICATIONS)
				{
					AnswerPermission(args, notifications ? COREWEBVIEW2_PERMISSION_STATE_ALLOW : COREWEBVIEW2_PERMISSION_STATE_DENY);
				}
				else if (kind == COREWEBVIEW2_PERMISSION_KIND_FILE_READ_WRITE)
				{
					if (isFileAccessEnabled && IsTrustedLocalUri(this, uri.get())) AnswerPermission(args, COREWEBVIEW2_PERMISSION_STATE_ALLOW);
					else args->put_State(COREWEBVIEW2_PERMISSION_STATE_DEFAULT);
				}
				return S_OK;
			}
		).Get(), nullptr
	);

	webView->add_NavigationStarting(
		Callback<ICoreWebView2NavigationStartingEventHandler>(
			[this](ICoreWebView2* sender, ICoreWebView2NavigationStartingEventArgs* args) -> HRESULT
			{

				UINT64 id = 0;
				args->get_NavigationId(&id);
				BOOL isUserInitiated = FALSE;
				args->get_IsUserInitiated(&isUserInitiated);
				BOOL isRedirected = FALSE;
				args->get_IsRedirected(&isRedirected);

				const bool fromCommand = commandNavigation;
				commandNavigation = false;

				// A redirect keeps its navigation's id, and that navigation already reported its start.
				const bool isRedirect = isRedirected || (navigationInProgress && id == navigationId);
				navigationId = id;
				navigationInProgress = true;
				if (isRedirect) return S_OK;

				wil::unique_cotaskmem_string initialUri;
				sender->get_Source(&initialUri);
				wil::unique_cotaskmem_string destinationUri;
				args->get_Uri(&destinationUri);

				const bool sameUrl = initialUri && destinationUri && wcscmp(initialUri.get(), destinationUri.get()) == 0;
				isFirstLoad = !sameUrl;

				// WebView2's error page reloads itself after a while (1 s, 5 s, 30 s, 60 s...). Such a retry stays quiet:
				// it only reports anything if the page finally loads (see NavigationCompleted).
				if (lastNavigationFailed && sameUrl && !isUserInitiated && !fromCommand)
				{
					autoRetryNavigationId = id;
					return S_OK;
				}

				lastError.clear();
				SetStateAndNotify(100);
				RunAction(onPageLoadStartAction);
				return S_OK;
			}
		).Get(), nullptr
	);

	webView->add_SourceChanged(
		Callback<ICoreWebView2SourceChangedEventHandler>(
			[this](ICoreWebView2* sender, ICoreWebView2SourceChangedEventArgs* args) -> HRESULT
			{
				wil::unique_cotaskmem_string updatedUri;

				if (SUCCEEDED(sender->get_Source(&updatedUri)) && updatedUri.get() != nullptr)
				{
					std::wstring newUrl = updatedUri.get();

					if (currentUrl != newUrl)
					{
						currentUrl = newUrl;
						RunAction(onUrlChangeAction);
					}
				}

				return S_OK;
			}
		).Get(), nullptr
	);

	webView->add_DocumentTitleChanged(
		Callback<ICoreWebView2DocumentTitleChangedEventHandler>(
			[this](ICoreWebView2* sender, IUnknown* args) -> HRESULT
			{

				wil::unique_cotaskmem_string uri;
				sender->get_Source(&uri);

				wil::unique_cotaskmem_string documentTitle;
				sender->get_DocumentTitle(&documentTitle);

				const std::wstring title = documentTitle ? documentTitle.get() : L"";
				const bool titleChanged = title != currentTitle;
				currentTitle = title;

				if (IsViewSourceUrl(documentTitle.get()))
				{
					currentUrl = documentTitle.get();

					RunAction(onUrlChangeAction);
				}
				else
				{
					if (uri && IsViewSourceUrl(currentUrl.c_str()))
					{
						currentUrl = uri.get();
						RunAction(onUrlChangeAction);
					}
				}

				if (titleChanged) RunAction(onTitleChangeAction);

				return S_OK;
			}
		).Get(), nullptr
	);

	webView->add_ContentLoading(
		Callback<ICoreWebView2ContentLoadingEventHandler>(
			[this](ICoreWebView2* sender, ICoreWebView2ContentLoadingEventArgs* args) -> HRESULT
			{
				// A new document replaces the page: its OnUpdate is looked up again once it has loaded.
				// (Not on NavigationStarting: a cancelled navigation keeps the current page.)
				++documentId;
				hasOnUpdate = false;

				SetStateAndNotify(200);

				RunAction(onPageLoadingAction);
				return S_OK;
			}
		).Get(), nullptr
	);

	wil::com_ptr_nothrow<ICoreWebView2_2> webView2 = webView.try_query<ICoreWebView2_2>();
	if (webView2) {

		webView2->add_DOMContentLoaded(
			Callback< ICoreWebView2DOMContentLoadedEventHandler>(
				[this](ICoreWebView2* sender, ICoreWebView2DOMContentLoadedEventArgs* args) -> HRESULT
				{
					SetStateAndNotify(300);

					RunAction(onPageDOMLoadAction);

					return S_OK;
				}
			).Get(), nullptr
		);
	}

	webView->add_NavigationCompleted(
		Callback<ICoreWebView2NavigationCompletedEventHandler>(
			[this](ICoreWebView2* sender, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT
			{
				UINT64 navId = 0;
				args->get_NavigationId(&navId);
				BOOL isSuccess = TRUE;
				args->get_IsSuccess(&isSuccess);

				// A navigation that another one replaced: the new one is loading and reports its own result.
				// A second completion for a navigation that already completed is ignored too.
				if (!navigationInProgress || navId != navigationId || (!isSuccess && navId == supersededNavigationId)) return S_OK;
				navigationInProgress = false;

				// The error page retried on its own and failed again: nothing new to report, the state stays 500.
				if (!isSuccess && navId == autoRetryNavigationId) return S_OK;

				// Navigate Stop ends the navigation normally; any other failure is a failed load.
				const bool failed = !isSuccess && navId != stoppedNavigationId;
				lastNavigationFailed = failed;

				// A failed load sets the state to 500 + its WebErrorStatus (500 Unknown, 513 HostNameNotResolved...).
				int finalState = 400;
				if (failed)
				{
					COREWEBVIEW2_WEB_ERROR_STATUS errorStatus = COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN;
					args->get_WebErrorStatus(&errorStatus);
					lastError = WebErrorStatusName(errorStatus);
					finalState = 500 + static_cast<int>(errorStatus);

					RmLogF(rm, LOG_WARNING, L"WebView2: Navigation failed (WebErrorStatus: %d).", static_cast<int>(errorStatus));
				}

				SetStateAndNotify(finalState);
				SyncFavicon(this, failed);

				// A failed or stopped navigation leaves an error page or the previous document: the hooks that talk
				// to the page only make sense for a page that really loaded. The On...Action options still run.
				if (isSuccess)
				{
					// Runs OnInitialize, then reports whether the page has an OnUpdate (it may be defined by OnInitialize).
					// Update() only calls OnUpdate when it exists, so pages without one cost nothing per update.
					// An error thrown by OnInitialize is rethrown asynchronously so it still reaches the console.
					static const wchar_t kOnInitializeScript[] =
						L"(function(){try{if(typeof window.OnInitialize==='function')window.OnInitialize();}"
						L"catch(e){setTimeout(function(){throw e;});}"
						L"return typeof window.OnUpdate==='function';})()";

					webView->ExecuteScript(kOnInitializeScript,
						Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
							[this, life = lifetime, id = documentId](HRESULT hr, LPCWSTR resultJson) -> HRESULT
							{
								if (!*life || id != documentId) return S_OK; // stopped, or another document loaded meanwhile
								hasOnUpdate = SUCCEEDED(hr) && resultJson && wcscmp(resultJson, L"true") == 0;
								return S_OK;
							}).Get());
					// A freshly loaded page has no prior state: send "init" for every enabled event (Display first).
					SendInitEvents(this, eventsEnabled);
				}

				if (failed) RunAction(onPageLoadFailAction);

				if (isFirstLoad)
				{
					RunAction(onPageFirstLoadAction);
					isFirstLoad = false;
				}
				else
				{
					RunAction(onPageReloadAction);
				}
				RunAction(onPageLoadFinishAction);
				return S_OK;
			}
		).Get(), nullptr
	);

	if (userSettingsChanged)
	{
		userSettingsFile.SaveFile(configPath.c_str());
		userSettingsChanged = false;
	}
	userSettingsFile.Reset(); // not needed after startup; it is reloaded on the next creation

	initialized = true;
	AttachSkinSubclass(this);

	SetStateAndNotify(1);

	RunAction(onWebViewLoadAction);

	isCreationInProgress = false;

	webView->Navigate(url.c_str());

	ApplyClickthrough(this);
	return S_OK;
}

void Measure::SetStateAndNotify(int newState)
{
	state = newState;

	RunAction(onStateChangeAction);
}

HRESULT Measure::FailWebView(HRESULT hr, const wchar_t* logMessage)
{
	if (rm && logMessage)
	{
		wchar_t errorMsg[512];
		if (hr != S_OK)
		{
			swprintf_s(errorMsg, L"%s (HRESULT: 0x%08X)", logMessage, hr);
			RmLog(rm, LOG_ERROR, errorMsg);
		}
		else
		{
			RmLog(rm, LOG_ERROR, logMessage);
		}
	}

	SetStateAndNotify(-2);

	RunAction(onWebViewFailAction);

	isCreationInProgress = false;

	return hr;
}

void RestartWebView2(Measure* measure)
{
	if (!measure || !measure->skinWindow)
		return;

	if (!measure->initialized)
	{
		RmLog(measure->rm, LOG_WARNING, L"WebView2: Failed to execute command \"WebView Restart\" - WebView not running");
		return;
	}

	StopWebView2(measure);

	if (!measure->isStopping)
	{
		CreateWebView2(measure);
	}
}

void StopWebView2(Measure* measure)
{
	if (!measure)
		return;
	if (measure->isStopping)
		return;
	if (!measure->initialized && !measure->webView && !measure->webViewController && !measure->isCreationInProgress)
	{
		RmLog(measure->rm, LOG_ERROR, L"WebView2: Already stopped");
		return;
	}

	measure->isStopping = true;

	// Invalidate every callback still in flight (a pending creation is closed by its own handler).
	*measure->lifetime = false;
	measure->jsResults.clear();
	measure->jsPending.clear();
	CancelPendingDrag(measure); // also kills its poll timer on the skin window
	DetachSkinSubclass(measure);
	ReleaseWebViewWindow(measure);
	measure->isCreationInProgress = false;

	if (measure->webView)
	{
		measure->webView->Stop();
	}

	if (measure->webViewController)
	{
		measure->webViewController->put_IsVisible(FALSE);
		measure->webViewController->Close();
	}

	ReleaseWebViewObjects(measure);

	measure->initialized = false;
	measure->isFirstLoad = true;
	measure->hasOnUpdate = false;
	measure->frames.clear();
	measure->apiScriptId.clear();
	measure->apiScriptPending = false;
	measure->apiHostObjectAdded = false;

	measure->appliedRasterScale = 0.0;
	measure->appliedZoom = 0.0;
	measure->webViewArea = {};
	measure->dragJumpPending = false;
	measure->dragStarted = false;

	measure->eventBridgeReady = false;
	measure->eventScriptPending = false;
	measure->eventScriptId.clear();

	measure->displayState = DisplayState();
	measure->windowState = WindowState();

	measure->currentUrl.clear();
	measure->currentTitle.clear();
	if (!measure->faviconPath.empty()) DeleteFileW(measure->faviconPath.c_str());
	measure->faviconPath.clear();
	measure->faviconNavigationId = 0;
	measure->lastError.clear();
	measure->navigationInProgress = false;
	measure->lastNavigationFailed = false;
	measure->commandNavigation = false;
	measure->autoRetryNavigationId = 0;
	measure->navigationId = measure->supersededNavigationId = measure->stoppedNavigationId = 0;

	measure->SetStateAndNotify(-1);

	measure->RunAction(measure->onWebViewStopAction);

	measure->isStopping = false;
}
