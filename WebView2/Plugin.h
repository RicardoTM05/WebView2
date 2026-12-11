/*
** Copyright (C) 2025 nstechbytes. All rights reserved.
*/

#pragma once

#include <Windows.h>
#include <WebView2.h>
#include "Ini/SimpleIni.h"
#include <wil/com.h>
#include <wrl.h>
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <chrono>
#include <initializer_list>

using namespace Microsoft::WRL;

extern wil::com_ptr_nothrow<ITypeLib> g_typeLib;

#define WM_APP_CTRL_CHANGED (WM_APP + 100)
#define WM_APP_REGION_RMB (WM_APP + 200)
#define WM_APP_SYNC_WINDOW (WM_APP + 300) // Deferred check of the skin window state (see UpdateWindowBounds)

struct DisplayState
{
	bool valid = false;
	HMONITOR monitor = nullptr;
	int index = 0;
	int count = 0;
	std::wstring device;
	bool primary = false;
	UINT dpi = 96;
	DWORD refreshRate = 0;
	RECT bounds{};
	RECT workArea{};
};

struct WindowState
{
	bool valid = false;
	RECT rect{};
	double skinScale = 0.0;
	double skinDpiFactor = 0.0;
	double skinZoomFactor = 0.0;
	bool visible = true;

	// The plugin's WebView area: the logical X/Y/W/H/Margin as they stand now (UpdateWebViewArea changes
	// them) and the resulting rectangle in physical pixels, relative to the skin window.
	int areaX = 0;
	int areaY = 0;
	int areaWidth = 0;
	int areaHeight = 0;
	int areaMargin = 0;
	RECT webView{};
};

// Light:    for high-frequency triggers (WM_WINDOWPOSCHANGED). Returns immediately while the window
//           is still on the same monitor and the monitor count is unchanged.
// WorkArea: like Light but never early-outs; used when the work area may have changed (SPI_SETWORKAREA).
// Full:     also re-queries refresh rate and monitor index (WM_DISPLAYCHANGE, WM_DPICHANGED).
// Init:     re-queries everything and always dispatches "init".
enum class DisplaySync { Light, WorkArea, Full, Init };

// Events a page can receive (bit flags). The names (see EventName) are what the CustomEvents option lists
// and what the page reads in detail.event.
enum class SkinEvent : uint32_t
{
	Display = 1u << 0, // "Display"
	Window = 1u << 1, // "Window"
	Input = 1u << 2, // "Input"
	SkinSettings = 1u << 3, // "Skin"
};

constexpr uint32_t kAllSkinEvents = static_cast<uint32_t>(SkinEvent::Display) | static_cast<uint32_t>(SkinEvent::Window) |
static_cast<uint32_t>(SkinEvent::Input) | static_cast<uint32_t>(SkinEvent::SkinSettings);

struct Measure
{
	void* rm = nullptr;
	void* skin = nullptr;
	HWND skinWindow = nullptr;
	HWND webViewWindow = nullptr;
	LPCWSTR measureName = nullptr;
	LPCWSTR skinName = nullptr;

	wchar_t osLocale[LOCALE_NAME_MAX_LENGTH] = { 0 };
	std::wstring meterName;
	std::wstring userDataFolder;
	std::wstring configPath;
	std::wstring extensionsPath;
	std::wstring url;
	std::wstring rawUrl;  // Url option exactly as read; url is derived from it (see Reload)
	std::wstring currentUrl;
	std::wstring hostName;
	std::wstring hostPath;
	std::wstring hostUri;
	std::wstring userAgent;

	// Drag state (the drag itself runs inside Rainmeter's SC_MOVE modal loop)
	bool isDragging = false;
	bool* dragAliveFlag = nullptr;
	// Pending drag: armed by Drag(threshold), committed once the cursor travels far enough
	bool  dragPending = false;
	POINT dragPendingOrigin = {};
	double dragThreshold = 0.0;
	POINT dragJump = {};
	bool  dragJumpPending = false;

	uint32_t eventsEnabled = 0;      // SkinEvent bits enabled by the CustomEvents option
	std::wstring customEventsRaw;    // CustomEvents option as read (parsed only when it changes)
	std::wstring eventScriptId;      // id of the registered event bridge script (empty = not registered)
	bool eventScriptPending = false; // bridge registration in flight
	bool eventBridgeReady = false;   // the document-created script that turns web messages into DOM events is registered

	const wchar_t* dragSource = L"region";
	POINT dragStartOffset = {};
	RECT  dragStartRect{};
	RECT  dragLastRect{};
	std::chrono::steady_clock::time_point dragStartTime{};
	std::chrono::steady_clock::time_point dragLastEventTime{};
	bool  dragStarted = false;

	// Last values read from the skin's W/H/X/Y/Margin options. UpdateWebViewArea() (JavaScript) changes
	// the effective values below, so Reload compares against these, not against the effective ones.
	int optWidth = 0;
	int optHeight = 0;
	int optX = 0;
	int optY = 0;
	int optMargin = 0;

	int width = 0;
	int height = 0;
	int x = 0;
	int y = 0;
	int margin = 0;
	int clickthrough = 2;
	double zoomFactor = 1.0;
	bool disabled = false;
	bool autoStart = true;
	bool visible = true;
	bool notifications = false;
	bool zoomControl = true;
	bool newWindow = false;
	bool assistiveFeatures = true;
	bool hostSecurity = true;
	bool hostOrigin = true;
	int apiAccess = 0;               // ApiAccess option: 0 = off, 1 = main frame, 2 = main frame and every iframe

	bool subclassed = false;
	bool initialized = false;
	bool isCreationInProgress = false;
	bool isClickthroughActive = false;
	bool isStopping = false;
	bool isFinalizing = false;   // the skin is unloading or refreshing: its sections may already be gone
	bool isFirstLoad = true;
	bool hasOnUpdate = false;    // the loaded page defines window.OnUpdate (see NavigationCompleted)
	uint32_t documentId = 0;     // bumped for every new document (ContentLoading)
	bool isCtrlPressed = false;
	bool ctrlHookHeld = false;   // this measure currently counts as a user of the global Ctrl hook
	bool isWebViewFocused = false;
	bool isVirtualHostEnabled = false;
	bool isFileAccessEnabled = false;
	bool scriptedDrag = false;

	bool apiHostObjectAdded = false;
	bool apiScriptPending = false;   // AddScriptToExecuteOnDocumentCreated is in flight (avoids registering it twice)
	std::wstring apiScriptId;
	std::vector<wil::com_ptr_nothrow<ICoreWebView2Frame>> frames;

	std::wstring onWebViewLoadAction;
	std::wstring onWebViewFailAction;
	std::wstring onWebViewStopAction;
	std::wstring onStateChangeAction;
	std::wstring onUrlChangeAction;
	std::wstring onPageFirstLoadAction;
	std::wstring onPageLoadStartAction;
	std::wstring onPageLoadingAction;
	std::wstring onPageDOMLoadAction;
	std::wstring onPageLoadFinishAction;
	std::wstring onPageReloadAction;
	std::wstring onPageLoadFailAction;
	std::wstring onTitleChangeAction;
	std::wstring onFaviconChangeAction;

	// Main-frame navigation tracking. Every navigation has an id: a completion that isn't the latest navigation's,
	// or that a Navigate command replaced while it was loading, is ignored (it would report a finished page while
	// the new one is still loading).
	uint64_t navigationId = 0;            // the latest navigation that started
	uint64_t supersededNavigationId = 0;  // replaced by Navigate URL/Home/Reload/Back/Forward while loading
	uint64_t stoppedNavigationId = 0;     // stopped with Navigate Stop: ends normally, not as a failure
	bool navigationInProgress = false;
	bool lastNavigationFailed = false;    // the page shows WebView2's error page
	bool commandNavigation = false;       // the next navigation comes from a Navigate command
	uint64_t autoRetryNavigationId = 0;  // the error page reloading itself (Chromium retries after 1 s, 5 s, 30 s...)
	std::wstring lastError;               // $Error$: WebErrorStatus name of the last failed navigation
	std::wstring currentTitle;            // $Title$
	std::wstring faviconPath;             // PNG of the page's icon, empty when it has none
	std::wstring defaultFavicon;          // DefaultFavicon option (absolute path): returned when the page has no icon
	uint64_t faviconNavigationId = 0;     // the navigation during which FaviconChanged was last raised
	bool faviconRequested = false;        // the skin used Favicon(): icons are saved from then on (see FaviconsWanted)

	CSimpleIniW userSettingsFile;
	CSimpleIniW extensionsFile;
	bool userSettingsChanged = false;
	bool extensionsChanged = false;

	wil::com_ptr_nothrow<ICoreWebView2Environment> webViewEnvironment;
	wil::com_ptr_nothrow<ICoreWebView2Controller> webViewController;
	wil::com_ptr_nothrow<ICoreWebView2Controller3> webViewController3;
	wil::com_ptr_nothrow<ICoreWebView2> webView;
	wil::com_ptr_nothrow<ICoreWebView2_3> webView3;
	wil::com_ptr_nothrow<ICoreWebView2_6> webView6;
	wil::com_ptr_nothrow<ICoreWebView2Settings> webViewSettings;
	wil::com_ptr_nothrow<ICoreWebView2Settings2> webViewSettings2;

	RECT webViewArea{};
	double appliedRasterScale = 0.0;   // last RasterizationScale we pushed
	double appliedZoom = 0.0;          // last ZoomFactor we pushed

	std::wstring buffer;  // return value of CallJS
	// Cache for CallJS results. Bounded (see Commands.cpp) and cleared on stop.
	struct JsCacheEntry { std::wstring value; uint64_t lastUsed = 0; };
	std::unordered_map<std::wstring, JsCacheEntry> jsResults;
	std::unordered_map<std::wstring, std::chrono::steady_clock::time_point> jsPending; // CallJS calls awaiting an answer
	uint64_t jsTick = 0;

	// Liveness token. Every async WebView2 callback captures a copy and bails out when it reads false.
	// Set to false by StopWebView2 and Finalize; a fresh token is made on each CreateWebView2.
	std::shared_ptr<bool> lifetime = std::make_shared<bool>(true);
	bool isRuntimeInstalled = false;
	bool extensionsEnabled = false;  // UserSettings.ini [Environment] Extensions, captured when the WebView is created
	int state = -1; // Integer number to show the internal state of WebView and Navigation

	Measure();

	void SetStateAndNotify(int newState);
	HRESULT CreateEnvironmentHandler(HRESULT result, ICoreWebView2Environment* env);
	HRESULT CreateControllerHandler(HRESULT result, ICoreWebView2Controller* controller);
	HRESULT FailWebView(HRESULT hr, const wchar_t* logMessage);
	void RunAction(const std::wstring& action); // runs a bang option (On...Action) if it is set
	// What Favicon() and $Favicon$ return: the page's icon, or DefaultFavicon when it has none.
	const std::wstring& FaviconValue() const { return faviconPath.empty() ? defaultFavicon : faviconPath; }

	DisplayState displayState;
	WindowState windowState;
	std::chrono::steady_clock::time_point windowLastEventTime{};
};

void CreateWebView2(Measure* measure);
void StopWebView2(Measure* measure);
void RestartWebView2(Measure* measure);
void PromptRuntimeDownload(HWND owner, const wchar_t* message, const wchar_t* title);
// Marks the navigation that is still loading as replaced (stopped = false) or stopped (stopped = true).
void MarkNavigationCancelled(Measure* measure, bool stopped);
// Starts saving the page's icon: called the first time the skin asks for it.
void RequestFavicon(Measure* measure);
void ApplyClickthrough(Measure* measure, bool shouldDefocus = true);
void UpdateWindowBounds(Measure* measure);
void SetApiAccess(Measure* measure, int level);
void AttachSkinSubclass(Measure* measure);
void DetachSkinSubclass(Measure* measure);
void ReleaseWebViewWindow(Measure* measure);
bool Move(Measure* measure, int x, int y);
void SyncWebViewScale(Measure* measure);
bool StartSkinDrag(Measure* measure, int threshold = 0);
void CancelPendingDrag(Measure* measure);
bool SyncWebViewBounds(Measure* measure, bool force = false);
bool SetWebViewArea(Measure* measure, int x, int y, int w, int h, int margin);

// Keyboard hook (Input.cpp)
// The global Ctrl hook is installed on demand: only while at least one subclassed measure uses
// Clickthrough >= 2. Call this after anything that changes that condition.
void SyncCtrlHook(Measure* measure);

bool UriStartsWithOrigin(const wchar_t* uri, const std::wstring& origin);
bool IsLocalHostUrl(std::wstring_view url);
bool IsTrustedLocalUri(const Measure* m, const wchar_t* uri);
bool QueryDisplayState(HMONITOR monitor, DisplayState& out, const DisplayState* previous = nullptr, bool full = true);
void SyncDisplayState(Measure* measure, DisplaySync mode = DisplaySync::Light);
// What changed in one event batch. Fixed capacity, so building a batch never allocates.
struct ChangeList
{
	static constexpr size_t kMax = 8;

	ChangeList() = default;
	ChangeList(std::initializer_list<const wchar_t*> list) { for (const wchar_t* s : list) push(s); }

	void push(const wchar_t* s) { if (count < kMax) items[count++] = s; }
	bool empty() const { return count == 0; }
	size_t size() const { return count; }
	const wchar_t* operator[](size_t i) const { return items[i]; }

private:
	const wchar_t* items[kMax] = {};
	size_t count = 0;
};

bool DispatchEvent(Measure* measure, SkinEvent ev, const std::wstring& json, const ChangeList& changes);
inline bool IsEventEnabled(const Measure* m, SkinEvent ev) { return m && (m->eventsEnabled & static_cast<uint32_t>(ev)) != 0; }
const wchar_t* EventName(SkinEvent ev);
uint32_t ParseEventMask(void* rm, const wchar_t* list);
void SendInitEvents(Measure* measure, uint32_t events);
void SetCustomEvents(Measure* measure, uint32_t mask);
void DispatchSkinSettingChange(Measure* measure, int change); // RmSkinSettingChange value, or -1 for "init"
bool DragThresholdReached(Measure* measure);
void SyncWindowState(Measure* measure, bool init = false);
void PrepareDrag(Measure* measure);
const std::wstring& GetPluginVersion();
std::wstring DisplayStateJson(const DisplayState& state);

enum class DragPhase { Started, Moving, Ended };
void DispatchDragEvent(Measure* measure, DragPhase phase);

std::wstring GetHostName(const std::wstring& input, bool origin);
