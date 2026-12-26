/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * YOURS (cowkit_winapi), requested by Forrest Cowcat. Source-level Win32 subset.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
// COM and VARIANT, the little there is of them (CowKit 0.38.09)
#include "../core/state.h"
#include <cstdlib>
#include <cstring>
#include <oleauto.h>
#include <wincodec.h>
using namespace yours;
namespace yours {
void *imagingFactory(); // windowscodecs/wic.cpp
}
static thread_local int rooms = 0;
HRESULT CoInitializeEx(LPVOID, DWORD) { return rooms++ ? HRESULT(1) : S_OK; }
HRESULT CoInitialize(LPVOID p) { return CoInitializeEx(p, COINIT_APARTMENTTHREADED); }
void CoUninitialize() { rooms -= rooms > 0; }
HRESULT CoCreateInstance(REFCLSID g, IUnknown *, DWORD, REFIID i, LPVOID *out) {
    if (!out)
        return E_POINTER;
    *out = nullptr;
    if (g == CLSID_WICImagingFactory && i == IID_IWICImagingFactory) {
        *out = imagingFactory();
        return S_OK;
    }
    missing("CoCreateInstance: a COM class that is not YOURS' own");
    return REGDB_E_CLASSNOTREG;
}
int StringFromGUID2(REFGUID g, LPOLESTR to, int room) {
    char t[40];
    std::snprintf(t, sizeof t, "{%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}", g.Data1, g.Data2, g.Data3, g.Data4[0], g.Data4[1], g.Data4[2],
                  g.Data4[3], g.Data4[4], g.Data4[5], g.Data4[6], g.Data4[7]);
    if (!to || room < 39)
        return 0;
    std::copy_n(t, 39, to);
    return 39;
}
HRESULT CLSIDFromString(LPCOLESTR s, CLSID *g) {
    if (!g)
        return E_INVALIDARG;
    *g = {};
    if (!s || std::wcslen(s) != 38)
        return HRESULT(0x800401f3u); // CO_E_CLASSSTRING
    char t[40]{};
    for (int i = 0; i < 38; ++i)
        t[i] = s[i] < 128 ? char(s[i]) : '?';
    unsigned v[11];
    int end = 0;
    if (std::sscanf(t, "{%8x-%4x-%4x-%2x%2x-%2x%2x%2x%2x%2x%2x}%n", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7, v + 8, v + 9, v + 10, &end) != 11 || end != 38)
        return HRESULT(0x800401f3u);
    g->Data1 = v[0];
    g->Data2 = WORD(v[1]);
    g->Data3 = WORD(v[2]);
    for (int i = 0; i < 8; ++i)
        g->Data4[i] = BYTE(v[3 + i]);
    return S_OK;
}
LPVOID CoTaskMemAlloc(SIZE_T n) { return std::malloc(n); }
void CoTaskMemFree(LPVOID p) { std::free(p); }
BSTR SysAllocString(const OLECHAR *s) {
    if (!s)
        return nullptr;
    const auto n = std::wcslen(s) + 1;
    auto p = static_cast<BSTR>(std::malloc(n * sizeof *s));
    return p ? static_cast<BSTR>(std::memcpy(p, s, n * sizeof *s)) : nullptr;
}
void SysFreeString(BSTR s) { std::free(s); }
HRESULT VariantClear(VARIANTARG *v) {
    if (!v)
        return E_INVALIDARG;
    if (v->vt == VT_BSTR)
        SysFreeString(v->bstrVal);
    v->vt = VT_EMPTY;
    return S_OK;
}
