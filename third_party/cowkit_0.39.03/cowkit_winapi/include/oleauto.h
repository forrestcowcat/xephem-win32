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
// VARIANT, as far as 7-Zip's interfaces use it (CowKit 0.38.09)
#include "objbase.h"
using VARTYPE = unsigned short;
enum { VT_EMPTY = 0, VT_NULL = 1, VT_I2 = 2, VT_I4 = 3, VT_BSTR = 8, VT_BOOL = 11, VT_UI1 = 17, VT_UI2 = 18, VT_UI4 = 19, VT_I8 = 20, VT_UI8 = 21, VT_FILETIME = 64 };
struct tagVARIANT {
    VARTYPE vt;
    WORD wReserved1, wReserved2, wReserved3;
    union {
        LONG lVal;
        ULONG ulVal;
        BSTR bstrVal;
        LARGE_INTEGER hVal;
        LARGE_INTEGER uhVal;
        FILETIME filetime;
        short boolVal;
    };
};
using VARIANT = tagVARIANT;
using VARIANTARG = tagVARIANT;
using PROPVARIANT = tagVARIANT;
using PROPID = ULONG;
HRESULT VariantClear(VARIANTARG *);
BSTR SysAllocString(const OLECHAR *);
void SysFreeString(BSTR);
