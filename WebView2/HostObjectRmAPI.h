/*
** Copyright (C) 2025 nstechbytes. All rights reserved.
*/

#pragma once
#include "HostObject_h.h"
#include "../API/RainmeterAPI.h"
#include <wrl.h>
#include <wil/com.h>

struct Measure;

class HostObjectRmAPI : public Microsoft::WRL::RuntimeClass<
    Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
    IHostObjectRmAPI, IDispatch>
{
public:
    explicit HostObjectRmAPI(Measure* measure);

    // IHostObjectRmAPI methods - Basic option reading
    STDMETHODIMP ReadString(BSTR option, VARIANT defaultValue, BSTR* result) override;
    STDMETHODIMP ReadInt(BSTR option, VARIANT defaultValue, int* result) override;
    STDMETHODIMP ReadDouble(BSTR option, VARIANT defaultValue, double* result) override;
    STDMETHODIMP ReadFormula(BSTR option, VARIANT defaultValue, double* result) override;
    STDMETHODIMP ReadPath(BSTR option, VARIANT defaultValue, BSTR* result) override;

    // Section reading
    STDMETHODIMP ReadStringFromSection(BSTR section, BSTR option, VARIANT defaultValue, BSTR* result) override;
    STDMETHODIMP ReadIntFromSection(BSTR section, BSTR option, VARIANT defaultValue, int* result) override;
    STDMETHODIMP ReadDoubleFromSection(BSTR section, BSTR option, VARIANT defaultValue, double* result) override;
    STDMETHODIMP ReadFormulaFromSection(BSTR section, BSTR option, VARIANT defaultValue, double* result) override;

    // Lifecycle methods
    STDMETHODIMP Initialize() override;
    STDMETHODIMP Update(double* result) override;

    // Utility functions
    STDMETHODIMP ReplaceVariables(BSTR text, BSTR* result) override;
    STDMETHODIMP GetVariable(BSTR variableName, BSTR* result) override;
    STDMETHODIMP PathToAbsolute(BSTR path, BSTR* result) override;
    STDMETHODIMP Bang(BSTR command) override;
    STDMETHODIMP Log(BSTR message, BSTR level) override;
    STDMETHODIMP GetCursorPos(BSTR* result) override;
    STDMETHODIMP GetMonitorFromPoint(INT x, INT y, VARIANT defaultValue, BSTR* result) override;

    // Properties
    STDMETHODIMP get_MeasureName(BSTR* result) override;
    STDMETHODIMP get_SkinName(BSTR* result) override;
    STDMETHODIMP get_SkinWindowHandle(BSTR* result) override;
    STDMETHODIMP get_SettingsFile(BSTR* result) override;
    STDMETHODIMP get_PluginVersion(BSTR* result) override;

    // Size & Position
    STDMETHODIMP Move(INT x, INT y) override;
    STDMETHODIMP UpdateWebViewArea(INT x, INT y, INT w, INT h, INT margin) override;
    STDMETHODIMP SetWindowRect(INT x, INT y, INT w, INT h) override;
    STDMETHODIMP GetWindowRect(BSTR* result) override;
    STDMETHODIMP Focus(VARIANT_BOOL* result) override;

    // Skin scale (DPI and zoom)
    STDMETHODIMP get_SkinScale(DOUBLE* result) override;
    STDMETHODIMP get_SkinDpiFactor(DOUBLE* result) override;
    STDMETHODIMP get_SkinZoomFactor(DOUBLE* result) override;

    // Dragging
    STDMETHODIMP Drag(INT threshold, VARIANT_BOOL* started) override;

    // IDispatch methods
    STDMETHODIMP GetTypeInfoCount(UINT* pctinfo) override;
    STDMETHODIMP GetTypeInfo(UINT iTInfo, LCID lcid, ITypeInfo** ppTInfo) override;
    STDMETHODIMP GetIDsOfNames(REFIID riid, LPOLESTR* rgszNames, UINT cNames,
        LCID lcid, DISPID* rgDispId) override;
    STDMETHODIMP Invoke(DISPID dispIdMember, REFIID riid, LCID lcid, WORD wFlags,
        DISPPARAMS* pDispParams, VARIANT* pVarResult,
        EXCEPINFO* pExcepInfo, UINT* puArgErr) override;


private:
    Measure* measure;
    void* rm;
    void* skin;
    wil::com_ptr_nothrow<ITypeLib> typeLib;   // taken from g_typeLib on first use (see EnsureTypeInfo)
    wil::com_ptr_nothrow<ITypeInfo> typeInfo; // resolved lazily once; used by every IDispatch call
    bool typeInfoErrorLogged = false;
    HRESULT EnsureTypeInfo();
};
