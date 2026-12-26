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
// xpthunk_qt6_test_win8.cpp (cowkit 0.23.7, requested by Forrest Cowcat) -- part of
// xpthunk_qt6_test: the four functions 0.23.7 added (CreateFile2, CopyFile2, D3D12CreateDevice,
// D3D12GetDebugInterface), and (0.23.8) GetLocaleInfoEx, CreateSymbolicLinkW and the CNG
// functions (bcrypt.dll / ncrypt.dll), and (0.23.10) pdh.dll's PdhAddEnglishCounterW, and (CowKit 0.37.35.01)
// the seven Qt Multimedia needs: InitOnceBeginInitialize / InitOnceComplete, avrt.dll's two, propsys.dll's three;
// (0.37.35.52) SetThreadInformation's ThreadPowerThrottling; (0.37.35.53) BCryptGenRandom; (0.37.35.54) four Media Foundation functions.  In its own file because CreateFile2 / CopyFile2 and their structures
// are declared by the Windows 8 headers (_WIN32_WINNT 0x0602), and xpthunk_qt6_test.cpp is
// compiled for Windows 7; here the SDK's / MinGW's own declarations are used (dllimport, so the
// calls go through the import slots, as Qt's and the C++ library's do).
#define _WIN32_WINNT 0x0602
#ifndef NOMINMAX   // (CowKit 0.37.0: windows.h's min / max macros kept out, as in the rest of CowKit)
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>   // (0.23.8) the CNG functions; their __imp_ slots are xpthunk's, so no import library is needed
#include <ncrypt.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>   // (0.23.10) swprintf
#include <objbase.h>   // (0.37.35.01) CoTaskMemFree
#include <propidl.h>   // (0.37.35.01) PROPVARIANT

// d3d12.h is not included (the D3D12 headers are not needed for this); declared here
extern "C" {
__declspec(dllimport) HRESULT WINAPI D3D12CreateDevice( IUnknown*, int, REFIID, void** );
__declspec(dllimport) HRESULT WINAPI D3D12GetDebugInterface( REFIID, void** );
// (0.23.10) pdh.h is not included either: only this one is called through its import slot (xpthunk's);
// the other pdh.dll functions the test needs are looked up by name, so no pdh.lib / -lpdh is needed
__declspec(dllimport) LONG WINAPI PdhAddEnglishCounterW( HANDLE hQuery, LPCWSTR szFullCounterPath,
                                                         DWORD_PTR dwUserData, HANDLE* phCounter );
// (0.37.35.01) avrt.h and propvarutil.h are not included either (MinGW's propvarutil.h declares
// PropVariantToGUID with a pointer, the SDK's with a reference: the same stdcall symbol either way)
__declspec(dllimport) HANDLE WINAPI AvSetMmThreadCharacteristicsA( LPCSTR TaskName, LPDWORD TaskIndex );
__declspec(dllimport) BOOL WINAPI AvSetMmThreadPriority( HANDLE AvrtHandle, LONG Priority );
__declspec(dllimport) HRESULT WINAPI PropVariantToStringAlloc( const PROPVARIANT& propvar, PWSTR* ppszOut );
__declspec(dllimport) HRESULT WINAPI PropVariantToUInt32( const PROPVARIANT& propvarIn, ULONG* pulRet );
__declspec(dllimport) HRESULT WINAPI PropVariantToGUID( const PROPVARIANT& propvar, GUID* pguid );
// (0.37.35.54) Media Foundation: the four functions Qt's FFmpeg plugin imports; no MF headers
__declspec(dllimport) HRESULT WINAPI MFCreateAttributes( void** ppMFAttributes, UINT32 cInitialSize );
__declspec(dllimport) HRESULT WINAPI MFGetStrideForBitmapInfoHeader( DWORD format, DWORD dwWidth, LONG* pStride );
__declspec(dllimport) HRESULT WINAPI MFCreateDeviceSource( void* pAttributes, void** ppSource );
__declspec(dllimport) HRESULT WINAPI MFCreateSourceReaderFromMediaSource( void* pMediaSource, void* pAttributes, void** ppSourceReader );
}

static int nFailedWin8 = 0;
#define CHECK( cond, ... ) do { const bool bCheckOk = ( cond ); printf( "%-4s ", bCheckOk ? "ok" : "FAIL" ); printf( __VA_ARGS__ ); printf( "\n" ); if ( !bCheckOk ) ++nFailedWin8; } while( 0 )

// (0.37.35.01) InitOnceBeginInitialize from four threads at once: exactly one runs the init
static INIT_ONCE initOnceRace = INIT_ONCE_STATIC_INIT;
static volatile LONG nInitOnceRuns = 0;
static volatile LONG nInitOnceBad = 0;
static DWORD WINAPI initOnceRaceThread( LPVOID )
{
   BOOL bPending = FALSE;
   if ( !InitOnceBeginInitialize( &initOnceRace, 0, &bPending, NULL ) ) {
      InterlockedIncrement( &nInitOnceBad );
      return 1;
   }
   if ( bPending ) {
      InterlockedIncrement( &nInitOnceRuns );
      Sleep( 30 );   // the others must wait here, not run it too
      if ( !InitOnceComplete( &initOnceRace, 0, NULL ) )
         InterlockedIncrement( &nInitOnceBad );
   }
   else if ( nInitOnceRuns != 1 )
      InterlockedIncrement( &nInitOnceBad );   // "done" before it was done
   return 0;
}

// (0.37.35.01) a PropVariantToStringAlloc result as UTF-8-free ASCII for printf ("" if none)
static bool propString( const PROPVARIANT& pv, HRESULT& hr, char* szOut, size_t nOut )
{
   PWSTR psz = NULL;
   hr = PropVariantToStringAlloc( pv, &psz );
   szOut[0] = '\0';
   if ( FAILED( hr ) )
      return psz == NULL;
   size_t i = 0;
   for( ; psz && psz[i] && i + 1 < nOut; ++i )
      szOut[i] = psz[i] < 128 ? (char) psz[i] : '?';
   szOut[i] = '\0';
   CoTaskMemFree( psz );
   return true;
}

static DWORD fileSize( const wchar_t* szPath )
{
   WIN32_FILE_ATTRIBUTE_DATA data;
   if ( !GetFileAttributesExW( szPath, GetFileExInfoStandard, &data ) )
      return (DWORD) -1;
   return data.nFileSizeLow;
}

// returns the number of failed checks; bFallback: COWKIT_XPTHUNK_FALLBACK=1 (cowkit's own functions)
int xpthunkWin8Checks( bool bFallback )
{
   nFailedWin8 = 0;
   // two unused names in the temp folder (GetTempFileNameW makes the files; they are deleted first)
   wchar_t szDir[MAX_PATH], szA[MAX_PATH], szB[MAX_PATH];
   GetTempPathW( MAX_PATH, szDir );
   GetTempFileNameW( szDir, L"ck2", 0, szA );
   GetTempFileNameW( szDir, L"ck2", 0, szB );
   DeleteFileW( szA ); DeleteFileW( szB );

   // CreateFile2 with its parameters: create, write 6 bytes
   CREATEFILE2_EXTENDED_PARAMETERS params;
   ZeroMemory( &params, sizeof( params ) );
   params.dwSize = sizeof( params );
   params.dwFileAttributes = FILE_ATTRIBUTE_NORMAL;
   params.dwFileFlags = FILE_FLAG_SEQUENTIAL_SCAN;
   HANDLE hFile = CreateFile2( szA, GENERIC_WRITE, 0, CREATE_ALWAYS, &params );
   const DWORD dwCreateError = GetLastError();
   DWORD dwWritten = 0;
   const BOOL bWritten = hFile != INVALID_HANDLE_VALUE && WriteFile( hFile, "cowkit", 6, &dwWritten, NULL );
   if ( hFile != INVALID_HANDLE_VALUE ) CloseHandle( hFile );
   CHECK( hFile != INVALID_HANDLE_VALUE && bWritten && dwWritten == 6 && fileSize( szA ) == 6,
          "CreateFile2 (CREATE_ALWAYS, parameters) handle %d (error %lu), wrote %lu, size %lu",
          (int) ( hFile != INVALID_HANDLE_VALUE ), (unsigned long) dwCreateError, (unsigned long) dwWritten, (unsigned long) fileSize( szA ) );

   // CreateFile2 without parameters: open it again and read it back
   hFile = CreateFile2( szA, GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, NULL );
   char ach[8] = { 0 };
   DWORD dwRead = 0;
   const BOOL bRead = hFile != INVALID_HANDLE_VALUE && ReadFile( hFile, ach, sizeof( ach ), &dwRead, NULL );
   if ( hFile != INVALID_HANDLE_VALUE ) CloseHandle( hFile );
   CHECK( bRead && dwRead == 6 && memcmp( ach, "cowkit", 6 ) == 0, "CreateFile2 (OPEN_EXISTING, no parameters) read %lu bytes \"%.6s\"",
          (unsigned long) dwRead, ach );

   // CreateFile2: a file that is not there
   hFile = CreateFile2( szB, GENERIC_READ, 0, OPEN_EXISTING, NULL );
   const DWORD dwMissing = GetLastError();
   CHECK( hFile == INVALID_HANDLE_VALUE && dwMissing == ERROR_FILE_NOT_FOUND, "CreateFile2 on a missing file: error %lu (want 2)", (unsigned long) dwMissing );
   if ( hFile != INVALID_HANDLE_VALUE ) CloseHandle( hFile );

   // CreateFile2: parameters with a wrong dwSize (only cowkit's: what Windows does with it is not documented)
   if ( bFallback ) {
      params.dwSize = 4;
      hFile = CreateFile2( szB, GENERIC_WRITE, 0, CREATE_ALWAYS, &params );
      const DWORD dwBadSize = GetLastError();
      CHECK( hFile == INVALID_HANDLE_VALUE && dwBadSize == ERROR_INVALID_PARAMETER && GetFileAttributesW( szB ) == INVALID_FILE_ATTRIBUTES,
             "CreateFile2 fallback, dwSize 4: error %lu (want 87), no file", (unsigned long) dwBadSize );
      if ( hFile != INVALID_HANDLE_VALUE ) CloseHandle( hFile );
      params.dwSize = sizeof( params );
   }

   // CopyFile2: copy, then the same with COPY_FILE_FAIL_IF_EXISTS (must fail), then overwrite
   COPYFILE2_EXTENDED_PARAMETERS copy;
   ZeroMemory( &copy, sizeof( copy ) );
   copy.dwSize = sizeof( copy );
   copy.dwCopyFlags = COPY_FILE_FAIL_IF_EXISTS;
   const HRESULT hrCopy = CopyFile2( szA, szB, &copy );
   CHECK( hrCopy == S_OK && fileSize( szB ) == 6, "CopyFile2 0x%08lx, copy's size %lu", (unsigned long) hrCopy, (unsigned long) fileSize( szB ) );
   const HRESULT hrExists = CopyFile2( szA, szB, &copy );
   CHECK( hrExists == HRESULT_FROM_WIN32( ERROR_FILE_EXISTS ), "CopyFile2 FAIL_IF_EXISTS onto the copy: 0x%08lx (want 0x80070050)", (unsigned long) hrExists );
   copy.dwCopyFlags = 0;
   const HRESULT hrOver = CopyFile2( szA, szB, &copy );
   const HRESULT hrNoParams = CopyFile2( szA, szB, NULL );
   CHECK( hrOver == S_OK && hrNoParams == S_OK, "CopyFile2 overwrite 0x%08lx, without parameters 0x%08lx", (unsigned long) hrOver, (unsigned long) hrNoParams );
   DeleteFileW( szB );
   const HRESULT hrMissing = CopyFile2( szB, szA, NULL );
   CHECK( hrMissing == HRESULT_FROM_WIN32( ERROR_FILE_NOT_FOUND ), "CopyFile2 from a missing file: 0x%08lx (want 0x80070002)", (unsigned long) hrMissing );
   DeleteFileW( szA ); DeleteFileW( szB );

   // D3D12CreateDevice / D3D12GetDebugInterface: only cowkit's (Windows' own ones are not called: a
   // computer without Direct3D 12 would say no for its own reasons)
   if ( bFallback ) {
      const GUID iid = { 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0 } };
      void* pDevice = (void*) 1; void* pDebug = (void*) 1;
      const HRESULT hrDevice = D3D12CreateDevice( NULL, 0xb000, iid, &pDevice );
      const HRESULT hrDebug = D3D12GetDebugInterface( iid, &pDebug );
      CHECK( FAILED( hrDevice ) && !pDevice && FAILED( hrDebug ) && !pDebug, "D3D12CreateDevice fallback 0x%08lx, D3D12GetDebugInterface fallback 0x%08lx, pointers %p %p",
             (unsigned long) hrDevice, (unsigned long) hrDebug, pDevice, pDebug );
   }
   else
      printf( "     D3D12CreateDevice / D3D12GetDebugInterface: Windows' own, not called (informational)\n" );

   // ---- (0.23.8) GetLocaleInfoEx: both ways
   wchar_t szLoc[85] = { 0 };
   const int nName = GetLocaleInfoEx( L"en-US", LOCALE_SNAME, szLoc, 85 );
   CHECK( nName == 6 && wcscmp( szLoc, L"en-US" ) == 0, "GetLocaleInfoEx en-US LOCALE_SNAME -> %d \"%ls\"", nName, szLoc );
   const int nLang = GetLocaleInfoEx( L"en-US", LOCALE_SENGLISHLANGUAGENAME, szLoc, 85 );
   CHECK( nLang > 0 && wcscmp( szLoc, L"English" ) == 0, "GetLocaleInfoEx en-US English language name -> \"%ls\"", szLoc );
   const int nSize = GetLocaleInfoEx( L"de-DE", LOCALE_SNAME, NULL, 0 );
   CHECK( nSize == 6, "GetLocaleInfoEx de-DE LOCALE_SNAME size query -> %d (want 6)", nSize );
   const int nUser = GetLocaleInfoEx( NULL, LOCALE_SNAME, szLoc, 85 );
   CHECK( nUser > 0, "GetLocaleInfoEx user default LOCALE_SNAME -> \"%ls\"", szLoc );
   SetLastError( 0 );
   const int nBad = GetLocaleInfoEx( L"xx-NOPE", LOCALE_SNAME, szLoc, 85 );
   const DWORD dwBad = GetLastError();
   // (0.23.9) requested by Forrest Cowcat: Windows 10's own GetLocaleInfoEx accepts any well-formed tag
   // (xx-NOPE gave 8, error 0 on Forrest's Win10, 2026-12-05), so only cowkit's fallback is held to "0, 87"
   // (what XP / Vista do with a name they don't know); Windows' own answer is printed.
   if ( bFallback ) {
      CHECK( nBad == 0 && dwBad == ERROR_INVALID_PARAMETER, "GetLocaleInfoEx xx-NOPE -> %d, error %lu (want 0, 87)", nBad, (unsigned long) dwBad );
   }
   else {
      printf( "     GetLocaleInfoEx xx-NOPE: Windows' own -> %d, error %lu (informational: Windows 10 accepts any well-formed tag)\n", nBad, (unsigned long) dwBad );
   }

   // ---- (0.23.8) CreateSymbolicLinkW: cowkit's says "not supported" and makes nothing
   //      (Windows' own needs a privilege or developer mode: informational only)
   if ( bFallback ) {
      wchar_t szLink[MAX_PATH];
      GetTempFileNameW( szDir, L"ck3", 0, szLink );
      DeleteFileW( szLink );
      SetLastError( 0 );
      const BOOLEAN bLink = CreateSymbolicLinkW( szLink, L"C:\\Windows", SYMBOLIC_LINK_FLAG_DIRECTORY );
      const DWORD dwLink = GetLastError();
      CHECK( !bLink && dwLink == ERROR_NOT_SUPPORTED && GetFileAttributesW( szLink ) == INVALID_FILE_ATTRIBUTES,
             "CreateSymbolicLinkW fallback -> %d, error %lu (want 0, 50), nothing made", (int) bLink, (unsigned long) dwLink );
   }
   else
      printf( "     CreateSymbolicLinkW: Windows' own, not called (needs a privilege; informational)\n" );

   // ---- (0.23.8) CNG: Windows' own open AES and the key storage provider; cowkit's says not supported
   BCRYPT_ALG_HANDLE hAlg = (BCRYPT_ALG_HANDLE) 1;
   const NTSTATUS stOpen = BCryptOpenAlgorithmProvider( &hAlg, BCRYPT_AES_ALGORITHM, NULL, 0 );
   NCRYPT_PROV_HANDLE hProv = 1;
   const SECURITY_STATUS ssOpen = NCryptOpenStorageProvider( &hProv, MS_KEY_STORAGE_PROVIDER, 0 );
   ULONG cbFunctions = 1; PCRYPT_CONTEXT_FUNCTIONS pFunctions = (PCRYPT_CONTEXT_FUNCTIONS) 1;
   const NTSTATUS stEnum = BCryptEnumContextFunctions( CRYPT_LOCAL, L"SSL", NCRYPT_SCHANNEL_INTERFACE, &cbFunctions, &pFunctions );
   if ( bFallback ) {
      CHECK( stOpen == (NTSTATUS) 0xC00000BBL && hAlg == NULL, "BCryptOpenAlgorithmProvider fallback 0x%08lx, handle %p (want 0xc00000bb, NULL)", (unsigned long) stOpen, (void*) hAlg );
      CHECK( ssOpen == (SECURITY_STATUS) 0x80090029L && hProv == 0, "NCryptOpenStorageProvider fallback 0x%08lx, handle %lu (want 0x80090029, 0)", (unsigned long) ssOpen, (unsigned long) hProv );
      CHECK( stEnum == (NTSTATUS) 0xC00000BBL && cbFunctions == 0 && pFunctions == NULL, "BCryptEnumContextFunctions fallback 0x%08lx, %lu bytes, %p", (unsigned long) stEnum, (unsigned long) cbFunctions, (void*) pFunctions );
      BCRYPT_KEY_HANDLE hKey = (BCRYPT_KEY_HANDLE) 1;
      UCHAR abSecret[16] = { 0 };
      const NTSTATUS stKey = BCryptGenerateSymmetricKey( NULL, &hKey, NULL, 0, abSecret, 16, 0 );
      ULONG cbResult = 99;
      const NTSTATUS stEnc = BCryptEncrypt( NULL, abSecret, 16, NULL, NULL, 0, abSecret, 16, &cbResult, 0 );
      CHECK( stKey == (NTSTATUS) 0xC00000BBL && hKey == NULL && stEnc == (NTSTATUS) 0xC00000BBL && cbResult == 0,
             "BCryptGenerateSymmetricKey / BCryptEncrypt fallback 0x%08lx 0x%08lx, key %p, %lu bytes", (unsigned long) stKey, (unsigned long) stEnc, (void*) hKey, (unsigned long) cbResult );
      BCryptFreeBuffer( NULL );
      CHECK( NCryptFreeObject( 0 ) == (SECURITY_STATUS) 0x80090026L, "NCryptFreeObject fallback: NTE_INVALID_HANDLE" );
   }
   else {
      CHECK( stOpen == 0 && hAlg != NULL, "BCryptOpenAlgorithmProvider AES 0x%08lx", (unsigned long) stOpen );
      if ( stOpen == 0 ) BCryptCloseAlgorithmProvider( hAlg, 0 );
      CHECK( ssOpen == 0 && hProv != 0, "NCryptOpenStorageProvider (software key storage) 0x%08lx", (unsigned long) ssOpen );
      if ( ssOpen == 0 ) NCryptFreeObject( hProv );
      printf( "     BCryptEnumContextFunctions SSL: 0x%08lx, %lu bytes (informational)\n", (unsigned long) stEnum, (unsigned long) cbFunctions );
      if ( stEnum == 0 && pFunctions ) BCryptFreeBuffer( pFunctions );
   }

   // ---- (0.23.10) PdhAddEnglishCounterW.  Windows' own: the English path works whatever the
   // language of Windows.  cowkit's (XP): PdhAddCounterW with the same path, so a path in this
   // Windows' own language works (made here from the counter indices 238 "Processor" and 6
   // "% Processor Time" with PdhLookupPerfNameByIndexW), an unknown one fails with the counter
   // cleared; the English path is only printed (it works on an English Windows only)
   typedef LONG ( WINAPI* PdhOpenQueryW_t )( LPCWSTR, DWORD_PTR, HANDLE* );
   typedef LONG ( WINAPI* PdhCloseQuery_t )( HANDLE );
   typedef LONG ( WINAPI* PdhLookupPerfNameByIndexW_t )( LPCWSTR, DWORD, LPWSTR, LPDWORD );
   HMODULE hPdh = LoadLibraryW( L"pdh.dll" );
   const PdhOpenQueryW_t pOpen = hPdh ? (PdhOpenQueryW_t) (void*) GetProcAddress( hPdh, "PdhOpenQueryW" ) : NULL;
   const PdhCloseQuery_t pClose = hPdh ? (PdhCloseQuery_t) (void*) GetProcAddress( hPdh, "PdhCloseQuery" ) : NULL;
   const PdhLookupPerfNameByIndexW_t pName = hPdh ? (PdhLookupPerfNameByIndexW_t) (void*) GetProcAddress( hPdh, "PdhLookupPerfNameByIndexW" ) : NULL;
   HANDLE hQuery = NULL;
   const LONG lOpen = ( pOpen && pClose && pName ) ? pOpen( NULL, 0, &hQuery ) : -1;
   CHECK( lOpen == 0 && hQuery != NULL, "PdhAddEnglishCounterW: pdh.dll's PdhOpenQueryW 0x%08lx", (unsigned long) lOpen );
   if ( lOpen == 0 && hQuery ) {
      HANDLE hCounter = (HANDLE) 1;
      const LONG lEnglish = PdhAddEnglishCounterW( hQuery, L"\\Processor(_Total)\\% Processor Time", 0, &hCounter );
      if ( bFallback )
         printf( "     PdhAddEnglishCounterW fallback, English path: 0x%08lx (informational: 0 on an English Windows only)\n", (unsigned long) lEnglish );
      else
         CHECK( lEnglish == 0 && hCounter != NULL, "PdhAddEnglishCounterW English \\Processor(_Total)\\%% Processor Time -> 0x%08lx", (unsigned long) lEnglish );
      wchar_t szObject[256] = { 0 }, szCounter[256] = { 0 }, szPath[600] = { 0 };
      DWORD cchObject = 256, cchCounter = 256;
      const bool bNames = pName( NULL, 238, szObject, &cchObject ) == 0 && pName( NULL, 6, szCounter, &cchCounter ) == 0;
      if ( bNames ) {
         swprintf( szPath, 599, L"\\%ls(_Total)\\%ls", szObject, szCounter );
         hCounter = (HANDLE) 1;
         const LONG lLocal = PdhAddEnglishCounterW( hQuery, szPath, 0, &hCounter );
         if ( bFallback )
            CHECK( lLocal == 0 && hCounter != NULL, "PdhAddEnglishCounterW fallback, this Windows' own names \"%ls\" -> 0x%08lx", szPath, (unsigned long) lLocal );
         else
            printf( "     PdhAddEnglishCounterW, this Windows' own names: 0x%08lx (informational)\n", (unsigned long) lLocal );
      }
      else
         CHECK( false, "PdhLookupPerfNameByIndexW 238 / 6 (Processor, %% Processor Time)" );
      hCounter = (HANDLE) 1;
      const LONG lNone = PdhAddEnglishCounterW( hQuery, L"\\NoSuchObjectCowkit(_Total)\\Nothing", 0, &hCounter );
      if ( bFallback )
         CHECK( lNone != 0 && hCounter == NULL, "PdhAddEnglishCounterW fallback, unknown object -> 0x%08lx, counter %p (want an error, NULL)", (unsigned long) lNone, (void*) hCounter );
      else
         CHECK( lNone != 0, "PdhAddEnglishCounterW unknown object -> 0x%08lx (want an error)", (unsigned long) lNone );
      if ( bFallback ) {
         const LONG lNull = PdhAddEnglishCounterW( hQuery, L"\\Processor(_Total)\\% Processor Time", 0, NULL );
         CHECK( lNull == (LONG) 0xC0000BBDL, "PdhAddEnglishCounterW fallback, no counter pointer -> 0x%08lx (want PDH_INVALID_ARGUMENT 0xc0000bbd)", (unsigned long) lNull );
      }
      pClose( hQuery );
   }
   // ---- (0.37.35.01) InitOnceBeginInitialize / InitOnceComplete: the same answers both ways
   {
      INIT_ONCE io = INIT_ONCE_STATIC_INIT;
      BOOL bPending = 7;
      const BOOL bCheck1 = InitOnceBeginInitialize( &io, INIT_ONCE_CHECK_ONLY, &bPending, NULL );
      printf( "     InitOnceBeginInitialize CHECK_ONLY before: error %lu (informational)\n", (unsigned long) GetLastError() );
      CHECK( !bCheck1, "InitOnceBeginInitialize CHECK_ONLY before the init -> FALSE" );
      bPending = FALSE;
      const BOOL bBegin1 = InitOnceBeginInitialize( &io, 0, &bPending, NULL );
      CHECK( bBegin1 && bPending, "InitOnceBeginInitialize first -> %d, pending %d (want 1, 1)", (int) bBegin1, (int) bPending );
      const BOOL bFailed = InitOnceComplete( &io, INIT_ONCE_INIT_FAILED, NULL );
      bPending = FALSE;
      const BOOL bBegin2 = InitOnceBeginInitialize( &io, 0, &bPending, NULL );
      CHECK( bFailed && bBegin2 && bPending, "InitOnceComplete INIT_FAILED -> %d, then Begin -> %d, pending %d again (want 1, 1, 1)",
             (int) bFailed, (int) bBegin2, (int) bPending );
      const BOOL bDone = InitOnceComplete( &io, 0, NULL );
      bPending = TRUE;
      const BOOL bBegin3 = InitOnceBeginInitialize( &io, 0, &bPending, NULL );
      CHECK( bDone && bBegin3 && !bPending, "InitOnceComplete -> %d, then Begin -> %d, pending %d (want 1, 1, 0)",
             (int) bDone, (int) bBegin3, (int) bPending );
      bPending = TRUE;
      const BOOL bCheck2 = InitOnceBeginInitialize( &io, INIT_ONCE_CHECK_ONLY, &bPending, NULL );
      CHECK( bCheck2 && !bPending, "InitOnceBeginInitialize CHECK_ONLY after -> %d, pending %d (want 1, 0)", (int) bCheck2, (int) bPending );
      HANDLE ahThreads[4];
      for( int i = 0; i < 4; ++i )
         ahThreads[i] = CreateThread( NULL, 0, initOnceRaceThread, NULL, 0, NULL );
      WaitForMultipleObjects( 4, ahThreads, TRUE, 10000 );
      for( int i = 0; i < 4; ++i )
         CloseHandle( ahThreads[i] );
      CHECK( nInitOnceRuns == 1 && nInitOnceBad == 0, "InitOnceBeginInitialize, 4 threads: the init ran %ld time(s), %ld bad answers (want 1, 0)",
             (long) nInitOnceRuns, (long) nInitOnceBad );
   }

   // ---- (0.37.35.54) Media Foundation: cowkit's say E_NOTIMPL and clear the out pointers;
   // Windows' own are only called and printed (what they answer without MFStartup is theirs)
   {
      void* pAttributes = (void*) 1;
      const HRESULT hrAttributes = MFCreateAttributes( &pAttributes, 1 );
      LONG nStride = 99;
      const HRESULT hrStride = MFGetStrideForBitmapInfoHeader( 22 /* D3DFMT_X8R8G8B8 */, 640, &nStride );
      if ( bFallback ) {
         void* pSource = (void*) 1;
         const HRESULT hrSource = MFCreateDeviceSource( NULL, &pSource );
         void* pReader = (void*) 1;
         const HRESULT hrReader = MFCreateSourceReaderFromMediaSource( NULL, NULL, &pReader );
         CHECK( hrAttributes == E_NOTIMPL && pAttributes == NULL && hrStride == E_NOTIMPL && nStride == 0,
                "MFCreateAttributes / MFGetStrideForBitmapInfoHeader fallback 0x%08lx 0x%08lx, %p, stride %ld (want 0x80004001 twice, NULL, 0)",
                (unsigned long) hrAttributes, (unsigned long) hrStride, pAttributes, (long) nStride );
         CHECK( hrSource == E_NOTIMPL && pSource == NULL && hrReader == E_NOTIMPL && pReader == NULL,
                "MFCreateDeviceSource / MFCreateSourceReaderFromMediaSource fallback 0x%08lx 0x%08lx, %p %p (want 0x80004001 twice, NULL NULL)",
                (unsigned long) hrSource, (unsigned long) hrReader, pSource, pReader );
      }
      else {
         printf( "     MFCreateAttributes 0x%08lx, %s; MFGetStrideForBitmapInfoHeader X8R8G8B8 640 -> 0x%08lx, stride %ld (informational)\n",
                 (unsigned long) hrAttributes, pAttributes ? "an object" : "NULL", (unsigned long) hrStride, (long) nStride );
         if ( SUCCEEDED( hrAttributes ) && pAttributes )
            ( (IUnknown*) pAttributes )->Release();
      }
   }

   // ---- (0.37.35.53) BCryptGenRandom with the system's preferred generator: random bytes both ways;
   // with a (bogus) algorithm handle the fallback says STATUS_INVALID_HANDLE
   {
      UCHAR abRandom1[32] = { 0 };
      UCHAR abRandom2[32] = { 0 };
      const NTSTATUS st1 = BCryptGenRandom( NULL, abRandom1, 32, BCRYPT_USE_SYSTEM_PREFERRED_RNG );
      const NTSTATUS st2 = BCryptGenRandom( NULL, abRandom2, 32, BCRYPT_USE_SYSTEM_PREFERRED_RNG );
      int nZero = 0;
      for( int i = 0; i < 32; ++i )
         nZero += abRandom1[i] == 0;
      CHECK( st1 == 0 && st2 == 0 && memcmp( abRandom1, abRandom2, 32 ) != 0 && nZero < 8,
             "BCryptGenRandom SYSTEM_PREFERRED_RNG -> 0x%08lx 0x%08lx, two different 32-byte results, %d zero bytes",
             (unsigned long) st1, (unsigned long) st2, nZero );
      if ( bFallback ) {
         const NTSTATUS stBad = BCryptGenRandom( (BCRYPT_ALG_HANDLE) 1, abRandom1, 32, 0 );
         CHECK( stBad == (NTSTATUS) 0xC0000008L, "BCryptGenRandom fallback with a handle -> 0x%08lx (want 0xc0000008)", (unsigned long) stBad );
      }
   }

   // ---- (0.37.35.52) SetThreadInformation ThreadPowerThrottling: "not throttled" succeeds both
   // ways; "throttle me" (Eco) only on Windows 10's own
   {
      struct { ULONG Version, ControlMask, StateMask; } state = { 1, 1, 0 };   // EXECUTION_SPEED, not throttled
      const BOOL bHigh = SetThreadInformation( GetCurrentThread(), (THREAD_INFORMATION_CLASS) 3, &state, sizeof( state ) );
      CHECK( bHigh, "SetThreadInformation ThreadPowerThrottling, not throttled (Qt's High) -> %d, error %lu",
             (int) bHigh, (unsigned long) ( bHigh ? 0 : GetLastError() ) );
      state.ControlMask = 0;   // Qt's Auto
      const BOOL bAuto = SetThreadInformation( GetCurrentThread(), (THREAD_INFORMATION_CLASS) 3, &state, sizeof( state ) );
      CHECK( bAuto, "SetThreadInformation ThreadPowerThrottling, no control (Qt's Auto) -> %d", (int) bAuto );
      state.ControlMask = 1; state.StateMask = 1;   // Qt's Eco
      const BOOL bEco = SetThreadInformation( GetCurrentThread(), (THREAD_INFORMATION_CLASS) 3, &state, sizeof( state ) );
      const DWORD dwEco = bEco ? 0 : GetLastError();
      if ( bFallback )
         CHECK( !bEco && dwEco == ERROR_INVALID_PARAMETER, "SetThreadInformation ThreadPowerThrottling, throttled (Eco) fallback -> %d, error %lu (want 0, 87)",
                (int) bEco, (unsigned long) dwEco );
      else
         printf( "     SetThreadInformation ThreadPowerThrottling, throttled (Eco) -> %d (informational)\n", (int) bEco );
      state.ControlMask = 0;   // back to Auto
      SetThreadInformation( GetCurrentThread(), (THREAD_INFORMATION_CLASS) 3, &state, sizeof( state ) );
   }

   // ---- (0.37.35.01) avrt.dll: Windows' own gives an MMCSS task; cowkit's says not supported
   {
      DWORD dwTask = 0;
      HANDLE hTask = AvSetMmThreadCharacteristicsA( "Pro Audio", &dwTask );
      const DWORD dwTaskError = GetLastError();
      if ( bFallback ) {
         CHECK( hTask == NULL && dwTaskError == ERROR_NOT_SUPPORTED, "AvSetMmThreadCharacteristicsA fallback -> %p, error %lu (want NULL, 50)",
                (void*) hTask, (unsigned long) dwTaskError );
         const BOOL bPriority = AvSetMmThreadPriority( hTask, 1 );
         CHECK( !bPriority && GetLastError() == ERROR_INVALID_HANDLE, "AvSetMmThreadPriority fallback -> %d (want 0, error 6)", (int) bPriority );
      }
      else {
         CHECK( hTask != NULL, "AvSetMmThreadCharacteristicsA \"Pro Audio\" -> %p, task index %lu, error %lu",
                (void*) hTask, (unsigned long) dwTask, (unsigned long) ( hTask ? 0 : dwTaskError ) );
         if ( hTask ) {
            const BOOL bPriority = AvSetMmThreadPriority( hTask, 1 );   // AVRT_PRIORITY_HIGH
            CHECK( bPriority, "AvSetMmThreadPriority HIGH -> %d", (int) bPriority );
         }
         // (the task is not reverted: AvRevertMmThreadCharacteristics is not thunked, so the test
         // would need avrt.lib for it; it ends with the process)
      }
   }

   // ---- (0.37.35.01) propsys.dll: the conversions Qt Multimedia uses, the same answers both ways
   {
      char sz[64];
      HRESULT hr;
      PROPVARIANT pv;
      memset( &pv, 0, sizeof( pv ) );
      pv.vt = VT_LPWSTR;
      pv.pwszVal = const_cast< LPWSTR >( L"Speaker (CowKit)" );
      CHECK( propString( pv, hr, sz, sizeof( sz ) ) && hr == S_OK && strcmp( sz, "Speaker (CowKit)" ) == 0,
             "PropVariantToStringAlloc VT_LPWSTR -> 0x%08lx \"%s\"", (unsigned long) hr, sz );
      memset( &pv, 0, sizeof( pv ) );   // VT_EMPTY
      CHECK( propString( pv, hr, sz, sizeof( sz ) ) && hr == S_OK && sz[0] == '\0',
             "PropVariantToStringAlloc VT_EMPTY -> 0x%08lx \"%s\" (want 0, empty)", (unsigned long) hr, sz );
      pv.vt = VT_UI4; pv.ulVal = 42;
      CHECK( propString( pv, hr, sz, sizeof( sz ) ) && hr == S_OK && strcmp( sz, "42" ) == 0,
             "PropVariantToStringAlloc VT_UI4 42 -> 0x%08lx \"%s\"", (unsigned long) hr, sz );
      pv.vt = VT_I4; pv.lVal = -7;
      CHECK( propString( pv, hr, sz, sizeof( sz ) ) && hr == S_OK && strcmp( sz, "-7" ) == 0,
             "PropVariantToStringAlloc VT_I4 -7 -> 0x%08lx \"%s\"", (unsigned long) hr, sz );
      pv.vt = VT_BOOL; pv.boolVal = VARIANT_TRUE;
      propString( pv, hr, sz, sizeof( sz ) );
      printf( "     PropVariantToStringAlloc VT_BOOL true -> 0x%08lx \"%s\" (informational)\n", (unsigned long) hr, sz );
      GUID g = { 0x12345678, 0x9abc, 0xdef0, { 0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef } };
      memset( &pv, 0, sizeof( pv ) );
      pv.vt = VT_CLSID; pv.puuid = &g;
      CHECK( propString( pv, hr, sz, sizeof( sz ) ) && hr == S_OK && _stricmp( sz, "{12345678-9ABC-DEF0-0123-456789ABCDEF}" ) == 0,
             "PropVariantToStringAlloc VT_CLSID -> 0x%08lx \"%s\"", (unsigned long) hr, sz );

      ULONG ul = 99;
      memset( &pv, 0, sizeof( pv ) );
      pv.vt = VT_UI4; pv.ulVal = 3;
      hr = PropVariantToUInt32( pv, &ul );
      CHECK( hr == S_OK && ul == 3, "PropVariantToUInt32 VT_UI4 3 -> 0x%08lx, %lu", (unsigned long) hr, (unsigned long) ul );
      pv.vt = VT_UI8; pv.uhVal.QuadPart = 5;
      hr = PropVariantToUInt32( pv, &ul );
      CHECK( hr == S_OK && ul == 5, "PropVariantToUInt32 VT_UI8 5 -> 0x%08lx, %lu", (unsigned long) hr, (unsigned long) ul );
      pv.vt = VT_UI8; pv.uhVal.QuadPart = 0x100000000ULL;
      hr = PropVariantToUInt32( pv, &ul );
      CHECK( FAILED( hr ), "PropVariantToUInt32 VT_UI8 2^32 -> 0x%08lx (want a failure; Windows: 0x80070216)", (unsigned long) hr );
      pv.vt = VT_I4; pv.lVal = -1;
      hr = PropVariantToUInt32( pv, &ul );
      CHECK( FAILED( hr ), "PropVariantToUInt32 VT_I4 -1 -> 0x%08lx (want a failure)", (unsigned long) hr );
      pv.vt = VT_LPWSTR; pv.pwszVal = const_cast< LPWSTR >( L"1234" );
      hr = PropVariantToUInt32( pv, &ul );
      CHECK( hr == S_OK && ul == 1234, "PropVariantToUInt32 VT_LPWSTR \"1234\" -> 0x%08lx, %lu", (unsigned long) hr, (unsigned long) ul );
      memset( &pv, 0, sizeof( pv ) );
      ul = 99;
      hr = PropVariantToUInt32( pv, &ul );
      // (0.37.35.52) checked now: Windows 10 answers S_OK, 0 (mmxptest's runs, 2026-12-22)
      CHECK( hr == S_OK && ul == 0, "PropVariantToUInt32 VT_EMPTY -> 0x%08lx, %lu (want 0, 0)", (unsigned long) hr, (unsigned long) ul );

      GUID gOut;
      pv.vt = VT_CLSID; pv.puuid = &g;
      hr = PropVariantToGUID( pv, &gOut );
      CHECK( hr == S_OK && memcmp( &gOut, &g, sizeof( GUID ) ) == 0, "PropVariantToGUID VT_CLSID -> 0x%08lx", (unsigned long) hr );
      pv.vt = VT_LPWSTR; pv.pwszVal = const_cast< LPWSTR >( L"{12345678-9abc-def0-0123-456789abcdef}" );
      memset( &gOut, 0, sizeof( gOut ) );
      hr = PropVariantToGUID( pv, &gOut );
      CHECK( hr == S_OK && memcmp( &gOut, &g, sizeof( GUID ) ) == 0, "PropVariantToGUID VT_LPWSTR \"{...}\" -> 0x%08lx", (unsigned long) hr );
      pv.vt = VT_LPWSTR; pv.pwszVal = const_cast< LPWSTR >( L"Speaker" );
      hr = PropVariantToGUID( pv, &gOut );
      CHECK( FAILED( hr ), "PropVariantToGUID VT_LPWSTR \"Speaker\" -> 0x%08lx (want a failure)", (unsigned long) hr );
   }
   return nFailedWin8;
}
