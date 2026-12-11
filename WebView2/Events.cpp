/*
** Copyright (C) 2025 nstechbytes. All rights reserved.
*/

// Events reach the page as a single "CustomEvents" DOM event. detail.event names the category and
// detail.changes lists everything that changed in that batch (one DOM event per batch, never one per change):
//   Display - the monitor the skin is on and its work area
//   Window  - the skin window itself (position, size, scale, visibility, WebView area)
//   Input   - user interaction (drag, Ctrl key)
//   Skin    - skin settings (scale, transparency, click through, draggable, z position)
//
// Each Sync* function caches a snapshot and dispatches only when the new snapshot differs. Every event
// carries the full current snapshot; a page that needs the previous values keeps them itself.

#include "Plugin.h"
#include "Utils.h"
#include "../API/RainmeterAPI.h"
#include <ShellScalingApi.h>
#include <cmath>
#include <cstdio>
#include <algorithm>

#pragma comment(lib, "Shcore.lib")

static constexpr auto kThrottleInterval = std::chrono::milliseconds(16);

const wchar_t* EventName(SkinEvent ev)
{
	switch (ev)
	{
	case SkinEvent::Display:      return L"Display";
	case SkinEvent::Window:       return L"Window";
	case SkinEvent::Input:        return L"Input";
	case SkinEvent::SkinSettings: return L"Skin";
	}
	return L"";
}

// Builds an event's detail object: {"event":"<name>","changes":[...],<snapshot fields>}. The result is valid JSON
// and a valid JS object literal, so both delivery paths below use it as is. `json` is the snapshot as an object
// literal ("{...}", or empty for none): its fields are spliced in after ours.
static void AppendDetail(std::wstring& out, const wchar_t* eventName, const std::wstring& json, const ChangeList& changes)
{
	out += L"{\"event\":\"";
	AppendJsEscaped(out, eventName);
	out += L"\",\"changes\":[";
	for (size_t i = 0; i < changes.size(); ++i)
	{
		if (i) out += L',';
		out += L'"';
		AppendJsEscaped(out, changes[i]);
		out += L'"';
	}
	out += L']';

	if (json.size() > 2)
	{
		out += L',';
		out.append(json, 1, std::wstring::npos); // the snapshot's fields and its closing brace
	}
	else out += L'}';
}

bool DispatchEvent(Measure* m, SkinEvent ev, const std::wstring& json, const ChangeList& changes)
{
	if (!IsEventEnabled(m, ev) || !m->initialized || m->isStopping || !m->webView) return false;
	if (changes.empty()) return false;

	static std::wstring msg; // reused: no allocation per event once it has grown (UI thread only)
	msg.clear();

	if (m->eventBridgeReady)
	{
		// {"__rm":1,"d":<detail>}: the bridge dispatches `d` as the DOM event's detail.
		msg += L"{\"__rm\":1,\"d\":";
		AppendDetail(msg, EventName(ev), json, changes);
		msg += L'}';

		if (SUCCEEDED(m->webView->PostWebMessageAsJson(msg.c_str()))) return true;
		msg.clear();
	}

	// Fallback (bridge not registered yet, or the post failed): one script per event.
	msg += L"window.dispatchEvent(new CustomEvent(\"CustomEvents\",{detail:";
	AppendDetail(msg, EventName(ev), json, changes);
	msg += L"}));";

	return SUCCEEDED(m->webView->ExecuteScript(msg.c_str(), nullptr));
}

// ---------------------------------------------------------------------------------------------
// JSON helpers
// ---------------------------------------------------------------------------------------------

// Builds an event's JSON text. Decimals have three places and a '.' whatever the system language (the plugin's
// own C runtime always uses the "C" locale), and bools are JSON true / false.
class JsonText
{
public:
	JsonText& operator<<(const wchar_t* s) { text += s; return *this; }
	JsonText& operator<<(const std::wstring& s) { text += s; return *this; }
	JsonText& operator<<(int v) { return Format(L"%d", v); }
	JsonText& operator<<(long v) { return Format(L"%ld", v); }
	JsonText& operator<<(unsigned int v) { return Format(L"%u", v); }
	JsonText& operator<<(unsigned long v) { return Format(L"%lu", v); }
	JsonText& operator<<(double v) { return Format(L"%.3f", v); }
	JsonText& operator<<(float v) { return Format(L"%.3f", static_cast<double>(v)); }
	JsonText& operator<<(bool v) { text += v ? L"true" : L"false"; return *this; }

	void clear() { text.clear(); }
	const std::wstring& str() const { return text; }

private:
	template <typename T>
	JsonText& Format(const wchar_t* format, T value)
	{
		wchar_t buffer[64];
		const int length = _snwprintf_s(buffer, _TRUNCATE, format, value); // -1 if it doesn't fit: nothing is added
		if (length > 0) text.append(buffer, static_cast<size_t>(length));
		return *this;
	}

	std::wstring text;
};

// One buffer reused for every event (plugin calls all run on the UI thread). The returned reference is only valid
// until the next MakeJson() call: callers build and send one event at a time and never nest.
static JsonText& MakeJson()
{
	static JsonText js;
	js.clear();
	return js;
}

static void AppendRect(JsonText& js, const RECT& r)
{
	js << L"{\"x\":" << r.left << L",\"y\":" << r.top
		<< L",\"width\":" << (r.right - r.left)
		<< L",\"height\":" << (r.bottom - r.top) << L"}";
}

static bool Differs(double a, double b) { return std::fabs(a - b) > 1e-6; }

// ---------------------------------------------------------------------------------------------
// Display
// ---------------------------------------------------------------------------------------------

struct MonitorEnumCtx { HMONITOR target; int index; int found; };

static BOOL CALLBACK MonitorEnumProc(HMONITOR hMon, HDC, LPRECT, LPARAM lp)
{
	auto* ctx = reinterpret_cast<MonitorEnumCtx*>(lp);
	if (hMon == ctx->target) { ctx->found = ctx->index; return FALSE; }
	ctx->index++;
	return TRUE;
}

// 1-based index in enumeration order (may not match Rainmeter's @N numbering exactly)
static int MonitorIndexOf(HMONITOR monitor)
{
	MonitorEnumCtx ctx = { monitor, 1, 0 };
	EnumDisplayMonitors(nullptr, nullptr, MonitorEnumProc, reinterpret_cast<LPARAM>(&ctx));
	return ctx.found;
}

static void AppendDisplayFields(JsonText& js, const DisplayState& s)
{
	js << L"\"index\":" << s.index
		<< L",\"count\":" << s.count
		<< L",\"device\":\"" << EscapeJsString(s.device) << L"\""
		<< L",\"primary\":" << s.primary
		<< L",\"dpi\":" << s.dpi
		<< L",\"dpiFactor\":" << (s.dpi / 96.0)
		<< L",\"refreshRate\":" << s.refreshRate
		<< L",\"bounds\":";
	AppendRect(js, s.bounds);
	js << L",\"workArea\":";
	AppendRect(js, s.workArea);
}

// Everything the Display event reports about a monitor. `previous` (an earlier snapshot, or null) supplies the
// DPI when it can't be read and, when `full` is false, the comparatively expensive index and refresh rate.
bool QueryDisplayState(HMONITOR monitor, DisplayState& out, const DisplayState* previous, bool full)
{
	if (!monitor) return false;

	MONITORINFOEXW mi = {};
	mi.cbSize = sizeof(mi);
	if (!GetMonitorInfoW(monitor, &mi)) return false;

	out = DisplayState();
	out.valid = true;
	out.monitor = monitor;
	out.count = GetSystemMetrics(SM_CMONITORS);
	out.device = mi.szDevice;
	out.primary = (mi.dwFlags & MONITORINFOF_PRIMARY) != 0;
	out.bounds = mi.rcMonitor;
	out.workArea = mi.rcWork;

	UINT dpiX = 0, dpiY = 0;
	out.dpi = SUCCEEDED(GetDpiForMonitor(monitor, MDT_EFFECTIVE_DPI, &dpiX, &dpiY)) ? dpiX : (previous ? previous->dpi : 96);

	if (!full && previous)
	{
		out.index = previous->index;
		out.refreshRate = previous->refreshRate;
		return true;
	}

	out.index = MonitorIndexOf(monitor);

	DEVMODEW dm = {};
	dm.dmSize = sizeof(dm);
	out.refreshRate = EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm) ? dm.dmDisplayFrequency : 0;

	return true;
}

// The monitor snapshot as the JSON object the Display event carries.
std::wstring DisplayStateJson(const DisplayState& state)
{
	auto& js = MakeJson();
	js << L"{";
	AppendDisplayFields(js, state);
	js << L"}";
	return js.str();
}

void SyncDisplayState(Measure* m, DisplaySync mode)
{
	if (!m || !IsEventEnabled(m, SkinEvent::Display) || m->isStopping || !m->skinWindow || !IsWindow(m->skinWindow)) return;

	// Read-only view of the cached snapshot: no copy (it owns a heap string). It is replaced,
	// not modified, once we know something changed.
	const DisplayState& old = m->displayState;

	// Events start with "init"; nothing is sent (or cached) before that.
	if (!old.valid && mode != DisplaySync::Init) return;

	HMONITOR monitor = MonitorFromWindow(m->skinWindow, MONITOR_DEFAULTTONEAREST);
	if (!monitor) return;

	const int monitorCount = GetSystemMetrics(SM_CMONITORS);

	// Fast path for WM_WINDOWPOSCHANGED (hundreds per second while dragging): nothing in the display
	// snapshot can change while the window stays on the same monitor. Bounds, work area, DPI and
	// refresh rate change through WM_DISPLAYCHANGE / WM_DPICHANGED (Full) or SPI_SETWORKAREA (WorkArea).
	if (mode == DisplaySync::Light && old.valid && old.monitor == monitor && old.count == monitorCount) return;

	// Index and refresh rate are comparatively expensive: only re-query when needed.
	const bool full = mode == DisplaySync::Full || mode == DisplaySync::Init || !old.valid || old.monitor != monitor || old.count != monitorCount;

	DisplayState cur;
	if (!QueryDisplayState(monitor, cur, old.valid ? &old : nullptr, full)) return;

	ChangeList reasons;
	const bool isInit = (mode == DisplaySync::Init);

	if (isInit)
	{
		reasons.push(L"init");
	}
	else
	{
		if (old.monitor != cur.monitor || old.device != cur.device || old.index != cur.index) reasons.push(L"monitor");
		if (old.count != cur.count) reasons.push(L"count");
		if (old.primary != cur.primary) reasons.push(L"primary");
		if (old.dpi != cur.dpi) reasons.push(L"dpi");
		if (old.refreshRate != cur.refreshRate) reasons.push(L"refreshRate");
		if (!EqualRect(&old.bounds, &cur.bounds)) reasons.push(L"bounds");
		if (!EqualRect(&old.workArea, &cur.workArea)) reasons.push(L"workArea");
	}

	if (reasons.empty()) return;

	auto& js = MakeJson();
	js << L"{";
	AppendDisplayFields(js, cur);
	js << L"}";

	m->displayState = std::move(cur);

	DispatchEvent(m, SkinEvent::Display, js.str(), reasons);
}

// ---------------------------------------------------------------------------------------------
// Window
// ---------------------------------------------------------------------------------------------

static void AppendWindowFields(JsonText& js, const WindowState& s)
{
	js << L"\"window\":";
	AppendRect(js, s.rect);
	js << L",\"skinScale\":" << s.skinScale
		<< L",\"skinDpiFactor\":" << s.skinDpiFactor
		<< L",\"skinZoomFactor\":" << s.skinZoomFactor
		<< L",\"visible\":" << s.visible
		<< L",\"area\":{\"x\":" << s.areaX << L",\"y\":" << s.areaY
		<< L",\"width\":" << s.areaWidth << L",\"height\":" << s.areaHeight
		<< L",\"margin\":" << s.areaMargin << L"},\"webView\":";
	AppendRect(js, s.webView);
}

void SyncWindowState(Measure* m, bool init)
{
	if (!m || !IsEventEnabled(m, SkinEvent::Window) || m->isStopping || !m->rm || !m->skinWindow || !IsWindow(m->skinWindow)) return;

	const WindowState old = m->windowState;

	// Events start with "init"; nothing is sent (or cached) before that.
	if (!old.valid && !init) return;

	WindowState cur;
	cur.valid = true;
	if (!GetWindowRect(m->skinWindow, &cur.rect)) return;
	cur.skinScale = RmGetSkinScale(m->rm);
	cur.skinDpiFactor = RmGetSkinDpiScale(m->rm);
	cur.skinZoomFactor = RmGetSkinZoomScale(m->rm);
	cur.visible = m->visible;
	cur.areaX = m->x;
	cur.areaY = m->y;
	cur.areaWidth = m->width;
	cur.areaHeight = m->height;
	cur.areaMargin = m->margin;
	cur.webView = m->webViewArea;

	ChangeList reasons;

	if (init)
	{
		reasons.push(L"init");
	}
	else
	{
		const bool pos = old.rect.left != cur.rect.left || old.rect.top != cur.rect.top;
		const bool size = (old.rect.right - old.rect.left) != (cur.rect.right - cur.rect.left) ||
			(old.rect.bottom - old.rect.top) != (cur.rect.bottom - cur.rect.top);
		const bool scale = Differs(old.skinScale, cur.skinScale) || Differs(old.skinDpiFactor, cur.skinDpiFactor) || Differs(old.skinZoomFactor, cur.skinZoomFactor);
		const bool vis = old.visible != cur.visible;
		const bool area = old.areaX != cur.areaX || old.areaY != cur.areaY || old.areaWidth != cur.areaWidth ||
			old.areaHeight != cur.areaHeight || old.areaMargin != cur.areaMargin;

		// While dragging, pure position changes are held back. The cache is left untouched so the diff
		// survives, and the drag-end path flushes it. With Input enabled the page already follows the drag
		// through dragMove (which carries the window rectangle), so they wait for the drag to end; otherwise
		// they are throttled.
		if (m->isDragging && pos && !size && !scale && !vis && !area)
		{
			if (IsEventEnabled(m, SkinEvent::Input)) return;
			if (std::chrono::steady_clock::now() - m->windowLastEventTime < kThrottleInterval) return;
		}

		if (pos) reasons.push(L"position");
		if (size) reasons.push(L"size");
		if (scale) reasons.push(L"scale");
		if (vis) reasons.push(L"visibility");
		if (area) reasons.push(L"area");
	}

	m->windowState = cur;

	if (reasons.empty()) return;

	m->windowLastEventTime = std::chrono::steady_clock::now();

	auto& js = MakeJson();
	js << L"{";
	AppendWindowFields(js, cur);
	js << L"}";

	DispatchEvent(m, SkinEvent::Window, js.str(), reasons);
}

// ---------------------------------------------------------------------------------------------
// Input (drag). The Ctrl key is dispatched from Input.cpp.
// ---------------------------------------------------------------------------------------------

// Captures the origin of a drag when the move loop begins. Nothing is dispatched here:
// the page only hears about the drag once DragThresholdReached() is true.
void PrepareDrag(Measure* m)
{
	if (!m || !m->skinWindow) return;

	RECT wr{};
	if (!GetWindowRect(m->skinWindow, &wr)) return;

	const auto now = std::chrono::steady_clock::now();

	m->dragStartRect = wr;
	OffsetRect(&m->dragStartRect, -m->dragStartOffset.x, -m->dragStartOffset.y);
	m->dragLastRect = m->dragStartRect;
	m->dragStartTime = now;
	m->dragLastEventTime = now;
}

// The OS's own click-vs-drag distance, measured on the window from where the press began.
bool DragThresholdReached(Measure* m)
{
	if (!m || !m->skinWindow) return false;

	RECT wr{};
	if (!GetWindowRect(m->skinWindow, &wr)) return false;

	const UINT dpi = GetDpiForWindow(m->skinWindow);
	const int t = (std::max)(GetSystemMetricsForDpi(SM_CXDRAG, dpi), GetSystemMetricsForDpi(SM_CYDRAG, dpi));

	const double dx = static_cast<double>(wr.left - m->dragStartRect.left);
	const double dy = static_cast<double>(wr.top - m->dragStartRect.top);

	return dx * dx + dy * dy >= static_cast<double>(t) * t;
}

void DispatchDragEvent(Measure* m, DragPhase phase)
{
	if (!m || !IsEventEnabled(m, SkinEvent::Input) || !m->skinWindow) return;

	const auto now = std::chrono::steady_clock::now();

	RECT wr{};
	if (!GetWindowRect(m->skinWindow, &wr)) return;

	POINT cursor{};
	GetCursorPos(&cursor);

	const wchar_t* reason = L"dragMove";

	switch (phase)
	{
	case DragPhase::Started:
		reason = L"dragStart";
		break;

	case DragPhase::Moving:
		if (EqualRect(&wr, &m->dragLastRect)) return;
		if (now - m->dragLastEventTime < kThrottleInterval) return;
		break;

	case DragPhase::Ended:
		reason = L"dragEnd";
		break;
	}

	const double elapsed = std::chrono::duration<double, std::milli>(now - m->dragStartTime).count();

	auto& js = MakeJson();
	js << L"{\"source\":\"" << m->dragSource << L"\""
		<< L",\"cursor\":{\"x\":" << cursor.x << L",\"y\":" << cursor.y << L"}"
		<< L",\"delta\":{\"x\":" << (wr.left - m->dragStartRect.left)
		<< L",\"y\":" << (wr.top - m->dragStartRect.top) << L"}"
		<< L",\"movement\":{\"x\":" << (wr.left - m->dragLastRect.left)
		<< L",\"y\":" << (wr.top - m->dragLastRect.top) << L"}"
		<< L",\"elapsed\":" << elapsed
		<< L",\"window\":";
	AppendRect(js, wr);
	js << L"}";

	m->dragLastRect = wr;
	m->dragLastEventTime = now;

	DispatchEvent(m, SkinEvent::Input, js.str(), { reason });
}

// ---------------------------------------------------------------------------------------------
// Skin settings
// ---------------------------------------------------------------------------------------------

void DispatchSkinSettingChange(Measure* m, int change)
{
	if (!IsEventEnabled(m, SkinEvent::SkinSettings) || !m->rm || !m->skinWindow || !IsWindow(m->skinWindow)) return;

	const wchar_t* reason = nullptr;
	if (change < 0) reason = L"init";
	else
	{
		switch (static_cast<RmSkinSettingChange>(change))
		{
		case RmSkinSettingChange::Scale:        reason = L"scale"; break;
		case RmSkinSettingChange::Transparency: reason = L"transparency"; break;
		case RmSkinSettingChange::ClickThrough: reason = L"clickThrough"; break;
		case RmSkinSettingChange::Draggable:    reason = L"draggable"; break;
		case RmSkinSettingChange::ZPosition:    reason = L"zPosition"; break;
		default: break;
		}
	}
	if (!reason) return; // a setting this plugin version doesn't know about

	auto& js = MakeJson();
	js << L"{\"skinScale\":" << RmGetSkinScale(m->rm)
		<< L",\"skinDpiFactor\":" << RmGetSkinDpiScale(m->rm)
		<< L",\"skinZoomFactor\":" << RmGetSkinZoomScale(m->rm)
		<< L",\"transparency\":" << RmGetSkinTransparency(m->rm)
		<< L",\"clickThrough\":" << RmGetSkinClickThrough(m->rm)
		<< L",\"draggable\":" << RmGetSkinDraggable(m->rm)
		<< L",\"zPosition\":" << RmGetSkinZPos(m->rm)
		<< L"}";

	DispatchEvent(m, SkinEvent::SkinSettings, js.str(), { reason });
}

// ---------------------------------------------------------------------------------------------
// CustomEvents option
// ---------------------------------------------------------------------------------------------

// Parses the CustomEvents option: a comma-separated list of event names (Display, Window, Input, Skin),
// "all" or "none" (case-insensitive).
// Empty or "none" means no events; "none" next to event names adds nothing. Unknown names are logged and ignored.
uint32_t ParseEventMask(void* rm, const wchar_t* list)
{
	uint32_t mask = 0;
	if (!list) return mask;

	const wchar_t* p = list;
	while (*p)
	{
		const wchar_t* end = wcschr(p, L',');
		if (!end) end = p + wcslen(p);

		const wchar_t* b = p;
		const wchar_t* e = end;
		while (b < e && iswspace(*b)) ++b;
		while (e > b && iswspace(e[-1])) --e;

		if (e > b)
		{
			const std::wstring token(b, e);

			if (_wcsicmp(token.c_str(), L"all") == 0) mask |= kAllSkinEvents;
			else if (_wcsicmp(token.c_str(), L"none") == 0) {} // explicit "no events"
			else
			{
				bool found = false;
				for (SkinEvent ev : { SkinEvent::Display, SkinEvent::Window, SkinEvent::Input, SkinEvent::SkinSettings })
				{
					if (_wcsicmp(token.c_str(), EventName(ev)) == 0)
					{
						mask |= static_cast<uint32_t>(ev);
						found = true;
						break;
					}
				}

				if (!found && rm)
					RmLogF(rm, LOG_WARNING, L"WebView2: Unknown event \"%s\" in CustomEvents (use Display, Window, Input, Skin, All or None).", token.c_str());
			}
		}

		p = *end ? end + 1 : end;
	}
	return mask;
}

// Sends "init" for the given events (only those that are enabled dispatch anything). Display first.
void SendInitEvents(Measure* m, uint32_t events)
{
	if (!m || !events) return;

	if (events & static_cast<uint32_t>(SkinEvent::Display)) SyncDisplayState(m, DisplaySync::Init);
	if (events & static_cast<uint32_t>(SkinEvent::Window)) SyncWindowState(m, true);
	if (events & static_cast<uint32_t>(SkinEvent::SkinSettings)) DispatchSkinSettingChange(m, -1);
}
