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
// xpthunk_test.cpp -- calls the thunked functions and prints what they
// give.  Run it twice, as is (the real functions, Vista and later) and with
// COWKIT_XPTHUNK_FALLBACK=1 (cowkit's fallbacks, as on XP), and compare.
// Link with xpthunk.o first:
//   i686-w64-mingw32-g++ -O2 -std=gnu++11 -Wall -Wextra xpthunk_test.cpp ../i686/xpthunk.o -o xpthunk_test.exe -lshell32 -lole32 -liphlpapi -ldwmapi -lpsapi
#define _WIN32_WINNT 0x0601
#define MINGW_HAS_SECURE_API 1
#define PSAPI_VERSION 2
#include <winsock2.h>
#ifndef NOMINMAX   // (CowKit 0.37.0: windows.h's min / max macros kept out, as in the rest of CowKit)
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#include <knownfolders.h>
#include <iphlpapi.h>
#include <dwmapi.h>
#include <psapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

static int nFailed = 0;
// (CowKit 0.23.4: cond is evaluated once, as in xpthunk_qt6_test.cpp)
#define CHECK( cond, ... ) do { const bool bCheckOk = ( cond ); printf( "%-4s ", bCheckOk ? "ok" : "FAIL" ); printf( __VA_ARGS__ ); printf( "\n" ); if ( !bCheckOk ) ++nFailed; } while( 0 )

int main() {
   // GetTickCount64 vs GetTickCount: the low 32 bits agree (within a tick)
   const ULONGLONG ull = GetTickCount64();
   const DWORD dw = GetTickCount();
   CHECK( (DWORD) ull <= dw && dw - (DWORD) ull < 1000, "GetTickCount64 low part %lu ~ GetTickCount %lu",
          (unsigned long) (DWORD) ull, (unsigned long) dw );

   // CompareStringEx
   const int nLess = CompareStringEx( L"en-US", 0, L"apple", -1, L"banana", -1, NULL, NULL, 0 );
   const int nCase = CompareStringEx( LOCALE_NAME_USER_DEFAULT, NORM_IGNORECASE, L"ABC", -1, L"abc", -1, NULL, NULL, 0 );
   const int nLing = CompareStringEx( L"de-DE", LINGUISTIC_IGNORECASE, L"Straße", -1, L"STRASSE", -1, NULL, NULL, 0 );
   CHECK( nLess == CSTR_LESS_THAN, "CompareStringEx en-US apple < banana (%d)", nLess );
   CHECK( nCase == CSTR_EQUAL, "CompareStringEx user NORM_IGNORECASE ABC == abc (%d)", nCase );
   printf( "     CompareStringEx de-DE LINGUISTIC_IGNORECASE Straße / STRASSE = %d (informational)\n", nLing );

   // GetUserPreferredUILanguages
   ULONG ulNum = 0, ulSize = 0;
   BOOL b = GetUserPreferredUILanguages( MUI_LANGUAGE_NAME, &ulNum, NULL, &ulSize );
   wchar_t szLangs[256] = { 0 };
   ULONG ulSize2 = 256;
   BOOL b2 = GetUserPreferredUILanguages( MUI_LANGUAGE_NAME, &ulNum, szLangs, &ulSize2 );
   CHECK( b && b2 && ulNum >= 1 && szLangs[0], "GetUserPreferredUILanguages: %lu language(s), first \"%ls\"",
          ulNum, szLangs );

   // GetFileInformationByHandleEx on this program's own exe
   wchar_t szExe[MAX_PATH];
   GetModuleFileNameW( NULL, szExe, MAX_PATH );
   HANDLE h = CreateFileW( szExe, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
   FILE_BASIC_INFO basic; FILE_STANDARD_INFO standard;
   struct { ULONGLONG vol; BYTE id[16]; } idInfo;
   const BOOL bBasic = GetFileInformationByHandleEx( h, FileBasicInfo, &basic, sizeof( basic ) );
   const BOOL bStd = GetFileInformationByHandleEx( h, FileStandardInfo, &standard, sizeof( standard ) );
   const BOOL bId = GetFileInformationByHandleEx( h, (FILE_INFO_BY_HANDLE_CLASS) 18, &idInfo, sizeof( idInfo ) );
   LARGE_INTEGER size; GetFileSizeEx( h, &size );
   CHECK( bBasic && !( basic.FileAttributes & FILE_ATTRIBUTE_DIRECTORY ), "GetFileInformationByHandleEx FileBasicInfo attrs 0x%lx",
          (unsigned long) basic.FileAttributes );
   CHECK( bStd && standard.EndOfFile.QuadPart == size.QuadPart && !standard.Directory,
          "GetFileInformationByHandleEx FileStandardInfo size %lld (GetFileSizeEx %lld)",
          (long long) standard.EndOfFile.QuadPart, (long long) size.QuadPart );
   printf( "     GetFileInformationByHandleEx FileIdInfo: %s (informational; FAT32 / Wine may say no)\n", bId ? "yes" : "no" );
   CloseHandle( h );

   // SHGetKnownFolderPath
   PWSTR pszDocs = NULL, pszLocal = NULL;
   const HRESULT hr1 = SHGetKnownFolderPath( FOLDERID_Documents, 0, NULL, &pszDocs );
   const HRESULT hr2 = SHGetKnownFolderPath( FOLDERID_LocalAppData, 0, NULL, &pszLocal );
   CHECK( SUCCEEDED( hr1 ) && pszDocs && *pszDocs, "SHGetKnownFolderPath Documents: %ls", pszDocs ? pszDocs : L"(none)" );
   CHECK( SUCCEEDED( hr2 ) && pszLocal && *pszLocal, "SHGetKnownFolderPath LocalAppData: %ls", pszLocal ? pszLocal : L"(none)" );
   CoTaskMemFree( pszDocs ); CoTaskMemFree( pszLocal );

   // K32GetProcessMemoryInfo (psapi.h with PSAPI_VERSION 2)
   PROCESS_MEMORY_COUNTERS pmc;
   const BOOL bMem = GetProcessMemoryInfo( GetCurrentProcess(), &pmc, sizeof( pmc ) );
   CHECK( bMem && pmc.WorkingSetSize > 0, "GetProcessMemoryInfo (K32) working set %lu KB",
          (unsigned long) ( pmc.WorkingSetSize / 1024 ) );

   // msvcrt _s
   wchar_t szBuf[64];
   size_t nReq = 0;
   _wputenv( L"XPTHUNK_TEST=hello" );
   const int nErr = _wgetenv_s( &nReq, szBuf, 64, L"XPTHUNK_TEST" );
   CHECK( nErr == 0 && nReq == 6 && wcscmp( szBuf, L"hello" ) == 0, "_wgetenv_s -> \"%ls\" (%u)", szBuf, (unsigned) nReq );
   const int nPrinted = swprintf_s( szBuf, 64, L"%d-%ls", 42, L"cow" );
   CHECK( nPrinted == 6 && wcscmp( szBuf, L"42-cow" ) == 0, "swprintf_s -> \"%ls\" (%d)", szBuf, nPrinted );

   // iphlpapi LUID round trip
   NET_LUID luid; NET_IFINDEX idx = 0; wchar_t szIf[64];
   const DWORD e1 = ConvertInterfaceIndexToLuid( 1, &luid );
   const DWORD e2 = e1 ? e1 : ConvertInterfaceLuidToIndex( &luid, &idx );
   const DWORD e3 = e1 ? e1 : ConvertInterfaceLuidToNameW( &luid, szIf, 64 );
   CHECK( e1 == 0 && e2 == 0 && idx == 1, "ConvertInterfaceIndexToLuid / LuidToIndex: 1 -> %lu", (unsigned long) idx );
   printf( "     ConvertInterfaceLuidToNameW: %s %ls (informational)\n", e3 == 0 ? "ok" : "error", e3 == 0 ? szIf : L"" );

   // dwmapi
   BOOL bComp = TRUE;
   const HRESULT hr3 = DwmIsCompositionEnabled( &bComp );
   printf( "     DwmIsCompositionEnabled: hr 0x%08lx, enabled %d (informational)\n", (unsigned long) hr3, bComp );

   printf( "%s, %d failed\n", nFailed ? "FAILED" : "all ok", nFailed );
   return nFailed;
}
