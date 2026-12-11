/*
** Copyright (C) 2025 nstechbytes. All rights reserved.
*/

// User input: skin window subclass (drag, context menu, focus, DPI/monitor/work-area
// messages), the global Ctrl-key hook and scripted drag start/stop.

#include "Plugin.h"
#include "../API/RainmeterAPI.h"
#include <CommCtrl.h>
#include <algorithm>
#include <atomic>

#pragma comment(lib, "comctl32.lib")

static HMODULE g_hModule = nullptr;
static std::atomic<bool> g_ctrlDown{ false };   // either Ctrl key is down (maintained by the hook thread)
static std::atomic<bool> g_ctrlLeft{ false };
static std::atomic<bool> g_ctrlRight{ false };
static int g_hookUsers = 0;                      // measures that currently need the hook (UI thread only)

static void InstallKeyboardHook();
static void RemoveKeyboardHook();

static bool QueryCtrlDown()
{
	return (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
}

// The low-level keyboard hook sits in the path of every keystroke system-wide. It runs on its own thread (see
// "Ctrl state" below), and is only installed while a subclassed measure actually needs Ctrl tracking
// (Clickthrough >= 2). Safe to call repeatedly.
void SyncCtrlHook(Measure* m)
{
	if (!m) return;

	const bool want = m->subclassed && m->clickthrough >= 2;
	if (want == m->ctrlHookHeld) return;

	m->ctrlHookHeld = want;

	if (want)
	{
		if (g_hookUsers++ == 0) InstallKeyboardHook();
		m->isCtrlPressed = QueryCtrlDown(); // the cached state may be stale: the hook wasn't running
	}
	else if (--g_hookUsers <= 0)
	{
		g_hookUsers = 0;
		RemoveKeyboardHook();
	}
}

// Skin windows that currently have a subclass attached (with a per-window count). UI thread only: the hook
// thread never reads it (it posts to g_ctrlNotifyWindow, which forwards to these windows).
static std::unordered_map<HWND, int> g_skinWindows;

static bool AnyMouseButtonDown()
{
	return ((GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON) | GetAsyncKeyState(VK_MBUTTON)) & 0x8000) != 0;
}

// "Left" mouse button as the user perceives it (GetAsyncKeyState reads the physical buttons).
static bool IsPrimaryMouseDown()
{
	const int vk = GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON;
	return (GetAsyncKeyState(vk) & 0x8000) != 0;
}

static constexpr UINT kDragPollMs = 8;

// Disarms a pending Drag(threshold) and kills its poll timer. Also called by StopWebView2.
void CancelPendingDrag(Measure* m)
{
	if (!m || !m->dragPending) return;

	m->dragPending = false;
	if (m->skinWindow && IsWindow(m->skinWindow))
		KillTimer(m->skinWindow, reinterpret_cast<UINT_PTR>(m));
}

// Hands the drag to Rainmeter. We post the same WM_NCLBUTTONDOWN that DefWindowProc generates
// for a caption click, so Skin::OnSysCommand/OnMove own DPI, monitor switching, snapping,
// KeepOnScreen and position saving work normally.
static bool BeginSkinDrag(Measure* m, POINT cursor, POINT jump = {})
{
	ReleaseCapture();

	m->dragJump = jump;
	m->dragJumpPending = (jump.x != 0 || jump.y != 0);
	m->scriptedDrag = true;

	if (!PostMessage(m->skinWindow, WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(cursor.x, cursor.y)))
	{
		m->scriptedDrag = false;
		m->dragJumpPending = false;
		return false;
	}
	return true;
}

// threshold = logical pixels the cursor must travel (from the current position) before the drag really
// starts; it is scaled by the skin's DPI scale when checked (see WM_TIMER). 0 starts immediately.
// Returns true when the drag was started or armed.
bool StartSkinDrag(Measure* m, int threshold)
{
	if (!m || !m->initialized || m->isStopping || m->isDragging || m->dragPending || !m->skinWindow || !IsWindow(m->skinWindow))
		return false;

	if (!IsPrimaryMouseDown()) return false;

	POINT cursor{};
	if (!GetCursorPos(&cursor)) return false;

	// The page is untrusted input: keep the value sane (logical px).
	threshold = std::clamp(threshold, 0, 256);

	if (threshold == 0) return BeginSkinDrag(m, cursor);

	m->dragPendingOrigin = cursor;
	m->dragThreshold = static_cast<double>(threshold);

	// The timer id is the measure pointer: unique per measure, can't clash with Rainmeter's ids.
	if (!SetTimer(m->skinWindow, reinterpret_cast<UINT_PTR>(m), kDragPollMs, nullptr)) return false;

	m->dragPending = true;
	return true;
}

static LRESULT CALLBACK MeasureSubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
{
	Measure* m = reinterpret_cast<Measure*>(dwRefData);

	if (uMsg == WM_NCDESTROY)
	{
		RemoveWindowSubclass(hWnd, MeasureSubclassProc, uIdSubclass);
		return DefSubclassProc(hWnd, uMsg, wParam, lParam);
	}

	if (!m->initialized || m->isStopping || !m->webViewController) return DefSubclassProc(hWnd, uMsg, wParam, lParam);

	switch (uMsg)
	{
	case WM_TIMER:
	{
		if (wParam != reinterpret_cast<UINT_PTR>(m) || !m->dragPending) break;

		// Button released before (or exactly when) the threshold was reached: no drag.
		if (!IsPrimaryMouseDown())
		{
			CancelPendingDrag(m);
			return 0;
		}

		POINT cursor{};
		if (!GetCursorPos(&cursor))
		{
			CancelPendingDrag(m);
			return 0;
		}

		// Threshold is logical: scale it to physical px with the skin's current scale.
		const double skinDpiScale = m->rm ? RmGetSkinDpiScale(m->rm) : 0.0;
		const double scale = skinDpiScale > 0.0 ? skinDpiScale : 1.0;
		const double t = m->dragThreshold * scale;

		const POINT jump{ cursor.x - m->dragPendingOrigin.x, cursor.y - m->dragPendingOrigin.y };

		const double dx = static_cast<double>(jump.x);
		const double dy = static_cast<double>(jump.y);

		if (dx * dx + dy * dy < t * t) return 0;

		CancelPendingDrag(m);
		BeginSkinDrag(m, cursor, jump);
		return 0;
	}
	case WM_SYSCOMMAND:
	{
		if ((wParam & 0xFFF0) != SC_MOVE) break;

		if ((wParam & 0xF) == HTCAPTION && !AnyMouseButtonDown())
		{
			m->dragJumpPending = false;
			m->scriptedDrag = false;
			return 0;
		}

		// Catch-up jump: the distance the cursor travelled while the threshold was pending (see BeginSkinDrag).
		m->dragStartOffset = {};
		if (m->dragJumpPending)
		{
			m->dragJumpPending = false;
			RECT wr{};
			if (GetWindowRect(hWnd, &wr))
			{
				SetWindowPos(hWnd, nullptr, wr.left + m->dragJump.x, wr.top + m->dragJump.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
				m->dragStartOffset = m->dragJump;
			}
		}

		m->dragSource = m->scriptedDrag ? L"script" : ((wParam & 0xF) == HTCAPTION ? L"region" : L"keyboard");
		const bool refocus = m->scriptedDrag;

		bool alive = true;
		m->dragAliveFlag = &alive;
		m->isDragging = true;
		m->dragStarted = false;
		PrepareDrag(m);

		// A scripted drag has already passed its own threshold. A native one is still just a press:
		// it commits from WM_WINDOWPOSCHANGED once the window really moves.
		if (m->scriptedDrag)
		{
			m->dragStarted = true;
			DispatchDragEvent(m, DragPhase::Started);
		}

		const LRESULT result = DefSubclassProc(hWnd, uMsg, wParam, lParam);

		if (!alive) return result;

		const bool wasStarted = m->dragStarted;

		m->scriptedDrag = false;
		m->dragAliveFlag = nullptr;
		m->isDragging = false;
		m->dragStarted = false;

		if (refocus && m->webViewController) m->webViewController->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);

		// isDragging is false now, so nothing is throttled: flush pending state changes.
		SyncDisplayState(m);
		SyncWindowState(m);

		// A press that never moved was a click: no dragEnd without a dragStart.
		if (wasStarted) DispatchDragEvent(m, DragPhase::Ended);
		return result;
	}

	case WM_WINDOWPOSCHANGED:
	{
		const auto* wp = reinterpret_cast<const WINDOWPOS*>(lParam);
		const bool sizeTouched = (wp->flags & SWP_NOSIZE) == 0;

		// Rainmeter can finalize (and delete) the measure while it handles this message, e.g. when a script
		// deactivates or refreshes the skin: the token outlives the measure, so it is read again afterwards.
		const std::shared_ptr<bool> life = m->lifetime;
		const LRESULT result = DefSubclassProc(hWnd, uMsg, wParam, lParam);
		if (!*life) return result;

		if (m->initialized && !m->isStopping && m->webViewController)
		{
			if (sizeTouched)
			{
				SyncWebViewScale(m);
				SyncWebViewBounds(m);
			}

			SyncDisplayState(m);
			SyncWindowState(m);

			if (m->isDragging && IsEventEnabled(m, SkinEvent::Input))
			{
				// Commit the drag the first time the window has moved far enough to not be a click.
				if (!m->dragStarted && DragThresholdReached(m))
				{
					m->dragStarted = true;
					DispatchDragEvent(m, DragPhase::Started);
				}

				if (m->dragStarted) DispatchDragEvent(m, DragPhase::Moving);
			}

			if ((wp->flags & SWP_NOMOVE) == 0) m->webViewController->NotifyParentWindowPositionChanged();
		}
		return result;
	}

	case WM_CONTEXTMENU:
	{
		// Only a request that belongs to the page must not open the SkinMenu: the Menu key (or Shift+F10) while the
		// WebView has focus, or a right click over the WebView while it is interactive. Everything else is the
		// skin's: a right click outside the WebView area, and any click while the WebView is click-through
		// (CTRL held with Clickthrough=2, or Clickthrough=1), even if the WebView still has focus.
		if (!m->isWebViewFocused || m->isClickthroughActive) break;

		// Keyboard requests carry (-1, -1); mouse requests carry the cursor position in screen coordinates.
		const int x = static_cast<short>(LOWORD(lParam));
		const int y = static_cast<short>(HIWORD(lParam));
		if (x == -1 && y == -1) return 0;

		RECT rect{ m->webViewArea };
		MapWindowPoints(hWnd, nullptr, reinterpret_cast<POINT*>(&rect), 2);
		const POINT pt{ x, y };
		if (PtInRect(&rect, pt)) return 0;

		break;
	}

	case WM_SETCURSOR:
	{
		if (LOWORD(lParam) != HTCAPTION || HIWORD(lParam) != WM_RBUTTONDOWN) break;

		if (m->isClickthroughActive) break; // also covers Clickthrough=1

		const DWORD pos = GetMessagePos();
		const POINT pt{ static_cast<short>(LOWORD(pos)), static_cast<short>(HIWORD(pos)) };

		RECT rect{ m->webViewArea };
		MapWindowPoints(hWnd, nullptr, reinterpret_cast<POINT*>(&rect), 2);

		if (!PtInRect(&rect, pt)) break;

		PostMessage(hWnd, WM_APP_REGION_RMB, HTCAPTION, reinterpret_cast<LPARAM>(m));
		break;
	}

	case WM_APP_REGION_RMB:
		if (lParam == reinterpret_cast<LPARAM>(m))
		{
			RmExecute(m->skin, L"[!SkinMenu]");
			return 0;
		}
		break;

	case WM_APP_SYNC_WINDOW: // deferred window state check (see UpdateWindowBounds)
		if (lParam == reinterpret_cast<LPARAM>(m))
		{
			SyncWindowState(m);
			return 0;
		}
		break;

	case WM_NCLBUTTONDOWN:
		if (m->scriptedDrag)
		{
			// The press was inside the web content: give it (or keep) keyboard focus.
			m->webViewController->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
		}
		else if (GetFocus() != hWnd) // A click on the skin outside the WebView removes its focus.
		{
			SetFocus(nullptr);
		}
		return DefWindowProc(hWnd, uMsg, wParam, lParam);

	case WM_APP_CTRL_CHANGED:
	{
		const bool pressed = (wParam != 0);
		const bool changed = (m->isCtrlPressed != pressed);

		m->isCtrlPressed = pressed;

		if (!m->visible) break;

		if (changed && m->ctrlHookHeld) DispatchEvent(m, SkinEvent::Input, pressed ? L"{\"pressed\":true}" : L"{\"pressed\":false}", { L"ctrl" });

		if (m->clickthrough >= 2) ApplyClickthrough(m, false);

		break;
	}

	case WM_DPICHANGED:
	case WM_DISPLAYCHANGE:
	{
		const std::shared_ptr<bool> life = m->lifetime; // see WM_WINDOWPOSCHANGED
		const LRESULT result = DefSubclassProc(hWnd, uMsg, wParam, lParam);
		if (!*life) return result;

		if (m->initialized && !m->isStopping && m->webViewController)
		{
			SyncDisplayState(m, DisplaySync::Full);
			SyncWindowState(m);
			m->webViewController->NotifyParentWindowPositionChanged();
		}
		return result;
	}

	case WM_SETTINGCHANGE:
	{
		if (wParam != SPI_SETWORKAREA) break;

		SyncDisplayState(m, DisplaySync::WorkArea);
		m->webViewController->NotifyParentWindowPositionChanged();
		break;
	}
	}

	return DefSubclassProc(hWnd, uMsg, wParam, lParam);
}

void AttachSkinSubclass(Measure* m)
{
	if (!m || !m->skinWindow || m->subclassed) return;

	m->isCtrlPressed = QueryCtrlDown();

	++g_skinWindows[m->skinWindow];

	SetWindowSubclass(m->skinWindow, MeasureSubclassProc, reinterpret_cast<UINT_PTR>(m), reinterpret_cast<DWORD_PTR>(m));
	m->subclassed = true;

	SyncCtrlHook(m);
}

void DetachSkinSubclass(Measure* m)
{
	if (!m || !m->subclassed) return;

	m->subclassed = false;
	SyncCtrlHook(m); // releases the Ctrl hook when this was its last user

	RemoveWindowSubclass(m->skinWindow, MeasureSubclassProc, reinterpret_cast<UINT_PTR>(m));

	auto it = g_skinWindows.find(m->skinWindow);
	if (it != g_skinWindows.end() && --it->second <= 0) g_skinWindows.erase(it);
}

// ---------------------------------------------------------------------------------------------
// Ctrl state
//
// The low-level keyboard hook runs on its own thread. Windows calls a hook on the thread that installed it and
// holds every keystroke in the system until the callback returns, so on Rainmeter's UI thread a busy Rainmeter
// would delay typing everywhere, and a callback that takes too long gets the hook silently removed. This thread
// does nothing else: the callback only records the Ctrl keys and, when the combined state flips, posts one
// message to g_ctrlNotifyWindow, a message-only window on the UI thread that forwards it to the skin windows.
// ---------------------------------------------------------------------------------------------

static constexpr UINT kCtrlWatchdogMs = 100;
static UINT_PTR g_ctrlWatchdog = 0;        // hook thread only
static HHOOK g_kbHook = nullptr;           // written by the hook thread; read by the UI thread once it signals ready
static HANDLE g_hookThread = nullptr;      // UI thread only
static DWORD g_hookThreadId = 0;
static HWND g_ctrlNotifyWindow = nullptr;  // UI thread; kept for the life of the process (the DLL is pinned)

static void StartCtrlWatchdog();
static void StopCtrlWatchdog();

// Records the state of both Ctrl keys and, when the combined state flips, tells the UI thread.
// Runs on the hook thread (hook callback or watchdog timer).
static void UpdateCtrlState(bool left, bool right)
{
	g_ctrlLeft.store(left, std::memory_order_relaxed);
	g_ctrlRight.store(right, std::memory_order_relaxed);

	const bool now = left || right;
	const bool old = g_ctrlDown.exchange(now, std::memory_order_relaxed);
	if (now == old) return;

	if (now) StartCtrlWatchdog();
	else StopCtrlWatchdog();

	if (g_ctrlNotifyWindow) PostMessage(g_ctrlNotifyWindow, WM_APP_CTRL_CHANGED, static_cast<WPARAM>(now), 0);
}

// UI thread: passes a Ctrl change on to every skin window that has a subclass attached.
static LRESULT CALLBACK CtrlNotifyWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (uMsg == WM_APP_CTRL_CHANGED)
	{
		for (const auto& p : g_skinWindows)
		{
			if (IsWindow(p.first)) PostMessage(p.first, WM_APP_CTRL_CHANGED, wParam, 0);
		}
		return 0;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

static bool EnsureCtrlNotifyWindow()
{
	if (g_ctrlNotifyWindow) return true;

	static const wchar_t kClassName[] = L"RainmeterWebView2CtrlNotify";

	WNDCLASSEXW wc = { sizeof(wc) };
	wc.lpfnWndProc = CtrlNotifyWndProc;
	wc.hInstance = g_hModule;
	wc.lpszClassName = kClassName;
	if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;

	g_ctrlNotifyWindow = CreateWindowExW(0, kClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, g_hModule, nullptr);
	return g_ctrlNotifyWindow != nullptr;
}

// While Ctrl is believed to be down, periodically compare with the real key state. When input moves to
// the secure desktop (Ctrl+Alt+Del, Win+L, UAC prompts) the key-up never reaches the hook, so the
// tracked state would stay "pressed" forever. On that desktop GetAsyncKeyState reports every key as up,
// and after returning it reports the physical state, so a mismatch means we missed the release.
// The timer only exists while Ctrl is held, so it costs nothing the rest of the time. Hook thread only.
static void CALLBACK CtrlWatchdogProc(HWND, UINT, UINT_PTR, DWORD)
{
	if (!g_ctrlDown.load(std::memory_order_relaxed))
	{
		StopCtrlWatchdog();
		return;
	}

	if (!QueryCtrlDown()) UpdateCtrlState(false, false);
}

static void StartCtrlWatchdog()
{
	if (!g_ctrlWatchdog) g_ctrlWatchdog = SetTimer(nullptr, 0, kCtrlWatchdogMs, CtrlWatchdogProc);
}

static void StopCtrlWatchdog()
{
	if (g_ctrlWatchdog)
	{
		KillTimer(nullptr, g_ctrlWatchdog);
		g_ctrlWatchdog = 0;
	}
}

static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
	if (nCode == HC_ACTION)
	{
		auto* kb = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);

		if (kb->vkCode == VK_LCONTROL || kb->vkCode == VK_RCONTROL)
		{
			const bool down = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN);

			// Track both keys: releasing one while the other is still held must not read as "released".
			if (kb->vkCode == VK_LCONTROL) UpdateCtrlState(down, g_ctrlRight.load(std::memory_order_relaxed));
			else UpdateCtrlState(g_ctrlLeft.load(std::memory_order_relaxed), down);
		}
	}

	return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

// The hook thread: installs the hook, then pumps messages (the hook and the watchdog timer are delivered
// through this loop) until RemoveKeyboardHook posts WM_QUIT.
static DWORD WINAPI KeyboardHookThreadProc(LPVOID param)
{
	HANDLE ready = static_cast<HANDLE>(param);

	MSG msg;
	PeekMessageW(&msg, nullptr, WM_USER, WM_USER, PM_NOREMOVE); // creates this thread's message queue

	g_kbHook = SetWindowsHookExW(WH_KEYBOARD_LL, LowLevelKeyboardProc, g_hModule, 0);
	const bool installed = g_kbHook != nullptr;
	SetEvent(ready);
	if (!installed) return 1;

	// Ctrl already held when the hook starts: its release can be missed just the same.
	if (g_ctrlDown.load(std::memory_order_relaxed)) StartCtrlWatchdog();

	while (GetMessageW(&msg, nullptr, 0, 0) > 0) DispatchMessageW(&msg);

	StopCtrlWatchdog();
	UnhookWindowsHookEx(g_kbHook);
	g_kbHook = nullptr;
	return 0;
}

static void InstallKeyboardHook()
{
	if (g_hookThread) return;

	if (!g_hModule)
	{
		// Only the handle is needed here: the DLL is pinned in memory by Initialize (see PinModule in Plugin.cpp),
		// so no extra reference is taken.
		GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&LowLevelKeyboardProc), &g_hModule);
	}
	if (!g_hModule || !EnsureCtrlNotifyWindow()) return;

	// The hook starts mid-session: seed the key state instead of assuming "up".
	const bool left = (GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0;
	const bool right = (GetAsyncKeyState(VK_RCONTROL) & 0x8000) != 0;
	g_ctrlLeft.store(left, std::memory_order_relaxed);
	g_ctrlRight.store(right, std::memory_order_relaxed);
	g_ctrlDown.store(left || right, std::memory_order_relaxed);

	HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
	if (!ready) return;

	g_hookThread = CreateThread(nullptr, 0, KeyboardHookThreadProc, ready, 0, &g_hookThreadId);
	if (g_hookThread)
	{
		// Wait until the hook is in (or failed), so the thread's queue exists before RemoveKeyboardHook can post to it.
		const HANDLE waits[] = { ready, g_hookThread };
		const DWORD result = WaitForMultipleObjects(2, waits, FALSE, 2000);
		if (result != WAIT_OBJECT_0 || !g_kbHook)
		{
			// The hook couldn't be installed, or the thread didn't answer in time. (g_kbHook is set before the event.)
			PostThreadMessageW(g_hookThreadId, WM_QUIT, 0, 0);
			WaitForSingleObject(g_hookThread, 2000);
			CloseHandle(g_hookThread);
			g_hookThread = nullptr;
			g_hookThreadId = 0;
		}
	}
	CloseHandle(ready);
}

static void RemoveKeyboardHook()
{
	if (!g_hookThread) return;

	PostThreadMessageW(g_hookThreadId, WM_QUIT, 0, 0);
	WaitForSingleObject(g_hookThread, 2000);
	CloseHandle(g_hookThread);
	g_hookThread = nullptr;
	g_hookThreadId = 0;

	g_ctrlLeft.store(false, std::memory_order_relaxed);
	g_ctrlRight.store(false, std::memory_order_relaxed);
	g_ctrlDown.store(false, std::memory_order_relaxed);
}
