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
// versionhelpers_sp_rule_test.cpp -- CowKit 0.23.6: the service-pack rule of versionhelpers_sp.h
// (pure, no Windows calls), on every system.  Prints one line per case and "all ok" / "N FAILED".
#include "cowkit_win32/versionhelpers_sp.h"
#include <cstdio>
#include <cwchar>

int main()
{
   struct Case { unsigned nMajor, nMinor; int nNeeded; const wchar_t* szName; };
   const Case aCases[] = {
      { 4, 0, -1, L"Windows XP Service Pack 3 or later" },   // NT 4
      { 5, 0, -1, L"Windows XP Service Pack 3 or later" },   // 2000
      { 5, 1, 3, L"Windows XP" },
      { 5, 2, 2, L"Windows Server 2003 / Windows XP x64" },
      { 6, 0, 2, L"Windows Vista / Windows Server 2008" },
      { 6, 1, 0, 0 }, { 6, 2, 0, 0 }, { 6, 3, 0, 0 }, { 10, 0, 0, 0 }, { 11, 0, 0, 0 },
   };
   int nFailed = 0;
   for( const Case& c : aCases ) {
      const int nGot = cowkitRequiredServicePack( c.nMajor, c.nMinor );
      const bool bNameOk = !c.szName || std::wcscmp( cowkitServicePackWindowsName( c.nMajor, c.nMinor ), c.szName ) == 0;
      const bool bOk = nGot == c.nNeeded && bNameOk;
      std::printf( "%-4s %u.%u needs %d (want %d)%s\n", bOk ? "ok" : "FAIL", c.nMajor, c.nMinor, nGot, c.nNeeded, bNameOk ? "" : ", wrong name" );
      if ( !bOk ) ++nFailed;
   }
   if ( nFailed ) std::printf( "%d FAILED\n", nFailed ); else std::printf( "all ok\n" );
   return nFailed ? 1 : 0;
}
