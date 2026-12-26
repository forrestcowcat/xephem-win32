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
// shlwapi (CowKit 0.38.09)
#include "windows.h"
BOOL PathCompactPathExW(LPWSTR, LPCWSTR, UINT, DWORD);
BOOL PathCompactPathExA(LPSTR, LPCSTR, UINT, DWORD);
BOOL StrTrimW(LPWSTR, LPCWSTR);
BOOL StrTrimA(LPSTR, LPCSTR);
int StrCmpW(LPCWSTR, LPCWSTR);
int StrCmpIW(LPCWSTR, LPCWSTR);
LPWSTR StrStrW(LPCWSTR, LPCWSTR);
LPWSTR StrStrIW(LPCWSTR, LPCWSTR);
BOOL StrIsIntlEqualW(BOOL, LPCWSTR, LPCWSTR, int);
#define StrIntlEqNIW(a, b, n) StrIsIntlEqualW(FALSE, a, b, n)
DWORD SHDeleteKeyW(HKEY, LPCWSTR);
struct DLLVERSIONINFO {
    DWORD cbSize, dwMajorVersion, dwMinorVersion, dwBuildNumber, dwPlatformID;
};
using DLLGETVERSIONPROC = HRESULT(CALLBACK *)(DLLVERSIONINFO *);
#ifdef UNICODE
#define PathCompactPathEx PathCompactPathExW
#define StrTrim StrTrimW
#define StrCmp StrCmpW
#define StrCmpI StrCmpIW
#define StrStr StrStrW
#define StrStrI StrStrIW
#define StrIsIntlEqual StrIsIntlEqualW
#define StrIntlEqNI StrIntlEqNIW
#define SHDeleteKey SHDeleteKeyW
#endif
LPWSTR PathFindFileNameW(LPCWSTR);
LPWSTR PathFindExtensionW(LPCWSTR);
#ifdef UNICODE
#define PathFindFileName PathFindFileNameW
#define PathFindExtension PathFindExtensionW
#endif
