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
// xpthunk_pdh.cpp (cowkit 0.23.10, requested by Forrest Cowcat) -- pdh.dll's
// PdhAddEnglishCounterW (Vista): a performance counter by its English path, whatever the
// language of Windows.  XP's pdh.dll has only PdhAddCounterW, which takes the path in the
// language of the installed Windows.  Consed 29.2.5.73's XP build with RHI imports it (the
// performance display's GPU load, rhiPerfOverlay_qt.cpp), so without this the exe would not
// load on XP.  On XP: PdhAddCounterW with the same path -- right on an English XP; on XP in
// another language the English names are not found and it fails as Windows would for an
// unknown counter (PDH_CSTATUS_NO_OBJECT / NO_COUNTER), with *phCounter cleared.  (Consed asks
// for the "GPU Engine" counters, which exist only from Windows 10 1709: on XP it gets "no such
// counter" either way and shows no GPU load.)  On Vista and later Windows' own function is
// used, as always.  Plain types (void*, LONG): pdh.h is not needed.

#include "xpthunk.h"

static const wchar_t szPdh[] = L"pdh.dll";

static const LONG pdhInvalidArgument = (LONG) 0xC0000BBDL;   // PDH_INVALID_ARGUMENT
static const LONG pdhCstatusNoObject = (LONG) 0xC0000BB8L;   // PDH_CSTATUS_NO_OBJECT

typedef LONG ( WINAPI* xpthunkPdhAddCounterW_t )( void* hQuery, LPCWSTR szFullCounterPath,
                                                   ULONG_PTR dwUserData, void** phCounter );

XPTHUNK( szPdh, LONG, PdhAddEnglishCounterW, 16,
         ( void* hQuery, LPCWSTR szFullCounterPath, ULONG_PTR dwUserData, void** phCounter ),
         ( hQuery, szFullCounterPath, dwUserData, phCounter ) ) {
   if ( !phCounter || !szFullCounterPath )
      return pdhInvalidArgument;
   *phCounter = NULL;
   const xpthunkPdhAddCounterW_t pAdd =
      (xpthunkPdhAddCounterW_t) (void*) xpthunkLookup( szPdh, "PdhAddCounterW" );
   if ( !pAdd )
      return pdhCstatusNoObject;
   return pAdd( hQuery, szFullCounterPath, dwUserData, phCounter );
}
