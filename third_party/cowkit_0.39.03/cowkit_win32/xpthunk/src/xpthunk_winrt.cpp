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
// xpthunk_winrt.cpp -- the Windows Runtime functions Qt 6 imports (Windows
// 8): activation factories, string references, language exceptions.  XP,
// Vista and 7 have no Windows Runtime; each function says "not available",
// and Qt then uses its older paths (dark-mode / UISettings checks off).
// (cowkit 0.16.16, requested by Forrest Cowcat, for the Qt 6 XP / Vista
// builds with MSVC)

#include "xpthunk.h"

XPTHUNK( L"api-ms-win-core-winrt-l1-1-0.dll", HRESULT, RoGetActivationFactory, 12,
         ( void* activatableClassId, REFIID iid, void** factory ),
         ( activatableClassId, iid, factory ) ) {
   (void) activatableClassId; (void) iid;
   if ( factory )
      *factory = NULL;
   return E_NOTIMPL;
}

XPTHUNK( L"api-ms-win-core-winrt-string-l1-1-0.dll", HRESULT, WindowsCreateStringReference, 16,
         ( PCWSTR sourceString, UINT32 length, void* hstringHeader, void** string ),
         ( sourceString, length, hstringHeader, string ) ) {
   (void) sourceString; (void) length; (void) hstringHeader;
   if ( string )
      *string = NULL;
   return E_NOTIMPL;
}

XPTHUNK( L"api-ms-win-core-winrt-error-l1-1-1.dll", BOOL, RoOriginateLanguageException, 12,
         ( HRESULT error, void* message, IUnknown* languageException ),
         ( error, message, languageException ) ) {
   (void) error; (void) message; (void) languageException;
   return FALSE;
}
