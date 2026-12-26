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
// Windows Imaging Component, the part that writes pictures (CowKit 0.38.09): PNG and JPEG, one 24-bit frame.  Reading and
// the other formats: NOT PORTED YET.
#include "objbase.h"
DEFINE_GUID(CLSID_WICImagingFactory, 0xcacaf262, 0x9370, 0x4615, 0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a);
DEFINE_GUID(IID_IWICImagingFactory, 0xec5ec8a9, 0xc395, 0x4314, 0x9c, 0x77, 0x54, 0xd7, 0xa9, 0x35, 0xff, 0x70);
DEFINE_GUID(GUID_ContainerFormatPng, 0x1b7cfaf4, 0x713f, 0x473c, 0xbb, 0xcd, 0x61, 0x37, 0x42, 0x5f, 0xae, 0xaf);
DEFINE_GUID(GUID_ContainerFormatJpeg, 0x19e4a5aa, 0x5662, 0x4fc5, 0xa0, 0xc0, 0x17, 0x58, 0x02, 0x8e, 0x10, 0x57);
DEFINE_GUID(GUID_WICPixelFormat24bppBGR, 0x6fddc324, 0x4e03, 0x4bfe, 0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x0c);
using WICPixelFormatGUID = GUID;
enum WICBitmapEncoderCacheOption { WICBitmapEncoderCacheInMemory, WICBitmapEncoderCacheTempFile, WICBitmapEncoderNoCache };
struct IPropertyBag2;
struct IWICStream : IUnknown {
    virtual HRESULT InitializeFromFilename(LPCWSTR, DWORD) = 0;
};
struct IWICBitmapFrameEncode : IUnknown {
    virtual HRESULT Initialize(IPropertyBag2 *) = 0;
    virtual HRESULT SetSize(UINT, UINT) = 0;
    virtual HRESULT SetPixelFormat(WICPixelFormatGUID *) = 0;
    virtual HRESULT WritePixels(UINT rows, UINT stride, UINT bytes, BYTE *) = 0;
    virtual HRESULT Commit() = 0;
};
struct IWICBitmapEncoder : IUnknown {
    virtual HRESULT Initialize(IWICStream *, WICBitmapEncoderCacheOption) = 0;
    virtual HRESULT CreateNewFrame(IWICBitmapFrameEncode **, IPropertyBag2 **) = 0;
    virtual HRESULT Commit() = 0;
};
struct IWICImagingFactory : IUnknown {
    virtual HRESULT CreateStream(IWICStream **) = 0;
    virtual HRESULT CreateEncoder(REFGUID, const GUID *, IWICBitmapEncoder **) = 0;
};
