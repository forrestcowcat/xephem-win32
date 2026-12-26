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
// What the C runtime of Microsoft's compilers has beyond the standard, for sources written with it (CowKit 0.38.09):
// give the compiler "-include msvcrt.h".  In printf's wide forms %s is a wide text there.
#pragma once
#ifdef __cplusplus
#include <cstdarg>
#include <cstdio>
#include <cwchar>
FILE *_wfopen(const wchar_t *file, const wchar_t *how);
int _wfopen_s(FILE **out, const wchar_t *file, const wchar_t *how);
wchar_t *_itow(int value, wchar_t *to, int base);
int _wtoi(const wchar_t *);
int swprintf(wchar_t *to, const wchar_t *form, ...);   // the one without the size
int _snwprintf(wchar_t *to, size_t n, const wchar_t *form, ...);
namespace std {
using ::swprintf;
}
#include <strings.h>
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#define _wcsicmp wcscasecmp
#define _wcsnicmp wcsncasecmp
#endif
