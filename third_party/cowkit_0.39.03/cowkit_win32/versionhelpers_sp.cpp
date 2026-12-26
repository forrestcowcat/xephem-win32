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
// versionhelpers_sp.cpp -- CowKit 0.23.6 (requested by Forrest Cowcat).  See versionhelpers_sp.h.
// No C runtime: it runs from the program's entry point, before the C runtime has started.
#include "versionhelpers_sp.h"
#ifndef NOMINMAX   // (CowKit 0.37.0: windows.h's min / max macros kept out, as in the rest of CowKit)
#define NOMINMAX
#endif
#include <windows.h>

namespace {

typedef LONG ( WINAPI* RtlGetVersionFn )( OSVERSIONINFOEXW* );
typedef int ( WINAPI* MessageBoxWFn )( HWND, LPCWSTR, LPCWSTR, UINT );

// appends szFrom to szTo (nRoom wide characters in all, the terminating 0 included)
void appendText( wchar_t* szTo, int nRoom, const wchar_t* szFrom )
{
   int n = 0;
   while( n < nRoom - 1 && szTo[n] ) ++n;
   while( n < nRoom - 1 && *szFrom ) szTo[n++] = *szFrom++;
   szTo[n] = 0;
}

}   // namespace

extern "C" int cowkitServicePackOk( const wchar_t* szProgramName )
{
   HMODULE hNtdll = GetModuleHandleW( L"ntdll.dll" );
   RtlGetVersionFn pRtlGetVersion = hNtdll ? (RtlGetVersionFn) (void*) GetProcAddress( hNtdll, "RtlGetVersion" ) : 0;
   if ( !pRtlGetVersion )
      return 1;   // (every NT since 2000 has it)
   OSVERSIONINFOEXW info;
   BYTE* pByte = (BYTE*) &info;
   for( unsigned n = 0; n < sizeof( info ); ++n ) pByte[n] = 0;   // (no memset: no C runtime yet)
   info.dwOSVersionInfoSize = sizeof( info );
   if ( pRtlGetVersion( &info ) != 0 )
      return 1;
   const int nNeeded = cowkitRequiredServicePack( info.dwMajorVersion, info.dwMinorVersion );
   if ( nNeeded == 0 || ( nNeeded > 0 && info.wServicePackMajor >= nNeeded ) )
      return 1;

   const wchar_t* szName = szProgramName && *szProgramName ? szProgramName : L"This program";
   const wchar_t szDigit[2] = { (wchar_t) ( L'0' + ( nNeeded > 0 ? nNeeded : 0 ) ), 0 };
   wchar_t szText[512] = { 0 };
   appendText( szText, 512, szName );
   appendText( szText, 512, L" needs " );
   appendText( szText, 512, cowkitServicePackWindowsName( info.dwMajorVersion, info.dwMinorVersion ) );
   if ( nNeeded > 0 ) {
      appendText( szText, 512, L" Service Pack " );
      appendText( szText, 512, szDigit );
      appendText( szText, 512, L".\n\nPlease install Service Pack " );
      appendText( szText, 512, szDigit );
      appendText( szText, 512, L" and start " );
      appendText( szText, 512, szName );
      appendText( szText, 512, L" again." );
   }
   else
      appendText( szText, 512, L"." );

   HMODULE hUser32 = LoadLibraryW( L"user32.dll" );
   MessageBoxWFn pMessageBoxW = hUser32 ? (MessageBoxWFn) (void*) GetProcAddress( hUser32, "MessageBoxW" ) : 0;
   if ( pMessageBoxW )
      pMessageBoxW( 0, szText, szName, MB_OK | MB_ICONERROR );
   return 0;
}
