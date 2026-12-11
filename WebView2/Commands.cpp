/*
** Copyright (C) 2025 nstechbytes. All rights reserved.
*/

// Bang and section-variable entry points: ExecuteBang (WebView/Navigate/Open/Execute), CallJS and the
// Url/Title/Error/Favicon/CanGoBack/CanGoForward section variables.

#include "Plugin.h"
#include "Utils.h"
#include "PathUtils.h"
#include <algorithm>
#include <cstring>
#include <vector>
#include "../API/RainmeterAPI.h"

// Runs a script from the Execute command. An exception that it throws, a syntax error included, is reported in
// the Rainmeter log and in the DevTools console, since nothing else would show it. Runtimes without
// ExecuteScriptWithResult just run it.
static void RunExecuteScript(Measure* m, const std::wstring& script, const std::wstring& source)
{
	auto webView21 = m->webView.try_query<ICoreWebView2_21>();
	if (!webView21)
	{
		m->webView->ExecuteScript(script.c_str(), nullptr);
		return;
	}

	webView21->ExecuteScriptWithResult(script.c_str(),
		Callback<ICoreWebView2ExecuteScriptWithResultCompletedHandler>(
			[m, life = m->lifetime, source](HRESULT hr, ICoreWebView2ExecuteScriptResult* result) -> HRESULT
			{
				if (!*life || FAILED(hr) || !result) return S_OK;

				BOOL succeeded = TRUE;
				if (FAILED(result->get_Succeeded(&succeeded)) || succeeded) return S_OK;

				wil::com_ptr_nothrow<ICoreWebView2ScriptException> exception;
				if (FAILED(result->get_Exception(&exception)) || !exception) return S_OK;

				wil::unique_cotaskmem_string name;
				wil::unique_cotaskmem_string message;
				UINT32 line = 0;
				UINT32 column = 0;
				exception->get_Name(&name);
				exception->get_Message(&message);
				exception->get_LineNumber(&line);
				exception->get_ColumnNumber(&column);

				// The message usually starts with the error's name and ends with a stack trace: keep its first line,
				// and add the name only when it isn't there already. Line and column are zero-based.
				const std::wstring errorName = name && *name.get() ? name.get() : L"Error";
				std::wstring text = message ? message.get() : L"";
				text.erase((std::min)(text.find_first_of(L"\r\n"), text.size()));
				if (text.empty()) text = errorName;
				else if (text.compare(0, errorName.size(), errorName) != 0) text = errorName + L": " + text;
				text += L" (line " + std::to_wstring(line + 1) + L", column " + std::to_wstring(column + 1) + L")";

				RmLogF(m->rm, LOG_WARNING, L"WebView2: Execute %s: %s", source.c_str(), text.c_str());

				if (m->webView)
				{
					std::wstring js = L"console.error(\"WebView2: Execute ";
					AppendJsEscaped(js, source.c_str());
					js += L": ";
					AppendJsEscaped(js, text.c_str());
					js += L"\")";
					m->webView->ExecuteScript(js.c_str(), nullptr);
				}
				return S_OK;
			}).Get());
}

// The browser's own pages (edge://history, edge://downloads...) act on the user's data: a skin must not script them,
// or it could delete history entries without the user knowing. Execute and CallJS refuse to run there.
static bool IsBrowserPage(const Measure* m)
{
	wil::unique_cotaskmem_string source;
	if (!m->webView || FAILED(m->webView->get_Source(&source)) || !source) return false;
	return _wcsnicmp(source.get(), L"edge:", 5) == 0 || _wcsnicmp(source.get(), L"chrome:", 7) == 0;
}

// What each command needs after its name, for the warning when it's missing. Null for an unknown command.
static const wchar_t* CommandParameterHint(const std::wstring& action, const wchar_t** name)
{
	static const struct { const wchar_t* name; const wchar_t* hint; } kCommands[] =
	{
		{ L"WebView",  L"Start, Stop or Restart" },
		{ L"Navigate", L"a URL, or Home, Back, Forward, Reload or Stop" },
		{ L"Open",     L"DevTools or TaskManager" },
		{ L"Execute",  L"JavaScript code or a .js file" },
	};
	for (const auto& c : kCommands)
	{
		if (_wcsicmp(action.c_str(), c.name) == 0)
		{
			*name = c.name;
			return c.hint;
		}
	}
	return nullptr;
}

static std::wstring Trimmed(const std::wstring& s)
{
	const size_t begin = s.find_first_not_of(L" \t");
	if (begin == std::wstring::npos) return {};
	return s.substr(begin, s.find_last_not_of(L" \t") - begin + 1);
}

PLUGIN_EXPORT void ExecuteBang(void* data, LPCWSTR args)
{
	Measure* measure = (Measure*)data;
	if (!measure) return;

	if (measure->disabled)
	{
		RmLogF(measure->rm, LOG_WARNING, L"WebView2: Failed to execute \"%s\" - The measure is disabled", args);
		return;
	}

	if (!measure->isRuntimeInstalled)
	{
		RmLog(measure->rm, LOG_ERROR, L"WebView2: WebView2 Runtime is not installed.");
		return;
	}

	const std::wstring command = Trimmed(args ? args : L"");

	const size_t spacePos = command.find(L' ');
	const std::wstring action = (spacePos != std::wstring::npos) ? command.substr(0, spacePos) : command;
	const std::wstring param = (spacePos != std::wstring::npos) ? Trimmed(command.substr(spacePos + 1)) : L"";

	if (action.empty())
	{
		RmLog(measure->rm, LOG_WARNING, L"WebView2: No command given. Use WebView, Navigate, Open or Execute.");
		return;
	}

	if (param.empty())
	{
		const wchar_t* name = nullptr;
		if (const wchar_t* hint = CommandParameterHint(action, &name))
		{
			RmLogF(measure->rm, LOG_WARNING, L"WebView2: The %s command needs %s.", name, hint);
			return;
		}
	}

	if (_wcsicmp(action.c_str(), L"WebView") == 0)
	{
		if (_wcsicmp(param.c_str(), L"Start") == 0)
		{
			CreateWebView2(measure);
			return;
		}
		else if (_wcsicmp(param.c_str(), L"Stop") == 0)
		{
			StopWebView2(measure);
			return;
		}
		else if (_wcsicmp(param.c_str(), L"Restart") == 0)
		{
			RestartWebView2(measure);
			return;
		}
		else
		{
			RmLogF(measure->rm, LOG_ERROR, L"WebView2: Unknown WebView command - %s", param.c_str());
			return;
		}
	}

	if (!measure->webView)
	{
		RmLogF(measure->rm, LOG_WARNING, L"WebView2: Failed to execute command \"%s\" - WebView not running", action.c_str());
		return;
	}

	if (_wcsicmp(action.c_str(), L"Navigate") == 0)
	{
		// A navigation that is still loading ends because of the command, not because it failed: mark it so its
		// completion isn't reported as a failed load (see NavigationCompleted). The mark is set before the call,
		// since WebView2 may raise the navigation events during it, and undone if the call fails.
		const auto cancelAndRun = [measure](bool stopped, auto&& call)
			{
				uint64_t& mark = stopped ? measure->stoppedNavigationId : measure->supersededNavigationId;
				const uint64_t previous = mark;
				MarkNavigationCancelled(measure, stopped);
				if (!stopped) measure->commandNavigation = true; // a reload from a command is not the error page retrying
				if (FAILED(call()))
				{
					mark = previous;
					measure->commandNavigation = false;
				}
			};

		if (_wcsicmp(param.c_str(), L"Stop") == 0)
		{
			cancelAndRun(true, [measure] { return measure->webView->Stop(); });
		}
		else if (_wcsicmp(param.c_str(), L"Reload") == 0)
		{
			cancelAndRun(false, [measure] { return measure->webView->Reload(); });
		}
		else if (_wcsicmp(param.c_str(), L"Back") == 0)
		{
			BOOL canGoBack = FALSE;
			measure->webView->get_CanGoBack(&canGoBack);
			if (canGoBack) cancelAndRun(false, [measure] { return measure->webView->GoBack(); });
		}
		else if (_wcsicmp(param.c_str(), L"Forward") == 0)
		{
			BOOL canGoForward = FALSE;
			measure->webView->get_CanGoForward(&canGoForward);
			if (canGoForward) cancelAndRun(false, [measure] { return measure->webView->GoForward(); });
		}
		else if (_wcsicmp(param.c_str(), L"Home") == 0)
		{
			cancelAndRun(false, [measure] { return measure->webView->Navigate(measure->url.c_str()); });
		}
		else
		{
			cancelAndRun(false, [measure, &param] { return measure->webView->Navigate(param.c_str()); });
		}
	}
	else if (_wcsicmp(action.c_str(), L"Open") == 0)
	{
		if (_wcsicmp(param.c_str(), L"DevTools") == 0) measure->webView->OpenDevToolsWindow();
		else if (_wcsicmp(param.c_str(), L"TaskManager") == 0)
		{
			if (measure->webView6) measure->webView6->OpenTaskManagerWindow();
			else RmLog(measure->rm, LOG_WARNING, L"WebView2: Task Manager is not available in the WebView2 runtime version currently being used.");
		}
		else RmLogF(measure->rm, LOG_ERROR, L"WebView2: Unknown Open command - %s", param.c_str());
	}
	else if (_wcsicmp(action.c_str(), L"Execute") == 0)
	{
		if (IsBrowserPage(measure))
		{
			RmLog(measure->rm, LOG_WARNING, L"WebView2: Execute doesn't run on the browser's own pages (edge://).");
			return;
		}

		// Variables are expanded for the file check only (#@# can reach the plugin unexpanded): inline code
		// runs exactly as written.
		LPCWSTR expandedPtr = RmReplaceVariables(measure->rm, param.c_str());
		const std::wstring expanded = expandedPtr ? expandedPtr : param;

		if (IsFilePathSyntax(expanded.c_str()))
		{
			std::wstring path;
			try {
				path = NormalizePath(measure->rm, expanded.c_str()); // logs why when it refuses the path
				if (path.empty()) return;

				const std::wstring script = ReadScriptFile(path);
				if (script.empty())
				{
					RmLogF(measure->rm, LOG_WARNING, L"WebView2: Execute \"%s\": the file is empty.", path.c_str());
					return;
				}

				RunExecuteScript(measure, script, L"\"" + path + L"\"");
			}
			catch (const std::exception& ex) {
				const std::wstring target = path.empty() ? expanded : path;
				try {
					const std::wstring reason = Utf8ToWstring(ex.what(), static_cast<int>(std::strlen(ex.what())));
					RmLogF(measure->rm, LOG_ERROR, L"WebView2: Execute \"%s\": %s.", target.c_str(), reason.c_str());
				}
				catch (...) {
					RmLogF(measure->rm, LOG_ERROR, L"WebView2: Execute \"%s\": unknown error.", target.c_str());
				}
			}
		}
		else
		{
			RunExecuteScript(measure, param, L"script");
		}
	}
	else RmLogF(measure->rm, LOG_ERROR, L"WebView2: Unknown command - %s", action.c_str());
}

// ---------------------------------------------------------------------------------------------
// CallJS result cache
// ---------------------------------------------------------------------------------------------

static constexpr size_t kMaxJsCacheEntries = 256;
static constexpr auto kJsPendingTimeout = std::chrono::seconds(5);

// Keeps the cache bounded: past the cap, drop the least recently used half.
static void TrimJsCache(Measure* m)
{
	if (m->jsResults.size() <= kMaxJsCacheEntries) return;

	std::vector<uint64_t> stamps;
	stamps.reserve(m->jsResults.size());
	for (const auto& kv : m->jsResults) stamps.push_back(kv.second.lastUsed);

	auto mid = stamps.begin() + stamps.size() / 2;
	std::nth_element(stamps.begin(), mid, stamps.end());
	const uint64_t cutoff = *mid;

	for (auto it = m->jsResults.begin(); it != m->jsResults.end();)
	{
		if (it->second.lastUsed < cutoff) it = m->jsResults.erase(it);
		else ++it;
	}
}

// Drops pending markers whose completion never arrived (e.g. page navigated away mid-call).
static void TrimJsPending(Measure* m, std::chrono::steady_clock::time_point now)
{
	if (m->jsPending.size() <= kMaxJsCacheEntries) return;

	for (auto it = m->jsPending.begin(); it != m->jsPending.end();)
	{
		if (now - it->second >= kJsPendingTimeout) it = m->jsPending.erase(it);
		else ++it;
	}
}

// A JavaScript function reference: identifier segments separated by dots ("getTemp", "api.weather.get").
// The name is pasted into the script as code, so anything else is refused.
static bool IsValidJsFunctionName(const wchar_t* s)
{
	if (!s || !*s) return false;

	bool segmentStart = true;
	for (; *s; ++s)
	{
		const wchar_t ch = *s;

		if (ch == L'.')
		{
			if (segmentStart) return false; // leading or doubled dot
			segmentStart = true;
			continue;
		}

		const bool letter = (ch >= L'a' && ch <= L'z') || (ch >= L'A' && ch <= L'Z') || ch == L'_' || ch == L'$';
		const bool digit = ch >= L'0' && ch <= L'9';
		if (!(letter || (digit && !segmentStart))) return false;

		segmentStart = false;
	}
	return !segmentStart; // no trailing dot
}

// Decodes the JSON string literal ExecuteScript returns for a string result ("a \"b\"\n" -> a "b" + newline).
static std::wstring DecodeJsonString(const wchar_t* json)
{
	const size_t n = wcslen(json);
	if (n < 2 || json[0] != L'"' || json[n - 1] != L'"') return json; // not a string literal: keep as is

	auto hexValue = [](wchar_t ch) -> int
		{
			if (ch >= L'0' && ch <= L'9') return ch - L'0';
			if (ch >= L'a' && ch <= L'f') return ch - L'a' + 10;
			if (ch >= L'A' && ch <= L'F') return ch - L'A' + 10;
			return -1;
		};

	std::wstring out;
	out.reserve(n);

	for (size_t i = 1; i < n - 1; ++i)
	{
		const wchar_t ch = json[i];
		if (ch != L'\\' || i + 1 >= n - 1)
		{
			out.push_back(ch);
			continue;
		}

		const wchar_t esc = json[++i];
		switch (esc)
		{
		case L'n': out.push_back(L'\n'); break;
		case L'r': out.push_back(L'\r'); break;
		case L't': out.push_back(L'\t'); break;
		case L'b': out.push_back(L'\b'); break;
		case L'f': out.push_back(L'\f'); break;
		case L'u':
		{
			unsigned code = 0;
			size_t k = 0;
			for (; k < 4 && i + 1 + k < n - 1; ++k)
			{
				const int v = hexValue(json[i + 1 + k]);
				if (v < 0) break;
				code = (code << 4) | static_cast<unsigned>(v);
			}

			if (k == 4)
			{
				out.push_back(static_cast<wchar_t>(code)); // surrogate pairs arrive as two escapes: UTF-16 either way
				i += 4;
			}
			else out.push_back(L'u'); // malformed escape: keep the letter
			break;
		}
		default: out.push_back(esc); break; // \" \\ \/
		}
	}
	return out;
}

// ---------------------------------------------------------------------------------------------
// Section variables: [Measure:Url()], [Measure:Title()], [Measure:Error()], [Measure:Favicon()],
// [Measure:CanGoBack()] and [Measure:CanGoForward()]. They need DynamicVariables=1 where they're used.
// ---------------------------------------------------------------------------------------------

// Rainmeter copies the returned string right away, so the measure's own string can be returned as is.
static LPCWSTR ReturnSectionValue(void* data, std::wstring Measure::* member)
{
	const Measure* measure = static_cast<Measure*>(data);
	return measure ? (measure->*member).c_str() : L"";
}

// The same as the measure's string value: a section variable, for consistency with the others.
PLUGIN_EXPORT LPCWSTR Url(void* data, const int, const WCHAR*[]) { return ReturnSectionValue(data, &Measure::currentUrl); }
PLUGIN_EXPORT LPCWSTR Title(void* data, const int, const WCHAR*[]) { return ReturnSectionValue(data, &Measure::currentTitle); }
PLUGIN_EXPORT LPCWSTR Error(void* data, const int, const WCHAR*[]) { return ReturnSectionValue(data, &Measure::lastError); }
// The page's icon, or the DefaultFavicon option when it has none.
PLUGIN_EXPORT LPCWSTR Favicon(void* data, const int, const WCHAR*[])
{
	Measure* measure = static_cast<Measure*>(data);
	if (!measure) return L"";

	RequestFavicon(measure); // the first call starts saving icons; it shows on the next update
	return measure->FaviconValue().c_str();
}

// "1" when the WebView can go back (or forward), "0" otherwise or while it isn't running.
static LPCWSTR CanGo(void* data, bool back)
{
	Measure* measure = static_cast<Measure*>(data);
	if (!measure || !measure->webView || measure->isStopping) return L"0";

	BOOL can = FALSE;
	if (back) measure->webView->get_CanGoBack(&can);
	else measure->webView->get_CanGoForward(&can);
	return can ? L"1" : L"0";
}

PLUGIN_EXPORT LPCWSTR CanGoBack(void* data, const int, const WCHAR*[]) { return CanGo(data, true); }
PLUGIN_EXPORT LPCWSTR CanGoForward(void* data, const int, const WCHAR*[]) { return CanGo(data, false); }

PLUGIN_EXPORT LPCWSTR CallJS(void* data, const int argc, const WCHAR* argv[])
{
	Measure* measure = (Measure*)data;

	if (!measure || measure->disabled) return L"";
	if (!measure->initialized || !measure->webView) return L"";
	if (argc == 0 || !argv[0]) return L"";

	if (IsBrowserPage(measure))
	{
		measure->buffer = L"Error: Not available on edge:// pages";
		return measure->buffer.c_str();
	}

	if (!IsValidJsFunctionName(argv[0]))
	{
		measure->buffer = L"Error: Invalid function name";
		return measure->buffer.c_str();
	}

	// Build unique key for this call: functionName<US>arg1<US>arg2... (the unit separator can't clash with an argument)
	std::wstring key = argv[0];
	for (int i = 1; i < argc; i++)
	{
		key += L'\x1f';
		if (argv[i]) key += argv[i];
	}

	// The latest answer of this function whatever its arguments (see below). Never clashes with a call key.
	const std::wstring latestKey = std::wstring(argv[0]) + L'\x1e';

	const uint64_t tick = ++measure->jsTick;
	const auto now = std::chrono::steady_clock::now();

	// Don't stack up calls: if the previous one for this key hasn't answered yet, just serve the cache.
	const auto pending = measure->jsPending.find(key);
	const bool inFlight = pending != measure->jsPending.end() && now - pending->second < kJsPendingTimeout;

	if (!inFlight)
	{
		// Build JavaScript call: functionName("arg1", "arg2", ...). Arguments are escaped string literals.
		const std::wstring name = argv[0];
		std::wstring jsCode = L"(function() { try { if (typeof " + name + L" === 'function') { var result = " + name + L"(";

		for (int i = 1; i < argc; i++)
		{
			if (i > 1) jsCode += L", ";
			jsCode += L'"';
			if (argv[i]) AppendJsEscaped(jsCode, argv[i]);
			jsCode += L'"';
		}

		jsCode += L"); return result !== undefined ? String(result) : ''; } return 'Function not found'; } catch(e) { return 'Error: ' + e.message; } })();";

		TrimJsPending(measure, now);
		measure->jsPending[key] = now;

		const HRESULT hr = measure->webView->ExecuteScript(jsCode.c_str(), Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
			[measure, key, latestKey, life = measure->lifetime](HRESULT errorCode, LPCWSTR resultObjectAsJson) -> HRESULT
			{
				if (!*life) return S_OK; // measure stopped or finalized while the call was in flight

				measure->jsPending.erase(key);

				if (SUCCEEDED(errorCode) && resultObjectAsJson)
				{
					std::wstring result = DecodeJsonString(resultObjectAsJson);

					if (!result.empty() && result != L"null")
					{
						auto& entry = measure->jsResults[key];
						entry.value = std::move(result);
						entry.lastUsed = measure->jsTick;

						// Keep the function's latest answer too: it is served while the answer for new arguments is on its way
						auto& latest = measure->jsResults[latestKey];
						latest.value = entry.value;
						latest.lastUsed = measure->jsTick;
						TrimJsCache(measure);
					}
				}
				return S_OK;
			}
		).Get()
		);

		if (FAILED(hr)) measure->jsPending.erase(key);
	}

	// Return the cached result for these exact arguments. When there is none yet (the arguments changed since
	// the last call, e.g. a counter), return the function's previous answer instead: the new one arrives
	// asynchronously and is shown on the next update. "0" only until the function has answered once.
	const auto cached = measure->jsResults.find(key);
	if (cached != measure->jsResults.end())
	{
		cached->second.lastUsed = tick;
		measure->buffer = cached->second.value;
	}
	else
	{
		const auto latest = measure->jsResults.find(latestKey);
		if (latest != measure->jsResults.end())
		{
			latest->second.lastUsed = tick;
			measure->buffer = latest->second.value;
		}
		else measure->buffer = L"0";
	}

	return measure->buffer.c_str();
}
