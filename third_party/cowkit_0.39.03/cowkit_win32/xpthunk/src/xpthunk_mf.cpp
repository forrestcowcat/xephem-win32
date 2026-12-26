/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_win32/xpthunk: the Win32 functions Windows XP does not have, for programs built with
 * MinGW-w64 against newer Windows headers (first for Forrest Cowcat's Qt port of Consed, where it
 * was the port's own code; written from scratch, no Consed, Windows SDK or YY-Thunks code is used).
 * MinGW-w64 / GNU ld, and MSVC (with the MASM slots in ../msvc/); no Qt.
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
// xpthunk_mf.cpp (CowKit 0.37.35.54, requested by Forrest Cowcat) -- Media Foundation (mf.dll,
// mfplat.dll, mfreadwrite.dll; Vista / Windows 7).  XP has none of the three DLLs.  Qt Multimedia
// 6.12's FFmpeg plugin imports four of their functions, all for its camera (qwindowscamera.cpp),
// so a static Qt program with that plugin would not load on XP: found by reading the plugin's
// source for Qt Multimedia on XP, milestone M4 (2026-12-22).  On XP each says E_NOTIMPL with the
// out pointer cleared; Qt's camera then reports that it could not be opened (there is no Media
// Foundation camera on XP), and everything else -- the FFmpeg player -- is untouched.  On
// Vista and later Windows' own functions are used where they exist, as always.
// (The rest of Media Foundation Qt reaches through its own run-time lookups, which already cope
// with the DLLs missing; the native Windows media plugin, which imports 30 more of these
// functions, is left out of XP builds.)
// Plain types (void*, DWORD, LONG): the Media Foundation headers are not needed.

#include "xpthunk.h"

static const wchar_t szMf[] = L"mf.dll";
static const wchar_t szMfplat[] = L"mfplat.dll";
static const wchar_t szMfreadwrite[] = L"mfreadwrite.dll";

// HRESULT MFCreateAttributes( IMFAttributes** ppMFAttributes, UINT32 cInitialSize )
XPTHUNK( szMfplat, HRESULT, MFCreateAttributes, 8,
         ( void** ppMFAttributes, UINT32 cInitialSize ), ( ppMFAttributes, cInitialSize ) ) {
   (void) cInitialSize;
   if ( ppMFAttributes )
      *ppMFAttributes = NULL;
   return E_NOTIMPL;
}

// HRESULT MFGetStrideForBitmapInfoHeader( DWORD format, DWORD dwWidth, LONG* pStride )
XPTHUNK( szMfplat, HRESULT, MFGetStrideForBitmapInfoHeader, 12,
         ( DWORD format, DWORD dwWidth, LONG* pStride ), ( format, dwWidth, pStride ) ) {
   (void) format;
   (void) dwWidth;
   if ( pStride )
      *pStride = 0;
   return E_NOTIMPL;
}

// HRESULT MFCreateDeviceSource( IMFAttributes* pAttributes, IMFMediaSource** ppSource )
XPTHUNK( szMf, HRESULT, MFCreateDeviceSource, 8,
         ( void* pAttributes, void** ppSource ), ( pAttributes, ppSource ) ) {
   (void) pAttributes;
   if ( ppSource )
      *ppSource = NULL;
   return E_NOTIMPL;
}

// HRESULT MFCreateSourceReaderFromMediaSource( IMFMediaSource* pMediaSource,
//                                              IMFAttributes* pAttributes,
//                                              IMFSourceReader** ppSourceReader )
XPTHUNK( szMfreadwrite, HRESULT, MFCreateSourceReaderFromMediaSource, 12,
         ( void* pMediaSource, void* pAttributes, void** ppSourceReader ),
         ( pMediaSource, pAttributes, ppSourceReader ) ) {
   (void) pMediaSource;
   (void) pAttributes;
   if ( ppSourceReader )
      *ppSourceReader = NULL;
   return E_NOTIMPL;
}
