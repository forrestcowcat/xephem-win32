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
// versionhelpers_sp.h -- CowKit 0.23.6 (requested by Forrest Cowcat, for Consed's Qt 6 Vista / XP
// builds): the lowest service pack a program built for old Windows accepts, checked before anything
// else runs, with a message box when this Windows is below it.  Named after the SDK's versionhelpers.h
// (IsWindowsXPSP3OrGreater, ...), whose idea this is; the version is read with ntdll's RtlGetVersion,
// which compatibility mode does not change (GetVersionEx can be told to lie).
//
// The minimum (Forrest Cowcat, 2026-12-02):
//   Windows XP (5.1) ......................... Service Pack 3
//   Windows Server 2003, XP x64 (5.2) ........ Service Pack 2
//   Windows Vista, Server 2008 (6.0) ......... Service Pack 2
//   Windows 7 / Server 2008 R2 (6.1) and later  any
//   Windows 2000 and older ................... no
//
// Use it as the program's entry point, so the check runs before the C runtime's and Qt's own start-up
// code (which may already call functions an older service pack lacks):
//   MSVC:   /ENTRY:cowkitServicePackWinMainEntry   (a GUI program: WinMain / Qt's entry point)
//           /ENTRY:cowkitServicePackMainEntry      (a console program: main)
//   MinGW:  -Wl,-e,cowkitServicePackWinMainEntry   (i686: -Wl,-e,_cowkitServicePackWinMainEntry)
// compile versionhelpers_sp.cpp and the one entry file it uses (versionhelpers_sp_winmain.cpp or
// versionhelpers_sp_main.cpp; each pulls in only its own C runtime start-up) without a stack cookie
// (MSVC /GS-, GCC -fno-stack-protector: the C runtime sets the cookie up only after this runs), and define
//   extern "C" const wchar_t* cowkitServicePackProgramName( void ) { return L"MyProgram"; }
// The functions an older service pack lacks must not be imported directly (else Windows refuses to
// load the program before this check runs): xpthunk's slots resolve them by name.
//
// No C runtime and no static data: it runs before the C runtime has started.
#ifndef COWKIT_WIN32_VERSIONHELPERS_SP_H
#define COWKIT_WIN32_VERSIONHELPERS_SP_H

#ifdef __cplusplus
extern "C" {
#endif

// The service pack Windows major.minor needs: 0 (any), 2 or 3; -1: this Windows is too old for any.
// (Pure rule, no Windows calls: also compiled and tested on other systems.)
static inline int cowkitRequiredServicePack( unsigned nMajor, unsigned nMinor )
{
   if ( nMajor < 5 || ( nMajor == 5 && nMinor == 0 ) ) return -1;   // Windows 2000, NT 4 and older
   if ( nMajor == 5 && nMinor == 1 ) return 3;                       // XP
   if ( nMajor == 5 ) return 2;                                      // Server 2003, XP x64
   if ( nMajor == 6 && nMinor == 0 ) return 2;                       // Vista, Server 2008
   return 0;                                                         // 7 and later
}

// Which Windows, for the message: "Windows XP", "Windows Server 2003 / Windows XP x64",
// "Windows Vista / Windows Server 2008", or "Windows XP Service Pack 3 or later" for too old ones.
static inline const wchar_t* cowkitServicePackWindowsName( unsigned nMajor, unsigned nMinor )
{
   if ( nMajor < 5 || ( nMajor == 5 && nMinor == 0 ) ) return L"Windows XP Service Pack 3 or later";
   if ( nMajor == 5 && nMinor == 1 ) return L"Windows XP";
   if ( nMajor == 5 ) return L"Windows Server 2003 / Windows XP x64";
   return L"Windows Vista / Windows Server 2008";
}

#if defined( _WIN32 )
// Reads this Windows' version; when it is below the minimum, shows
//   "<program> needs <Windows> Service Pack <n>.  Please install Service Pack <n> and start <program>
//   again."   (too old: "<program> needs Windows XP Service Pack 3 or later.")
// in a message box and returns 0; otherwise returns 1 (also when the version cannot be read).
int cowkitServicePackOk( const wchar_t* szProgramName );

// Defined by the program (see above): its name, for the message box.
const wchar_t* cowkitServicePackProgramName( void );
#endif

#ifdef __cplusplus
}
#endif

#endif
