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
// winmm: the clock and RIFF files (winmm/, CowKit 0.38.09).  Sound: cowkit_originals/audio/SoundSink.h
#include "windows.h"
using MMRESULT = UINT;
using FOURCC = DWORD;
using HPSTR = char *;
using HMMIO = struct HMMIO__ *;
#define mmioFOURCC(a, b, c, d) ((DWORD)(BYTE)(a) | ((DWORD)(BYTE)(b) << 8) | ((DWORD)(BYTE)(c) << 16) | ((DWORD)(BYTE)(d) << 24))
#define MAKEFOURCC(a, b, c, d) mmioFOURCC(a, b, c, d)
struct TIMECAPS {
    UINT wPeriodMin, wPeriodMax;
};
DWORD timeGetTime();
MMRESULT timeBeginPeriod(UINT);
MMRESULT timeEndPeriod(UINT);
MMRESULT timeGetDevCaps(TIMECAPS *, UINT);
#pragma pack(push, 1)
struct WAVEFORMATEX {
    WORD wFormatTag, nChannels;
    DWORD nSamplesPerSec, nAvgBytesPerSec;
    WORD nBlockAlign, wBitsPerSample, cbSize;
};
struct WAVEFORMAT {
    WORD wFormatTag, nChannels;
    DWORD nSamplesPerSec, nAvgBytesPerSec;
    WORD nBlockAlign;
};
struct PCMWAVEFORMAT {
    WAVEFORMAT wf;
    WORD wBitsPerSample;
};
#pragma pack(pop)
struct MMIOINFO {
    DWORD dwFlags;
    FOURCC fccIOProc;
    void *pIOProc;
    UINT wErrorRet;
    HANDLE htask;
    LONG cchBuffer;
    HPSTR pchBuffer, pchNext, pchEndRead, pchEndWrite;
    LONG lBufOffset, lDiskOffset;
    DWORD adwInfo[3], dwReserved1, dwReserved2;
    HMMIO hmmio;
};
struct MMCKINFO {
    FOURCC ckid;
    DWORD cksize;
    FOURCC fccType;
    DWORD dwDataOffset, dwFlags;
};
HMMIO mmioOpenW(LPWSTR, MMIOINFO *, DWORD);
MMRESULT mmioClose(HMMIO, UINT);
LONG mmioRead(HMMIO, HPSTR, LONG);
LONG mmioWrite(HMMIO, const char *, LONG);
LONG mmioSeek(HMMIO, LONG, int);
MMRESULT mmioDescend(HMMIO, MMCKINFO *, const MMCKINFO *, UINT);
MMRESULT mmioAscend(HMMIO, MMCKINFO *, UINT);
MMRESULT mmioCreateChunk(HMMIO, MMCKINFO *, UINT);
MMRESULT mmioFlush(HMMIO, UINT);
MMRESULT mmioGetInfo(HMMIO, MMIOINFO *, UINT);
MMRESULT mmioSetInfo(HMMIO, const MMIOINFO *, UINT);
MMRESULT mmioAdvance(HMMIO, MMIOINFO *, UINT);
#ifdef UNICODE
#define mmioOpen mmioOpenW
#endif
#ifndef SEEK_SET // as Windows' own
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif
