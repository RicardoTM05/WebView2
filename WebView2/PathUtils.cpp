/*
** Copyright (C) 2025 nstechbytes. All rights reserved.
*/

#include "PathUtils.h"
#include "Utils.h"
#include "../API/RainmeterAPI.h"
#include <stdexcept>
#include <vector>

std::wstring NormalizeUri(const std::wstring& uri)
{
	const std::wstring scheme_sep = L"://";
	auto scheme_pos = uri.find(scheme_sep);
	if (scheme_pos == std::wstring::npos) return uri;

	const std::wstring scheme = uri.substr(0, scheme_pos);
	const size_t after_scheme = scheme_pos + scheme_sep.length();

	if (scheme == L"file")
	{
		size_t last_slash = uri.find_last_of(L'/');
		if (last_slash != std::wstring::npos) return uri.substr(0, last_slash + 1);
		return uri;
	}

	size_t path_start = uri.find(L'/', after_scheme);
	if (path_start == std::wstring::npos) return uri + L"/";

	return uri.substr(0, path_start + 1);
}

bool IsRelativePath(const std::wstring& path)
{
	return !path.empty() && path[0] != L'/' && (path.length() < 2 || path[1] != L':');
}

void ToForwardSlashes(std::wstring& path)
{
	for (wchar_t& ch : path)
	{
		if (ch == L'\\') ch = L'/';
	}
}

std::wstring NormalizePath(void* rm, LPCWSTR path)
{
	if (!path || !*path) return {};

	std::wstring value = path;

	if (IsRelativePath(value))
	{
		if (LPCWSTR absolutePath = RmPathToAbsolute(rm, value.c_str())) value = absolutePath;
	}

	ToForwardSlashes(value);

	// Only the file name's extension counts: a folder on the way may have a dot in its name.
	const size_t nameStart = value.find_last_of(L'/');
	const size_t dotPos = value.find_last_of(L'.');
	if (dotPos == std::wstring::npos || (nameStart != std::wstring::npos && dotPos < nameStart))
	{
		RmLogF(rm, LOG_ERROR, L"WebView2: Execute \"%s\": the file has no extension, use a .js file.", value.c_str());
		return {};
	}

	const std::wstring extension = value.substr(dotPos);
	if (_wcsicmp(extension.c_str(), L".js") != 0)
	{
		RmLogF(rm, LOG_ERROR, L"WebView2: Execute \"%s\": %s files are not supported, use a .js file.", value.c_str(), extension.c_str());
		return {};
	}
	return value;
}

bool IsFilePathSyntax(LPCWSTR input)
{
	if (!input || input[0] == L'\0') return false;

	bool hasExtension = false;
	bool hasSeparator = false;

	const wchar_t* lastDot = nullptr;
	const wchar_t* p = input;

	while (*p) {
		if (wcschr(L"<>:\"|?*();'", *p)) {
			if (!(*p == L':' && p == input + 1)) return false;
		}

		if (*p == L'\\' || *p == L'/') {
			hasSeparator = true;
			lastDot = nullptr;
		}
		else if (*p == L'.') {
			lastDot = p;
		}
		p++;
	}

	if (lastDot != nullptr && lastDot != input) {
		if (!iswspace(*(lastDot + 1)) && *(lastDot + 1) != L'\0')  hasExtension = true;
	}

	bool hasSpace = (wcschr(input, L' ') != nullptr);

	if (hasSpace && !hasSeparator) {
		return false;
	}

	return hasSeparator || hasExtension;
}

std::wstring ReadScriptFile(const std::wstring& path)
{
	const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) throw std::runtime_error("the file can't be opened (it doesn't exist or can't be read)");

	std::vector<char> bytes;
	char chunk[16384];
	DWORD read = 0;
	BOOL ok = TRUE;
	while ((ok = ReadFile(file, chunk, sizeof(chunk), &read, nullptr)) && read > 0) bytes.insert(bytes.end(), chunk, chunk + read);
	CloseHandle(file);
	if (!ok) throw std::runtime_error("the file can't be read");

	const size_t n = bytes.size();
	if (n == 0) return std::wstring();

	const unsigned char* ub = reinterpret_cast<const unsigned char*>(bytes.data());

	// Detect BOMs
	if (n >= 3 && ub[0] == 0xEFu && ub[1] == 0xBBu && ub[2] == 0xBFu) {
		// UTF-8 with BOM -> skip BOM then convert
		return Utf8ToWstring(reinterpret_cast<const char*>(ub + 3), static_cast<int>(n - 3));
	}

	// UTF-16 with BOM, little or big endian
	const bool utf16le = n >= 2 && ub[0] == 0xFFu && ub[1] == 0xFEu;
	const bool utf16be = n >= 2 && ub[0] == 0xFEu && ub[1] == 0xFFu;
	if (utf16le || utf16be) {
		std::wstring out;
		out.reserve((n - 2) / 2);
		for (size_t i = 2; i + 1 < n; i += 2) {
			out.push_back(utf16le ? static_cast<wchar_t>(ub[i] | (ub[i + 1] << 8))
				: static_cast<wchar_t>((ub[i] << 8) | ub[i + 1]));
		}
		return out;
	}

	// No BOM: assume UTF-8 and convert
	return Utf8ToWstring(reinterpret_cast<const char*>(ub), static_cast<int>(n));
}
