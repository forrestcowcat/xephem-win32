/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_win32/xpthunk: the Win32 functions Windows XP does not have, for programs built with
 * MinGW-w64 against newer Windows headers (first for Forrest Cowcat's Qt port of Consed, where it
 * was the port's own code; written from scratch, no Consed, Windows SDK or YY-Thunks code is used).
 * MinGW-w64 / GNU ld only; no Qt.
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
// xpthunk_msvcrt.cpp -- msvcrt.dll's "secure" (_s) functions.  MinGW-w64
// builds with MINGW_HAS_SECURE_API (Qt does) import them from msvcrt.dll;
// Vista's msvcrt.dll has them, XP's does not.  These are cowkit's own,
// always used (no resolver): the same results for valid arguments, and
// for invalid ones the documented error return (EINVAL / ERANGE / -1)
// instead of the invalid-parameter handler.

#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "xpthunk.h"

// MinGW only: MSVC programs bring their own C runtime, which has these
#if !XPTHUNK_MSVC



// errno_t _wgetenv_s( size_t* pReturnValue, wchar_t* buffer,
//                     size_t numberOfElements, const wchar_t* varname )
extern "C" int __cdecl xpthunkCrt_wgetenv_s( size_t* pReturnValue, wchar_t* buffer,
                                             size_t numberOfElements, const wchar_t* varname )
   __asm__( XPTHUNK_CRT_PLAIN_SYMBOL( _wgetenv_s ) );

extern "C" int __cdecl xpthunkCrt_wgetenv_s( size_t* pReturnValue, wchar_t* buffer,
                                             size_t numberOfElements, const wchar_t* varname ) {
   if ( !pReturnValue || !varname || ( !buffer && numberOfElements ) )
      return EINVAL;
   const wchar_t* szValue = _wgetenv( varname );
   if ( !szValue ) {
      *pReturnValue = 0;
      if ( buffer && numberOfElements ) buffer[0] = 0;
      return 0;
   }
   const size_t nNeeded = wcslen( szValue ) + 1;
   *pReturnValue = nNeeded;
   if ( !buffer )   // asking for the size
      return 0;
   if ( numberOfElements < nNeeded ) {
      buffer[0] = 0;
      return ERANGE;
   }
   memcpy( buffer, szValue, nNeeded * sizeof( wchar_t ) );
   return 0;
}

extern "C" {
void* xpthunkCrtSlot_wgetenv_s __asm__( XPTHUNK_CRT_IMP_SYMBOL( _wgetenv_s ) ) =
   (void*) xpthunkCrt_wgetenv_s;
}


// int swprintf_s( wchar_t* buffer, size_t sizeOfBuffer, const wchar_t* format, ... )
extern "C" int __cdecl xpthunkCrt_swprintf_s( wchar_t* buffer, size_t sizeOfBuffer,
                                              const wchar_t* format, ... )
   __asm__( XPTHUNK_CRT_PLAIN_SYMBOL( swprintf_s ) );

extern "C" int __cdecl xpthunkCrt_swprintf_s( wchar_t* buffer, size_t sizeOfBuffer,
                                              const wchar_t* format, ... ) {
   if ( !buffer || !sizeOfBuffer || !format ) {
      errno = EINVAL;
      return -1;
   }
   va_list args;
   va_start( args, format );
   // _vsnwprintf: XP's msvcrt.dll has it; -1 (or exactly full) when it does
   // not fit, and then no terminating 0
   const int n = _vsnwprintf( buffer, sizeOfBuffer, format, args );
   va_end( args );
   if ( n < 0 || (size_t) n >= sizeOfBuffer ) {
      buffer[0] = 0;
      errno = ERANGE;
      return -1;
   }
   return n;
}

extern "C" {
void* xpthunkCrtSlot_swprintf_s __asm__( XPTHUNK_CRT_IMP_SYMBOL( swprintf_s ) ) =
   (void*) xpthunkCrt_swprintf_s;
}

#endif   // !XPTHUNK_MSVC
