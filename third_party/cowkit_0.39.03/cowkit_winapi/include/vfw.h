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
// Video for Windows: NOT PORTED YET (CowKit 0.38.09).  Its functions say so and fail.
#include "mmsystem.h"
#include "objbase.h"
#include "wingdi.h"
struct IAVIFile : IUnknown {};
struct IAVIStream : IUnknown {};
using PAVIFILE = IAVIFile *;
using PAVISTREAM = IAVIStream *;
struct AVISTREAMINFOW {
    DWORD fccType, fccHandler, dwFlags, dwCaps;
    WORD wPriority, wLanguage;
    DWORD dwScale, dwRate, dwStart, dwLength, dwInitialFrames, dwSuggestedBufferSize, dwQuality, dwSampleSize;
    RECT rcFrame;
    DWORD dwEditCount, dwFormatChangeCount;
    WCHAR szName[64];
};
struct AVICOMPRESSOPTIONS {
    DWORD fccType, fccHandler, dwKeyFrameEvery, dwQuality, dwBytesPerSecond, dwFlags;
    LPVOID lpFormat;
    DWORD cbFormat;
    LPVOID lpParms;
    DWORD cbParms, dwInterleaveEvery;
};
using HIC = struct HIC__ *;
struct COMPVARS {
    LONG cbSize;
    DWORD dwFlags;
    HIC hic;
    DWORD fccType, fccHandler;
    BITMAPINFO *lpbiIn, *lpbiOut;
    LPVOID lpBitsOut, lpBitsPrev;
    LONG lFrame, lKey, lDataRate, lQ, lKeyCount;
    LPVOID lpState;
    LONG cbState;
};
#define streamtypeVIDEO mmioFOURCC('v', 'i', 'd', 's')
#define streamtypeAUDIO mmioFOURCC('a', 'u', 'd', 's')
void AVIFileInit();
void AVIFileExit();
HRESULT AVIFileOpenW(PAVIFILE *, LPCWSTR, UINT, CLSID *);
ULONG AVIFileRelease(PAVIFILE);
HRESULT AVIFileCreateStreamW(PAVIFILE, PAVISTREAM *, AVISTREAMINFOW *);
ULONG AVIStreamRelease(PAVISTREAM);
HRESULT AVIStreamSetFormat(PAVISTREAM, LONG, LPVOID, LONG);
HRESULT AVIStreamWrite(PAVISTREAM, LONG, LONG, LPVOID, LONG, DWORD, LONG *, LONG *);
HRESULT AVIMakeCompressedStream(PAVISTREAM *, PAVISTREAM, AVICOMPRESSOPTIONS *, CLSID *);
BOOL ICCompressorChoose(HWND, UINT, LPVOID, LPVOID, COMPVARS *, LPSTR);
void ICCompressorFree(COMPVARS *);
#ifdef UNICODE
#define AVISTREAMINFO AVISTREAMINFOW
#define AVIFileOpen AVIFileOpenW
#define AVIFileCreateStream AVIFileCreateStreamW
#endif
