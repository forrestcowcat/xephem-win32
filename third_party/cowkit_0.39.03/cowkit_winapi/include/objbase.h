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
#pragma once
// COM as far as it is the language's own (CowKit 0.38.09): the interfaces of YOURS' own objects.  There is no registry of
// classes: CoCreateInstance says REGDB_E_CLASSNOTREG.
#include "windows.h"
#define interface struct
#define STDMETHOD(m) virtual HRESULT m
#define STDMETHOD_(t, m) virtual t m
#define STDMETHODIMP HRESULT
#define STDMETHODIMP_(t) t
#define PURE = 0
#define MIDL_INTERFACE(id) struct
#define THIS_
#define THIS void
using OLECHAR = WCHAR;
using LPOLESTR = OLECHAR *;
using LPCOLESTR = const OLECHAR *;
using BSTR = OLECHAR *;
DEFINE_GUID(IID_IUnknown, 0, 0, 0, 0xc0, 0, 0, 0, 0, 0, 0, 0x46);
struct IUnknown {
    virtual HRESULT QueryInterface(REFIID, void **) = 0;
    virtual ULONG AddRef() = 0;
    virtual ULONG Release() = 0;

  protected:
    ~IUnknown() = default;
};
using LPUNKNOWN = IUnknown *;
struct IMalloc : IUnknown {
    virtual void *Alloc(SIZE_T) = 0;
    virtual void *Realloc(void *, SIZE_T) = 0;
    virtual void Free(void *) = 0;
};
#define CLSCTX_INPROC_SERVER 1
#define CLSCTX_ALL 23
enum { COINIT_MULTITHREADED = 0, COINIT_APARTMENTTHREADED = 2 };
HRESULT CoInitialize(LPVOID);
HRESULT CoInitializeEx(LPVOID, DWORD);
void CoUninitialize();
HRESULT CoCreateInstance(REFCLSID, IUnknown *, DWORD, REFIID, LPVOID *);
HRESULT CLSIDFromString(LPCOLESTR, CLSID *);
int StringFromGUID2(REFGUID, LPOLESTR, int);
LPVOID CoTaskMemAlloc(SIZE_T);
void CoTaskMemFree(LPVOID);
