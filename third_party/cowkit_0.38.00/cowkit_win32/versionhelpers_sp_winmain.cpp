/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_win32: what a Windows program gets from the Win32 API and Qt does not give it, written
 * from scratch (first for Forrest Cowcat's Qt port of Consed, where it was the port's own code; no
 * Consed or Windows SDK code is used). Files are named after the Windows SDK header the API comes
 * from (shlobj.h -> shlobj_qt.h). Built on Windows only.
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
// versionhelpers_sp_winmain.cpp -- CowKit 0.23.6 (requested by Forrest Cowcat).  The entry point for a GUI program (WinMain; Qt's entry point library):
// checks the service pack (versionhelpers_sp.h), then starts the C runtime's own entry point, WinMainCRTStartup.
// In its own file so that a program pulls in only the C runtime start-up it uses.
#include "versionhelpers_sp.h"
#ifndef NOMINMAX   // (CowKit 0.37.0: windows.h's min / max macros kept out, as in the rest of CowKit)
#define NOMINMAX
#endif
#include <windows.h>

// the C runtime's entry point (MSVC's libcmt / msvcrt and MinGW-w64's crt2 both have it; it takes no
// argument it uses, and cdecl lets the caller clean up whatever it is given)
extern "C" int __cdecl WinMainCRTStartup( void );

extern "C" int __cdecl cowkitServicePackWinMainEntry( void )
{
   if ( !cowkitServicePackOk( cowkitServicePackProgramName() ) )
      ExitProcess( 1 );
   return WinMainCRTStartup();
}
