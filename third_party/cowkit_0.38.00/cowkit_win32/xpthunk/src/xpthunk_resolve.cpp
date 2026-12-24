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
// xpthunk_resolve.cpp -- the real function, if this Windows has it.  See
// xpthunk.h.

#include "xpthunk.h"

// COWKIT_XPTHUNK_FALLBACK=1 in the environment: never the real function,
// always the fallback -- to try out on Windows 7 / 10 (or Wine) what the
// program does on XP
static bool bForceFallback() {
   static volatile LONG nState = 0;   // 0 not read, 1 no, 2 yes
   if ( nState == 0 ) {
      wchar_t szValue[8];
      const DWORD dwLength =
         GetEnvironmentVariableW( L"COWKIT_XPTHUNK_FALLBACK", szValue, 8 );
      nState = ( dwLength > 0 && dwLength < 8 && szValue[0] == L'1' ) ? 2 : 1;
   }
   return nState == 2;
}

extern "C" FARPROC xpthunkResolve( const wchar_t* szDll, const char* szFunction ) {
   if ( bForceFallback() )
      return NULL;
   return xpthunkLookup( szDll, szFunction );
}

extern "C" FARPROC xpthunkLookup( const wchar_t* szDll, const char* szFunction ) {
   // already loaded (kernel32, user32, the DLLs the module imports anyway)
   // or loaded now; never freed: the slot keeps pointing into it
   HMODULE hDll = GetModuleHandleW( szDll );
   if ( !hDll )
      hDll = LoadLibraryW( szDll );
   if ( !hDll )
      return NULL;
   return GetProcAddress( hDll, szFunction );
}
