/*
** Copyright (C) 2025 nstechbytes. All rights reserved.
*/

#include "HostObjectRmAPI.h"
#include "Plugin.h"

namespace
{
	HRESULT ReturnString(LPCWSTR value, BSTR* result)
	{
		*result = SysAllocString(value ? value : L"");
		return *result ? S_OK : E_OUTOFMEMORY;
	}

	bool IsMissing(const VARIANT& v) { return v.vt == VT_ERROR || v.vt == VT_EMPTY; }

	// The optional defaultValue argument of the Read* methods, converted to the type each method needs.
	// A missing argument, or one that can't be converted, gives "" / 0.
	class DefaultString
	{
	public:
		explicit DefaultString(const VARIANT& v)
		{
			VariantInit(&converted);
			if (v.vt == VT_BSTR)
			{
				if (v.bstrVal) value = v.bstrVal;
			}
			else if (!IsMissing(v) && SUCCEEDED(VariantChangeType(&converted, const_cast<VARIANT*>(&v), 0, VT_BSTR)) && converted.bstrVal)
			{
				value = converted.bstrVal;
			}
		}
		~DefaultString() { VariantClear(&converted); }
		DefaultString(const DefaultString&) = delete;
		DefaultString& operator=(const DefaultString&) = delete;

		LPCWSTR value = L"";

	private:
		VARIANT converted;
	};

	int DefaultInt(const VARIANT& v)
	{
		if (v.vt == VT_I4) return v.lVal;
		if (v.vt == VT_I2) return v.iVal;
		if (IsMissing(v)) return 0;

		VARIANT converted;
		VariantInit(&converted);
		const int value = SUCCEEDED(VariantChangeType(&converted, const_cast<VARIANT*>(&v), 0, VT_I4)) ? converted.lVal : 0;
		VariantClear(&converted);
		return value;
	}

	double DefaultDouble(const VARIANT& v)
	{
		if (v.vt == VT_R8) return v.dblVal;
		if (v.vt == VT_R4) return v.fltVal;
		if (v.vt == VT_I4) return static_cast<double>(v.lVal);
		if (IsMissing(v)) return 0.0;

		VARIANT converted;
		VariantInit(&converted);
		const double value = SUCCEEDED(VariantChangeType(&converted, const_cast<VARIANT*>(&v), 0, VT_R8)) ? converted.dblVal : 0.0;
		VariantClear(&converted);
		return value;
	}
}

HostObjectRmAPI::HostObjectRmAPI(Measure* m)
	: measure(m), rm(m->rm), skin(m->skin)
{
}

// Resolves the cached ITypeInfo on first use (not in the constructor), and says why when it can't.
HRESULT HostObjectRmAPI::EnsureTypeInfo()
{
	if (typeInfo) return S_OK;

	if (!typeLib) typeLib = g_typeLib;

	HRESULT hr = typeLib ? typeLib->GetTypeInfoOfGuid(__uuidof(IHostObjectRmAPI), &typeInfo) : TYPE_E_ELEMENTNOTFOUND;
	if (FAILED(hr))
	{
		typeInfo.reset();
		if (!typeInfoErrorLogged && rm)
		{
			typeInfoErrorLogged = true;
			RmLogF(rm, LOG_ERROR, L"WebView2: RainmeterAPI type information is unavailable (HRESULT: 0x%08X, type library %s).",
				static_cast<unsigned>(hr), typeLib ? L"loaded" : L"NOT loaded");
		}
	}
	return hr;
}

STDMETHODIMP HostObjectRmAPI::ReadString(BSTR option, VARIANT defaultValue, BSTR* result)
{
	if (!option || !result || !rm) return E_INVALIDARG;

	const DefaultString def(defaultValue);
	return ReturnString(RmReadString(rm, option, def.value, TRUE), result);
}

STDMETHODIMP HostObjectRmAPI::ReadInt(BSTR option, VARIANT defaultValue, int* result)
{
	if (!option || !result || !rm) return E_INVALIDARG;

	*result = static_cast<int>(RmReadFormula(rm, option, DefaultInt(defaultValue)));
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::ReadDouble(BSTR option, VARIANT defaultValue, double* result)
{
	if (!option || !result || !rm) return E_INVALIDARG;

	*result = RmReadFormula(rm, option, DefaultDouble(defaultValue));
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::ReadFormula(BSTR option, VARIANT defaultValue, double* result)
{
	return ReadDouble(option, defaultValue, result);
}

STDMETHODIMP HostObjectRmAPI::ReadPath(BSTR option, VARIANT defaultValue, BSTR* result)
{
	if (!option || !result || !rm) return E_INVALIDARG;

	const DefaultString def(defaultValue);
	LPCWSTR value = RmReadString(rm, option, def.value, TRUE);
	LPCWSTR absolutePath = value ? RmPathToAbsolute(rm, value) : nullptr;
	return ReturnString(absolutePath ? absolutePath : value, result);
}

STDMETHODIMP HostObjectRmAPI::ReadStringFromSection(BSTR section, BSTR option, VARIANT defaultValue, BSTR* result)
{
	if (!section || !option || !result || !rm) return E_INVALIDARG;

	const DefaultString def(defaultValue);
	return ReturnString(RmReadStringFromSection(rm, section, option, def.value, TRUE), result);
}

STDMETHODIMP HostObjectRmAPI::ReadIntFromSection(BSTR section, BSTR option, VARIANT defaultValue, int* result)
{
	if (!section || !option || !result || !rm) return E_INVALIDARG;

	*result = static_cast<int>(RmReadFormulaFromSection(rm, section, option, DefaultInt(defaultValue)));
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::ReadDoubleFromSection(BSTR section, BSTR option, VARIANT defaultValue, double* result)
{
	if (!section || !option || !result || !rm) return E_INVALIDARG;

	*result = RmReadFormulaFromSection(rm, section, option, DefaultDouble(defaultValue));
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::ReadFormulaFromSection(BSTR section, BSTR option, VARIANT defaultValue, double* result)
{
	return ReadDoubleFromSection(section, option, defaultValue, result);
}

STDMETHODIMP HostObjectRmAPI::Initialize()
{
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::Update(double* result)
{
	if (!result || !measure) return E_INVALIDARG;

	*result = measure->initialized ? 1.0 : 0.0;
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::ReplaceVariables(BSTR text, BSTR* result)
{
	if (!text || !result || !rm) return E_INVALIDARG;

	return ReturnString(RmReplaceVariables(rm, text), result);
}

STDMETHODIMP HostObjectRmAPI::GetVariable(BSTR variableName, BSTR* result)
{
	if (!variableName || !result || !rm) return E_INVALIDARG;

	const std::wstring wrappedVar = L"#" + std::wstring(variableName) + L"#";
	return ReturnString(RmReplaceVariables(rm, wrappedVar.c_str()), result);
}

STDMETHODIMP HostObjectRmAPI::PathToAbsolute(BSTR path, BSTR* result)
{
	if (!path || !result || !rm) return E_INVALIDARG;

	return ReturnString(RmPathToAbsolute(rm, path), result);
}

STDMETHODIMP HostObjectRmAPI::Bang(BSTR command)
{
	if (!command || !skin) return E_INVALIDARG;

	RmExecute(skin, command);
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::Log(BSTR message, BSTR level)
{
	if (!message || !rm) return E_INVALIDARG;

	int logLevel = LOG_NOTICE;
	if (level)
	{
		// Case-insensitive: 'Error', 'ERROR' and 'error' are the same level.
		if (_wcsicmp(level, L"Error") == 0) logLevel = LOG_ERROR;
		else if (_wcsicmp(level, L"Warning") == 0 || _wcsicmp(level, L"Warn") == 0) logLevel = LOG_WARNING;
		else if (_wcsicmp(level, L"Debug") == 0) logLevel = LOG_DEBUG;
		// "Notice" and anything unrecognized -> LOG_NOTICE
	}

	RmLog(rm, logLevel, message);
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::GetCursorPos(BSTR* result)
{
	if (!result) return E_INVALIDARG;

	POINT point;
	if (!::GetCursorPos(&point)) return HRESULT_FROM_WIN32(GetLastError());

	const std::wstring json = L"{\"x\":" + std::to_wstring(point.x) + L",\"y\":" + std::to_wstring(point.y) + L"}";
	return ReturnString(json.c_str(), result);
}

STDMETHODIMP HostObjectRmAPI::GetMonitorFromPoint(INT x, INT y, VARIANT defaultValue, BSTR* result)
{
	if (!result) return E_INVALIDARG;

	DWORD flags = MONITOR_DEFAULTTONULL;
	if (defaultValue.vt == VT_BSTR && defaultValue.bstrVal && *defaultValue.bstrVal)
	{
		if (_wcsicmp(defaultValue.bstrVal, L"nearest") == 0) flags = MONITOR_DEFAULTTONEAREST;
		else if (_wcsicmp(defaultValue.bstrVal, L"primary") == 0) flags = MONITOR_DEFAULTTOPRIMARY;
		else if (_wcsicmp(defaultValue.bstrVal, L"null") != 0)
		{
			if (rm) RmLogF(rm, LOG_WARNING, L"WebView2: GetMonitorFromPoint: unknown default \"%s\" (use null, nearest or primary).", defaultValue.bstrVal);
			return E_INVALIDARG;
		}
	}

	DisplayState state;
	const std::wstring json = QueryDisplayState(::MonitorFromPoint(POINT{ x, y }, flags), state) ? DisplayStateJson(state) : L"null";
	return ReturnString(json.c_str(), result);
}

STDMETHODIMP HostObjectRmAPI::get_MeasureName(BSTR* result)
{
	if (!result || !measure) return E_INVALIDARG;

	return ReturnString(measure->measureName, result);
}

STDMETHODIMP HostObjectRmAPI::get_SkinName(BSTR* result)
{
	if (!result || !rm) return E_INVALIDARG;

	return ReturnString(RmGetSkinName(rm), result);
}

STDMETHODIMP HostObjectRmAPI::get_SkinWindowHandle(BSTR* result)
{
	if (!result || !measure) return E_INVALIDARG;

	return ReturnString(std::to_wstring(reinterpret_cast<UINT_PTR>(measure->skinWindow)).c_str(), result);
}

STDMETHODIMP HostObjectRmAPI::get_SettingsFile(BSTR* result)
{
	if (!result) return E_INVALIDARG;

	return ReturnString(RmGetSettingsFile(), result);
}

STDMETHODIMP HostObjectRmAPI::get_PluginVersion(BSTR* result)
{
	if (!result) return E_INVALIDARG;

	return ReturnString(GetPluginVersion().c_str(), result);
}

STDMETHODIMP HostObjectRmAPI::get_SkinScale(DOUBLE* result)
{
	if (!result || !rm) return E_INVALIDARG;

	*result = static_cast<DOUBLE>(RmGetSkinScale(rm));
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::get_SkinDpiFactor(DOUBLE* result)
{
	if (!result || !rm) return E_INVALIDARG;

	*result = static_cast<DOUBLE>(RmGetSkinDpiScale(rm));
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::get_SkinZoomFactor(DOUBLE* result)
{
	if (!result || !rm) return E_INVALIDARG;

	*result = static_cast<DOUBLE>(RmGetSkinZoomScale(rm));
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::Move(INT x, INT y)
{
	if (!measure) return E_INVALIDARG;

	::Move(measure, x, y);
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::Drag(INT threshold, VARIANT_BOOL* started)
{
	if (!started || !measure) return E_INVALIDARG;

	// true = armed (or started, for threshold 0), not "drag already moving"
	*started = StartSkinDrag(measure, threshold) ? VARIANT_TRUE : VARIANT_FALSE;
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::UpdateWebViewArea(INT x, INT y, INT w, INT h, INT margin)
{
	if (!measure) return E_INVALIDARG;

	SetWebViewArea(measure, x, y, w, h, margin);
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::SetWindowRect(INT x, INT y, INT w, INT h)
{
	if (!measure || !measure->skinWindow) return E_INVALIDARG;

	SetWebViewArea(measure, measure->x, measure->y, w, h, measure->margin);

	// Rainmeter moves a resized skin back to its stored position: store the new one.
	if (::Move(measure, x, y)) RmExecute(skin, L"[!Move [#CurrentConfigX] [#CurrentConfigY]]");

	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::GetWindowRect(BSTR* result)
{
	if (!result || !measure || !measure->skinWindow) return E_INVALIDARG;

	RECT rect{};
	if (!::GetWindowRect(measure->skinWindow, &rect)) return HRESULT_FROM_WIN32(GetLastError());

	// Same units SetWindowRect takes: screen pixels for x/y, skin units for width/height.
	const std::wstring json =
		L"{\"x\":" + std::to_wstring(rect.left) +
		L",\"y\":" + std::to_wstring(rect.top) +
		L",\"width\":" + std::to_wstring(measure->width) +
		L",\"height\":" + std::to_wstring(measure->height) + L"}";
	return ReturnString(json.c_str(), result);
}

STDMETHODIMP HostObjectRmAPI::Focus(VARIANT_BOOL* result)
{
	if (!result || !measure) return E_INVALIDARG;

	*result = VARIANT_FALSE;

	if (!measure->initialized || measure->isStopping || !measure->webViewController || !measure->visible)
		return S_OK;

	if (SUCCEEDED(measure->webViewController->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC))) *result = VARIANT_TRUE;

	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::GetTypeInfoCount(UINT* pctinfo)
{
	if (!pctinfo) return E_INVALIDARG;

	*pctinfo = SUCCEEDED(EnsureTypeInfo()) ? 1 : 0;
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::GetTypeInfo(UINT iTInfo, LCID lcid, ITypeInfo** ppTInfo)
{
	if (!ppTInfo) return E_INVALIDARG;

	*ppTInfo = nullptr;

	if (iTInfo != 0) return DISP_E_BADINDEX;

	if (HRESULT hr = EnsureTypeInfo(); FAILED(hr)) return hr;

	*ppTInfo = typeInfo.get();
	(*ppTInfo)->AddRef();
	return S_OK;
}

STDMETHODIMP HostObjectRmAPI::GetIDsOfNames(REFIID riid, LPOLESTR* rgszNames, UINT cNames, LCID lcid, DISPID* rgDispId)
{
	if (HRESULT hr = EnsureTypeInfo(); FAILED(hr)) return hr;

	return typeInfo->GetIDsOfNames(rgszNames, cNames, rgDispId);
}

STDMETHODIMP HostObjectRmAPI::Invoke(DISPID dispIdMember, REFIID riid, LCID lcid, WORD wFlags, DISPPARAMS* pDispParams,
	VARIANT* pVarResult, EXCEPINFO* pExcepInfo, UINT* puArgErr)
{
	if (HRESULT hr = EnsureTypeInfo(); FAILED(hr)) return hr;

	return typeInfo->Invoke(this, dispIdMember, wFlags, pDispParams, pVarResult, pExcepInfo, puArgErr);
}
