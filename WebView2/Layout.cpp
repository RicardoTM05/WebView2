/*
** Copyright (C) 2025 nstechbytes. All rights reserved.
*/

// WebView placement: bounds, DPI/zoom sync, meter updates, child window lookup and clickthrough state.

#include "Plugin.h"
#include "../API/RainmeterAPI.h"
#include <algorithm>
#include <cmath>

// Child windows of skins already assigned to a measure (UI thread only, like every plugin call)
static std::unordered_set<HWND> g_claimedWebViewWindows;

static void UpdateMeterBounds(Measure* m)
{
	if (!m || !m->webViewController) return;

	if (m->meterName.empty()) return;

	// Quoted: a section name can contain spaces.
	const std::wstring meter = L"\"" + m->meterName + L"\"";
	const std::wstring command =
		L"[!SetOption " + meter + L" X " + std::to_wstring(m->x) + L"]"
		L"[!SetOption " + meter + L" Y " + std::to_wstring(m->y) + L"]"
		L"[!SetOption " + meter + L" W " + std::to_wstring(m->width) + L"]"
		L"[!SetOption " + meter + L" H " + std::to_wstring(m->height) + L"]"
		L"[!UpdateMeter " + meter + L"][!Redraw]";

	RmExecute(m->skin, command.c_str());
}

// Pushes Rainmeter's DPI scale and zoom to the WebView. Rainmeter owns the scale, so the
// controller's own monitor-DPI detection is turned off at creation.
void SyncWebViewScale(Measure* m)
{
	if (!m || !m->webViewController || !m->rm) return;

	const double dpiScale = RmGetSkinDpiScale(m->rm);
	if (dpiScale > 0.0 && m->webViewController3 && dpiScale != m->appliedRasterScale)
	{
		if (SUCCEEDED(m->webViewController3->put_RasterizationScale(dpiScale))) m->appliedRasterScale = dpiScale;
	}

	// CSS viewport = physical size / (rasterization * zoom) = the skin's logical size.
	const double zoom = m->zoomFactor * RmGetSkinZoomScale(m->rm);
	if (zoom > 0.0 && zoom != m->appliedZoom)
	{
		if (SUCCEEDED(m->webViewController->put_ZoomFactor(zoom))) m->appliedZoom = zoom;
	}
}

// Recomputes the physical WebView rectangle from the logical options and the current skin scale.
bool SyncWebViewBounds(Measure* m, bool force)
{
	if (!m || !m->webViewController || m->isStopping || !m->rm) return false;

	const double s = RmGetSkinScale(m->rm);
	if (s <= 0.0) return false;

	RECT area =
	{
		static_cast<LONG>(std::lround((m->x + m->margin) * s)),
		static_cast<LONG>(std::lround((m->y + m->margin) * s)),
		static_cast<LONG>(std::lround((m->x + m->width - m->margin) * s)),
		static_cast<LONG>(std::lround((m->y + m->height - m->margin) * s))
	};
	// A negative size (W/H from an option, or a margin larger than half the area) becomes an empty area.
	area.right = (std::max)(area.right, area.left);
	area.bottom = (std::max)(area.bottom, area.top);

	if (!force && EqualRect(&area, &m->webViewArea)) return false;

	m->webViewArea = area;
	m->webViewController->put_Bounds(area);
	m->webViewController->NotifyParentWindowPositionChanged();
	return true;
}

// Sets the WebView area (as UpdateWebViewArea from JavaScript does). Negative sizes and margins become 0.
bool SetWebViewArea(Measure* m, int x, int y, int w, int h, int margin)
{
	if (!m) return false;

	w = (std::max)(w, 0);
	h = (std::max)(h, 0);
	margin = (std::max)(margin, 0);

	if (m->x == x && m->y == y && m->width == w && m->height == h && m->margin == margin) return false;

	m->x = x;
	m->y = y;
	m->width = w;
	m->height = h;
	m->margin = margin;

	UpdateWindowBounds(m);
	return true;
}

// Option-driven change (X/Y/W/H/Margin/MeterName): update the meter, then the WebView.
void UpdateWindowBounds(Measure* m)
{
	if (!m || !m->webViewController) return;

	UpdateMeterBounds(m);
	SyncWebViewBounds(m, true);

	// The meter update can resize the skin window. Rainmeter resizes its layered windows without sending
	// WM_WINDOWPOSCHANGED, so nothing else would notice: check now, and once more when the message queue
	// drains in case the bangs had not taken effect yet when they returned.
	if (IsEventEnabled(m, SkinEvent::Window))
	{
		SyncWindowState(m);
		if (m->skinWindow) PostMessage(m->skinWindow, WM_APP_SYNC_WINDOW, 0, reinterpret_cast<LPARAM>(m));
	}
}

void ReleaseWebViewWindow(Measure* m)
{
	if (!m || !m->webViewWindow) return;

	g_claimedWebViewWindows.erase(m->webViewWindow);
	m->webViewWindow = nullptr;
}

// Finds (once) the direct child of the skin window that hosts this measure's WebView.
// Candidates are children no other measure has claimed. Preference order:
//   1. the one whose rectangle equals this measure's WebView area
//   2. the oldest unclaimed one (controllers complete in creation order, and new
//      child windows are placed on top, so the oldest is last in z-order)
static HWND ResolveWebViewWindow(Measure* m)
{
	if (m->webViewWindow)
	{
		if (IsWindow(m->webViewWindow)) return m->webViewWindow;

		ReleaseWebViewWindow(m);   // window is gone (controller recreated), look again
	}

	if (!m->skinWindow || !m->webViewController) return nullptr;

	HWND exact = nullptr;
	HWND oldest = nullptr;

	for (HWND child = GetWindow(m->skinWindow, GW_CHILD);
		child != nullptr;
		child = GetWindow(child, GW_HWNDNEXT))
	{
		if (g_claimedWebViewWindows.count(child)) continue;

		oldest = child;   // keeps the last (oldest) unclaimed child

		if (!exact)
		{
			RECT r{};
			if (GetWindowRect(child, &r))
			{
				MapWindowPoints(nullptr, m->skinWindow, reinterpret_cast<POINT*>(&r), 2);
				if (EqualRect(&r, &m->webViewArea)) exact = child;
			}
		}
	}

	HWND pick = exact ? exact : oldest;
	if (pick)
	{
		g_claimedWebViewWindows.insert(pick);
		m->webViewWindow = pick;
	}
	return pick;
}

static void UpdateChildWindowState(Measure* m, bool enabled, bool shouldDefocus)
{
	if (!m || m->isStopping || !m->skinWindow || !IsWindow(m->skinWindow)) return;

	HWND child = ResolveWebViewWindow(m);
	if (!child) return;

	EnableWindow(child, enabled);

	if (!enabled && shouldDefocus)
	{
		HWND focused = GetFocus();
		if (focused && IsWindow(focused) && (focused == child || IsChild(child, focused))) SetFocus(nullptr);
	}
}

// Single source of truth for a measure's clickthrough state.
void ApplyClickthrough(Measure* m, bool shouldDefocus)
{
	if (!m) return;

	bool enabled = true;	// <= 0 : always interactive
	if (m->clickthrough == 1)      enabled = false;                // always clickthrough
	else if (m->clickthrough == 2) enabled = !m->isCtrlPressed;    // Ctrl makes it clickthrough
	else if (m->clickthrough >= 3) enabled = m->isCtrlPressed;     // Ctrl makes it interactive

	m->isClickthroughActive = !enabled;
	UpdateChildWindowState(m, enabled, shouldDefocus);
}

bool Move(Measure* m, int x, int y)
{
	if (!m || !m->skinWindow) return false;

	RECT rect{};
	if (!GetWindowRect(m->skinWindow, &rect) || (rect.left == x && rect.top == y)) return false;

	return SetWindowPos(m->skinWindow, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE) != FALSE;
}
