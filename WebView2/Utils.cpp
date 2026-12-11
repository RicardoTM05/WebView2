/*
** Copyright (C) 2025 nstechbytes. All rights reserved.
*/

#include "Utils.h"
#include <cstdio>
#include <stdexcept>

std::wstring ToLower(std::wstring s)
{
	if (!s.empty()) CharLowerBuffW(s.data(), static_cast<DWORD>(s.size()));
	return s;
}

std::wstring Utf8ToWstring(const char* data, int len)
{
	if (len <= 0) return std::wstring();

	int required = MultiByteToWideChar(CP_UTF8, 0, data, len, nullptr, 0);
	if (required == 0) throw std::runtime_error("Utf8ToWstring: MultiByteToWideChar failed (size query)");

	std::wstring out;
	out.resize(required);
	int res = MultiByteToWideChar(CP_UTF8, 0, data, len, &out[0], required);
	if (res == 0) throw std::runtime_error("Utf8ToWstring: MultiByteToWideChar failed (conversion)");
	return out;
}

void AppendJsEscaped(std::wstring& out, const wchar_t* s)
{
	for (; *s; ++s)
	{
		const wchar_t ch = *s;
		switch (ch)
		{
		case L'\\': out += L"\\\\"; break;
		case L'"':  out += L"\\\""; break;
		case L'\n': out += L"\\n";  break;
		case L'\r': out += L"\\r";  break;
		case L'\t': out += L"\\t";  break;
		case 0x2028: out += L"\\u2028"; break;
		case 0x2029: out += L"\\u2029"; break;
		default:
			if (ch < 0x20)
			{
				wchar_t buf[8];
				swprintf_s(buf, L"\\u%04x", static_cast<unsigned>(ch));
				out += buf;
			}
			else
			{
				out.push_back(ch);
			}
		}
	}
}

std::wstring EscapeJsString(const std::wstring& in)
{
	std::wstring out;
	out.reserve(in.size() + 8);
	AppendJsEscaped(out, in.c_str());
	return out;
}

static bool ParseBool(const wchar_t* value)
{
	if (!value) return false;

	return _wcsicmp(value, L"true") == 0 || _wcsicmp(value, L"1") == 0 || _wcsicmp(value, L"yes") == 0 || _wcsicmp(value, L"on") == 0;
}

bool GetIniBool(CSimpleIniW& ini, bool& dirty, const wchar_t* section, const wchar_t* key, bool def)
{
	const wchar_t* value = ini.GetValue(section, key, nullptr);
	if (!value)
	{
		ini.SetValue(section, key, def ? L"true" : L"false");
		dirty = true;
		return def;
	}
	return ParseBool(value);
}

std::wstring GetIniString(CSimpleIniW& ini, bool& dirty, const wchar_t* section, const wchar_t* key, const wchar_t* def)
{
	const wchar_t* value = ini.GetValue(section, key, nullptr);
	if (!value)
	{
		ini.SetValue(section, key, def);
		dirty = true;
		return def;
	}
	return value;
}
