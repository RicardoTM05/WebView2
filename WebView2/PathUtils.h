/*
** Copyright (C) 2025 nstechbytes. All rights reserved.
*/

#pragma once

#include <Windows.h>
#include <string>

// Path and URI utilities
std::wstring NormalizeUri(const std::wstring& uri);
bool IsRelativePath(const std::wstring& path); // not starting with '/' or a drive letter ("C:")
void ToForwardSlashes(std::wstring& path);
std::wstring NormalizePath(void* rm, LPCWSTR path);
bool IsFilePathSyntax(LPCWSTR input);

// File reading utilities
std::wstring ReadScriptFile(const std::wstring& path);
