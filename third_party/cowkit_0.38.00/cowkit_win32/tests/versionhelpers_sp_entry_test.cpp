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
// versionhelpers_sp_entry_test.cpp -- CowKit 0.23.6 (requested by Forrest Cowcat): a program whose
// entry point is versionhelpers_sp's.  Windows only.  Checks that
//   1. the exe's entry point (its PE header's AddressOfEntryPoint) is cowkitServicePackMainEntry
//      (built with COWKIT_SP_TEST_GUI: cowkitServicePackWinMainEntry), so the check really ran first;
//   2. the C runtime started after it (main / WinMain is running, with its arguments; a static
//      object's constructor ran);
//   3. cowkitServicePackOk() says yes on this Windows (run it on Windows 7 or later, or on XP SP3 /
//      2003 SP2 / Vista SP2: on an older service pack the message box comes and the program exits 1
//      before main -- that is the other half of the test, by hand).
// Console form: prints one line per check and "all ok" / "N FAILED", exit code 0 / 1.
// GUI form: prints nothing (no console); exit code 0 / the number of failed checks.
#include "cowkit_win32/versionhelpers_sp.h"
#ifndef NOMINMAX   // (CowKit 0.37.0: windows.h's min / max macros kept out, as in the rest of CowKit)
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdio>

extern "C" int __cdecl cowkitServicePackMainEntry( void );
extern "C" int __cdecl cowkitServicePackWinMainEntry( void );

extern "C" const wchar_t* cowkitServicePackProgramName( void )
{
   return L"CowKit versionhelpers_sp_entry_test";
}

namespace {

int nConstructed = 0;
struct StaticObject { StaticObject() { nConstructed = 42; } };
StaticObject staticObject;

int nFailed = 0;

void check( bool bOk, const char* szWhat )
{
#ifndef COWKIT_SP_TEST_GUI
   std::printf( "%-4s %s\n", bOk ? "ok" : "FAIL", szWhat );
#else
   (void) szWhat;
#endif
   if ( !bOk ) ++nFailed;
}

void* entryPointOfThisExe()
{
   BYTE* pBase = (BYTE*) GetModuleHandleW( 0 );
   const IMAGE_DOS_HEADER* pDos = (const IMAGE_DOS_HEADER*) pBase;
   const IMAGE_NT_HEADERS* pNt = (const IMAGE_NT_HEADERS*) ( pBase + pDos->e_lfanew );
   return pBase + pNt->OptionalHeader.AddressOfEntryPoint;
}

int runChecks( bool bArgumentsOk )
{
#ifdef COWKIT_SP_TEST_GUI
   void* pWanted = (void*) &cowkitServicePackWinMainEntry;
#else
   void* pWanted = (void*) &cowkitServicePackMainEntry;
#endif
   check( entryPointOfThisExe() == pWanted, "the exe's entry point is versionhelpers_sp's" );
   check( nConstructed == 42, "the C runtime started after it (static constructor ran)" );
   check( bArgumentsOk, "the C runtime started after it (arguments passed on)" );
   check( cowkitServicePackOk( cowkitServicePackProgramName() ) == 1, "cowkitServicePackOk: this Windows is new enough" );
#ifndef COWKIT_SP_TEST_GUI
   OSVERSIONINFOW info = {};
   info.dwOSVersionInfoSize = sizeof( info );
   // (0.23.9) requested by Forrest Cowcat: no hidden warnings. The SDK marks GetVersionExW deprecated
   // (C4996); the 0.23.6 "#pragma warning( suppress )" hid it and did not even work (the #endif line
   // came between). This test wants the possibly shimmed answer on purpose, so it looks the function
   // up in kernel32 by name -- same function, no deprecated declaration used. Only printed, not checked.
   typedef BOOL (WINAPI *GetVersionExW_t)( OSVERSIONINFOW* );
   const HMODULE hKernel32 = GetModuleHandleW( L"kernel32.dll" );
   const GetVersionExW_t pGetVersionExW = hKernel32 ? (GetVersionExW_t)(void*) GetProcAddress( hKernel32, "GetVersionExW" ) : NULL;
   if ( pGetVersionExW && pGetVersionExW( &info ) )
      std::printf( "     (GetVersionExW says %lu.%lu build %lu, %ls; it may be shimmed -- the check uses RtlGetVersion)\n",
         info.dwMajorVersion, info.dwMinorVersion, info.dwBuildNumber, info.szCSDVersion );
   if ( nFailed ) std::printf( "%d FAILED\n", nFailed ); else std::printf( "all ok\n" );
#endif
   return nFailed;
}

}   // namespace

#ifdef COWKIT_SP_TEST_GUI
int WINAPI WinMain( HINSTANCE hInstance, HINSTANCE, LPSTR, int )
{
   return runChecks( hInstance == GetModuleHandleW( 0 ) );
}
#else
int main( int argc, char** argv )
{
   return runChecks( argc >= 1 && argv && argv[0] ) ? 1 : 0;
}
#endif
