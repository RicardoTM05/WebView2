/*
** Copyright (C) 2025 nstechbytes. All rights reserved.
*/

#pragma once

#include <Windows.h>
#include <string>
#include "Ini/SimpleIni.h"

// String utilities
std::wstring ToLower(std::wstring s);
std::wstring Utf8ToWstring(const char* data, int len);

// Appends `s` escaped so it can sit safely inside a double-quoted JS (and JSON) string literal
void AppendJsEscaped(std::wstring& out, const wchar_t* s);
std::wstring EscapeJsString(const std::wstring& in);

// INI file utilities
bool GetIniBool(CSimpleIniW& ini, bool& dirty, const wchar_t* section, const wchar_t* key, bool def);
std::wstring GetIniString(CSimpleIniW& ini, bool& dirty, const wchar_t* section, const wchar_t* key, const wchar_t* def);
