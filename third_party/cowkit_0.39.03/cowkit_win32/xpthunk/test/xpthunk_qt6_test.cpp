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
// xpthunk_qt6_test.cpp (cowkit 0.16.16) -- the functions added for Qt 6
// and MSVC's runtime: locks, condition variables, one-time init,
// WaitOnAddress, the thread-pool wait, locale names, timers, file
// information, DPI.  Like xpthunk_test.cpp: run it as is (Windows' own
// functions) and with COWKIT_XPTHUNK_FALLBACK=1 (cowkit's, as on XP); both
// runs should end with "all ok".
//   MinGW:  i686-w64-mingw32-g++ -O2 -std=gnu++11 -Wall -Wextra xpthunk_qt6_test.cpp xpthunk_qt6_test_win8.cpp ../i686/xpthunk.o -lole32 -o xpthunk_qt6_test.exe
//           (-lole32: [patched] CowKit 0.37.40.00 -- xpthunk_qt6_test_win8.cpp calls CoTaskMemFree since 0.37.35.01, and without it the line did not link)
//           (0.23.7: with xpthunk_qt6_test_win8.cpp)
//   MSVC:   see ../msvc/build_msvc.bat (links xpthunk_msvc_<arch>.lib with /WHOLEARCHIVE)
#define _WIN32_WINNT 0x0601
#ifndef NOMINMAX   // (CowKit 0.37.0: windows.h's min / max macros kept out, as in the rest of CowKit)
#define NOMINMAX
#endif
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

// Windows 8 / 10 functions the Windows 7 headers do not declare
extern "C" {
#ifndef _MSC_VER
// (CowKit 0.23.1: the Windows SDK declares these three whatever _WIN32_WINNT says, without
// dllimport -- they come from synchronization.lib -- so MSVC stopped with C2375 "different
// linkage"; found by Forrest Cowcat's first real build_msvc.bat run.  MinGW's headers declare
// them only for Windows 8 and later.)
__declspec(dllimport) BOOL WINAPI WaitOnAddress( volatile VOID*, PVOID, SIZE_T, DWORD );
__declspec(dllimport) VOID WINAPI WakeByAddressSingle( PVOID );
__declspec(dllimport) VOID WINAPI WakeByAddressAll( PVOID );
#endif
__declspec(dllimport) UINT WINAPI GetDpiForSystem( void );
__declspec(dllimport) UINT WINAPI GetDpiForWindow( HWND );
__declspec(dllimport) int WINAPI GetSystemMetricsForDpi( int, UINT );
__declspec(dllimport) HRESULT WINAPI SetThreadDescription( HANDLE, PCWSTR );
__declspec(dllimport) VOID WINAPI GetSystemTimePreciseAsFileTime( LPFILETIME );
__declspec(dllimport) HRESULT WINAPI D3D12SerializeVersionedRootSignature( const void*, void**, void** );   // (0.23.5; d3d12.h not included)
}

// xpthunk_qt6_test_win8.cpp (cowkit 0.23.7): the Windows 8 / Direct3D 12 functions
int xpthunkWin8Checks( bool bFallback );

static int nFailed = 0;
// (CowKit 0.23.4: cond is evaluated once.  It was evaluated twice -- once for "ok" / "FAIL", once for
// the count -- so "FlsFree( dwFls )" freed the slot, then failed on the freed slot: the line said ok
// but the count went up; found from Forrest Cowcat's Windows runs, "1 FAILED" with no FAIL line.)
#define CHECK( cond, ... ) do { const bool bCheckOk = ( cond ); printf( "%-4s ", bCheckOk ? "ok" : "FAIL" ); printf( __VA_ARGS__ ); printf( "\n" ); if ( !bCheckOk ) ++nFailed; } while( 0 )

// ---- locks and condition variables: a producer and a consumer
static SRWLOCK lock = SRWLOCK_INIT;
static CONDITION_VARIABLE cv = CONDITION_VARIABLE_INIT;
static volatile LONG nItems = 0, nTaken = 0;
static const LONG nTotal = 200;

static DWORD WINAPI consumer( LPVOID ) {
   for( LONG n = 0; n < nTotal; ++n ) {
      AcquireSRWLockExclusive( &lock );
      while( nItems == 0 )
         SleepConditionVariableSRW( &cv, &lock, INFINITE, 0 );
      --nItems;
      ++nTaken;
      ReleaseSRWLockExclusive( &lock );
   }
   return 0;
}

static volatile LONG nCounter = 0;
static DWORD WINAPI adder( LPVOID ) {
   for( int n = 0; n < 2000; ++n ) {
      AcquireSRWLockExclusive( &lock );
      const LONG nOld = nCounter;
      if ( ( n & 63 ) == 0 ) Sleep( 0 );
      nCounter = nOld + 1;
      ReleaseSRWLockExclusive( &lock );
   }
   return 0;
}

static BOOL CALLBACK initOnce( PINIT_ONCE, PVOID pv, PVOID* ) {
   ++*static_cast< int* >( pv );
   return TRUE;
}

static volatile LONG nWaitFired = 0, nWaitResult = -1;
// (CowKit 0.37.35.55) the thread-pool work objects
static volatile LONG nWorkRan = 0, nWorkOnOtherThread = 0;
static DWORD dwWorkMainThread = 0;
static VOID CALLBACK workRan( PTP_CALLBACK_INSTANCE pci, PVOID pv, PTP_WORK ) {
   // one more count on this exe, handed to the pool to give back: what MSVC's std::async does
   HMODULE hmodSelf = NULL;
   if ( GetModuleHandleExW( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCWSTR) (void*) &nWorkRan, &hmodSelf ) && hmodSelf )
      FreeLibraryWhenCallbackReturns( pci, hmodSelf );
   if ( pv )
      WaitForSingleObject( (HANDLE) pv, 5000 );   // the slow one: until it is let go
   if ( GetCurrentThreadId() != dwWorkMainThread )
      InterlockedIncrement( &nWorkOnOtherThread );
   InterlockedIncrement( &nWorkRan );
}
static bool workWaitFor( LONG nWanted ) {
   for ( int i = 0; i < 500 && nWorkRan < nWanted; ++i )
      Sleep( 10 );
   return nWorkRan == nWanted;
}
static VOID CALLBACK waitFired( PTP_CALLBACK_INSTANCE, PVOID pv, PTP_WAIT, TP_WAIT_RESULT result ) {
   nWaitResult = (LONG) result;
   InterlockedIncrement( &nWaitFired );
   SetEvent( (HANDLE) pv );
}

static volatile LONG nAddressValue = 0;
static DWORD WINAPI changeLater( LPVOID ) {
   Sleep( 50 );
   InterlockedExchange( &nAddressValue, 1 );
   WakeByAddressAll( (PVOID) &nAddressValue );
   return 0;
}

int main() {
   char szMode[8] = { 0 };
   GetEnvironmentVariableA( "COWKIT_XPTHUNK_FALLBACK", szMode, 8 );
   printf( "mode: %s\n", szMode[0] == '1' ? "cowkit's fallbacks (COWKIT_XPTHUNK_FALLBACK=1)" : "Windows' own functions where there are any" );

   // SRW lock: 4 threads x 2000 increments, read-modify-write inside the lock
   HANDLE ah[4];
   for( int i = 0; i < 4; ++i ) ah[i] = CreateThread( NULL, 0, adder, NULL, 0, NULL );
   WaitForMultipleObjects( 4, ah, TRUE, 60000 );
   for( int i = 0; i < 4; ++i ) CloseHandle( ah[i] );
   CHECK( nCounter == 8000, "SRW lock exclusive: counter %ld (8000)", (long) nCounter );

   // shared holders together, exclusive try fails while they hold it
   AcquireSRWLockShared( &lock );
   const BOOLEAN bShared2 = TryAcquireSRWLockShared( &lock );
   const BOOLEAN bExclWhileShared = TryAcquireSRWLockExclusive( &lock );
   if ( bShared2 ) ReleaseSRWLockShared( &lock );
   ReleaseSRWLockShared( &lock );
   const BOOLEAN bExcl = TryAcquireSRWLockExclusive( &lock );
   if ( bExcl ) ReleaseSRWLockExclusive( &lock );
   CHECK( !bExclWhileShared && bExcl, "SRW try: exclusive refused while shared (%d), taken when free (%d); second shared %d (Windows 7+: 1)",
          (int) bExclWhileShared, (int) bExcl, (int) bShared2 );

   // condition variable: producer / consumer, 200 items
   HANDLE hConsumer = CreateThread( NULL, 0, consumer, NULL, 0, NULL );
   for( LONG n = 0; n < nTotal; ++n ) {
      AcquireSRWLockExclusive( &lock );
      ++nItems;
      WakeConditionVariable( &cv );
      ReleaseSRWLockExclusive( &lock );
      if ( ( n & 15 ) == 0 ) Sleep( 1 );
   }
   AcquireSRWLockExclusive( &lock );
   WakeAllConditionVariable( &cv );   // nobody may be waiting: must just return
   ReleaseSRWLockExclusive( &lock );
   const DWORD dwConsumer = WaitForSingleObject( hConsumer, 60000 );
   CloseHandle( hConsumer );
   CHECK( dwConsumer == WAIT_OBJECT_0 && nTaken == nTotal, "condition variable: consumer took %ld of %ld", (long) nTaken, (long) nTotal );

   // timed wait with nobody waking: FALSE, ERROR_TIMEOUT, about 100 ms
   AcquireSRWLockExclusive( &lock );
   const DWORD dwStart = GetTickCount();
   const BOOL bTimed = SleepConditionVariableSRW( &cv, &lock, 100, 0 );
   const DWORD dwError = GetLastError(), dwTook = GetTickCount() - dwStart;
   ReleaseSRWLockExclusive( &lock );
   CHECK( !bTimed && dwError == ERROR_TIMEOUT && dwTook >= 90 && dwTook < 2000,
          "condition variable timeout: %d, error %lu, %lu ms", (int) bTimed, (unsigned long) dwError, (unsigned long) dwTook );

   // condition variable with a critical section
   CRITICAL_SECTION cs;
   const BOOL bCsEx = InitializeCriticalSectionEx( &cs, 4000, 0 );
   EnterCriticalSection( &cs );
   const BOOL bCsTimed = SleepConditionVariableCS( &cv, &cs, 20 );
   LeaveCriticalSection( &cs );
   DeleteCriticalSection( &cs );
   CHECK( bCsEx && !bCsTimed, "InitializeCriticalSectionEx %d, SleepConditionVariableCS timeout %d", (int) bCsEx, (int) bCsTimed );

   // one-time initialisation runs once
   static INIT_ONCE once = INIT_ONCE_STATIC_INIT;
   int nRuns = 0;
   const BOOL bOnce1 = InitOnceExecuteOnce( &once, initOnce, &nRuns, NULL );
   const BOOL bOnce2 = InitOnceExecuteOnce( &once, initOnce, &nRuns, NULL );
   CHECK( bOnce1 && bOnce2 && nRuns == 1, "InitOnceExecuteOnce ran %d time(s)", nRuns );

   // WaitOnAddress: returns at once when the value differs, waits until changed, times out
   LONG nCompare = 5;
   const BOOL bDiffers = WaitOnAddress( &nAddressValue, &nCompare, sizeof( LONG ), 0 );
   nCompare = 0;
   const BOOL bShort = WaitOnAddress( &nAddressValue, &nCompare, sizeof( LONG ), 30 );
   const DWORD dwShortError = GetLastError();
   HANDLE hChanger = CreateThread( NULL, 0, changeLater, NULL, 0, NULL );
   BOOL bChanged = TRUE;
   while( nAddressValue == 0 && bChanged )
      bChanged = WaitOnAddress( &nAddressValue, &nCompare, sizeof( LONG ), 5000 );
   WaitForSingleObject( hChanger, 5000 ); CloseHandle( hChanger );
   CHECK( bDiffers && !bShort && dwShortError == ERROR_TIMEOUT && nAddressValue == 1,
          "WaitOnAddress: differs %d, timeout %d (error %lu), woken with value %ld",
          (int) bDiffers, (int) bShort, (unsigned long) dwShortError, (long) nAddressValue );

   // fiber-local storage
   const DWORD dwFls = FlsAlloc( NULL );
   const BOOL bFlsSet = FlsSetValue( dwFls, (PVOID) 0x1234 );
   const PVOID pFls = FlsGetValue( dwFls );
   CHECK( dwFls != FLS_OUT_OF_INDEXES && bFlsSet && pFls == (PVOID) 0x1234 && FlsFree( dwFls ), "FlsAlloc / Set / Get / Free" );

   // the thread-pool wait: fires when the event is set, then not again after being stopped
   HANDLE hDone = CreateEventW( NULL, FALSE, FALSE, NULL );
   HANDLE hSignal = CreateEventW( NULL, FALSE, FALSE, NULL );
   PTP_WAIT pWait = CreateThreadpoolWait( waitFired, hDone, NULL );
   SetThreadpoolWait( pWait, hSignal, NULL );
   SetEvent( hSignal );
   const DWORD dwFired = WaitForSingleObject( hDone, 5000 );
   SetThreadpoolWait( pWait, NULL, NULL );
   WaitForThreadpoolWaitCallbacks( pWait, TRUE );
   SetEvent( hSignal );
   Sleep( 100 );
   CHECK( pWait && dwFired == WAIT_OBJECT_0 && nWaitFired == 1 && nWaitResult == WAIT_OBJECT_0,
          "thread-pool wait: fired %ld time(s), result %ld", (long) nWaitFired, (long) nWaitResult );
   // a timeout of 50 ms (relative) on an event nobody sets.  (CowKit 0.23.3: the SetEvent above,
   // made while no wait was set, left the auto-reset event signalled, so the next wait fired at once
   // with WAIT_OBJECT_0 -- on Windows and with cowkit's fallback alike; found by Forrest Cowcat's
   // first run on Windows)
   ResetEvent( hSignal );
   FILETIME ft; ULARGE_INTEGER rel; rel.QuadPart = (ULONGLONG) -500000LL;
   ft.dwLowDateTime = rel.LowPart; ft.dwHighDateTime = rel.HighPart;
   SetThreadpoolWait( pWait, hSignal, &ft );
   const DWORD dwTimedOut = WaitForSingleObject( hDone, 5000 );
   WaitForThreadpoolWaitCallbacks( pWait, TRUE );
   CloseThreadpoolWait( pWait );
   CHECK( dwTimedOut == WAIT_OBJECT_0 && nWaitResult == WAIT_TIMEOUT, "thread-pool wait timeout: result %ld", (long) nWaitResult );
   CloseHandle( hDone ); CloseHandle( hSignal );

   // (CowKit 0.37.35.55) the thread-pool work: submitted three times it runs three times, on
   // another thread; closed while its callback still runs, the callback finishes all the same
   dwWorkMainThread = GetCurrentThreadId();
   PTP_WORK pWork = CreateThreadpoolWork( workRan, NULL, NULL );
   if ( pWork ) {
      SubmitThreadpoolWork( pWork ); SubmitThreadpoolWork( pWork ); SubmitThreadpoolWork( pWork );
   }
   const bool bWorkThree = pWork && workWaitFor( 3 );
   if ( pWork )
      CloseThreadpoolWork( pWork );
   CHECK( bWorkThree && nWorkOnOtherThread == 3, "thread-pool work: ran %ld time(s) of 3, %ld on another thread", (long) nWorkRan, (long) nWorkOnOtherThread );
   HANDLE hWorkGo = CreateEventW( NULL, TRUE, FALSE, NULL );
   PTP_WORK pSlowWork = CreateThreadpoolWork( workRan, hWorkGo, NULL );
   if ( pSlowWork ) {
      SubmitThreadpoolWork( pSlowWork );
      Sleep( 50 );
      CloseThreadpoolWork( pSlowWork );   // its callback is waiting for hWorkGo
   }
   const LONG nWorkBeforeGo = nWorkRan;
   SetEvent( hWorkGo );
   const bool bWorkSlow = pSlowWork && workWaitFor( 4 );
   CHECK( bWorkSlow && nWorkBeforeGo == 3, "thread-pool work closed while running: %ld before it was let go (want 3), %ld after (want 4)", (long) nWorkBeforeGo, (long) nWorkRan );
   Sleep( 20 );   // lets the slow callback return before its event goes
   CloseHandle( hWorkGo );

   // locale names
   wchar_t szName[LOCALE_NAME_MAX_LENGTH] = { 0 };
   const int nName = GetUserDefaultLocaleName( szName, LOCALE_NAME_MAX_LENGTH );
   const LCID lcidUs = LocaleNameToLCID( L"en-US", 0 );
   const LCID lcidNone = LocaleNameToLCID( L"xx-NOPE", 0 );
   wchar_t szUpper[16] = { 0 };
   const int nMapped = LCMapStringEx( L"en-US", LCMAP_UPPERCASE, L"abc", -1, szUpper, 16, NULL, NULL, 0 );
   CHECK( nName > 1 && wcschr( szName, L'-' ), "GetUserDefaultLocaleName \"%ls\"", szName );
   // (CowKit 0.23.3: an unknown name gives 0 on Vista / 7 and LOCALE_CUSTOM_UNSPECIFIED (0x1000)
   // on Windows 10; cowkit's fallback gives 0, as Vista; found by Forrest Cowcat's first run on Windows)
   CHECK( lcidUs == 0x0409 && ( lcidNone == 0 || lcidNone == 0x1000 ), "LocaleNameToLCID en-US 0x%04lx, xx-NOPE 0x%04lx (0 or 0x1000)", (unsigned long) lcidUs, (unsigned long) lcidNone );
   CHECK( nMapped == 4 && wcscmp( szUpper, L"ABC" ) == 0, "LCMapStringEx upper \"%ls\"", szUpper );

   // processors, timers, clocks, thread names
   SYSTEM_INFO si; GetSystemInfo( &si );
   CHECK( GetActiveProcessorCount( ALL_PROCESSOR_GROUPS ) >= 1, "GetActiveProcessorCount %lu (GetSystemInfo %lu)",
          (unsigned long) GetActiveProcessorCount( ALL_PROCESSOR_GROUPS ), (unsigned long) si.dwNumberOfProcessors );
   HANDLE hTimer = CreateWaitableTimerExW( NULL, NULL, CREATE_WAITABLE_TIMER_MANUAL_RESET, TIMER_ALL_ACCESS );
   LARGE_INTEGER due; due.QuadPart = -200000LL;   // 20 ms
   const BOOL bSet = hTimer && SetWaitableTimerEx( hTimer, &due, 0, NULL, NULL, NULL, 0 );
   const DWORD dwTimer = hTimer ? WaitForSingleObject( hTimer, 2000 ) : WAIT_FAILED;
   if ( hTimer ) CloseHandle( hTimer );
   CHECK( bSet && dwTimer == WAIT_OBJECT_0, "CreateWaitableTimerExW / SetWaitableTimerEx fire" );
   FILETIME ftPrecise, ftPlain;
   GetSystemTimeAsFileTime( &ftPlain );
   GetSystemTimePreciseAsFileTime( &ftPrecise );
   ULARGE_INTEGER a, b; a.LowPart = ftPlain.dwLowDateTime; a.HighPart = ftPlain.dwHighDateTime;
   b.LowPart = ftPrecise.dwLowDateTime; b.HighPart = ftPrecise.dwHighDateTime;
   CHECK( b.QuadPart + 10000000ULL > a.QuadPart && b.QuadPart < a.QuadPart + 10000000ULL, "GetSystemTimePreciseAsFileTime within a second of GetSystemTimeAsFileTime" );
   const HRESULT hrName = SetThreadDescription( GetCurrentThread(), L"cowkit test" );
   printf( "     SetThreadDescription 0x%08lx (informational: S_OK on Windows 10, E_NOTIMPL before)\n", (unsigned long) hrName );

   // SetFileInformationByHandle: rename a temporary file, then delete it on close
   wchar_t szTemp[MAX_PATH], szFrom[MAX_PATH], szTo[MAX_PATH];
   GetTempPathW( MAX_PATH, szTemp );
   wsprintfW( szFrom, L"%scowkit_xpthunk_%lu.a", szTemp, (unsigned long) GetCurrentProcessId() );
   wsprintfW( szTo, L"%scowkit_xpthunk_%lu.b", szTemp, (unsigned long) GetCurrentProcessId() );
   DeleteFileW( szTo );
   HANDLE hFile = CreateFileW( szFrom, GENERIC_READ | GENERIC_WRITE | DELETE, 0, NULL, CREATE_ALWAYS, 0, NULL );
   union { FILE_RENAME_INFO info; BYTE ab[sizeof( FILE_RENAME_INFO ) + MAX_PATH * sizeof( wchar_t )]; } rename;
   memset( &rename, 0, sizeof( rename ) );
   rename.info.ReplaceIfExists = TRUE;
   rename.info.FileNameLength = (DWORD) ( wcslen( szTo ) * sizeof( wchar_t ) );
   memcpy( rename.info.FileName, szTo, rename.info.FileNameLength + sizeof( wchar_t ) );
   const BOOL bRenamed = SetFileInformationByHandle( hFile, FileRenameInfo, &rename, sizeof( rename ) );
   const DWORD dwRenameError = bRenamed ? 0 : GetLastError();
   // (CowKit 0.23.3: looked up before the delete is set: a file waiting to be deleted can no longer
   // be looked up by name; found by Forrest Cowcat's first run on Windows)
   const BOOL bExistedAsTo = GetFileAttributesW( szTo ) != INVALID_FILE_ATTRIBUTES
                             && GetFileAttributesW( szFrom ) == INVALID_FILE_ATTRIBUTES;
   FILE_DISPOSITION_INFO dispose; dispose.DeleteFile = TRUE;
   const BOOL bDispose = SetFileInformationByHandle( hFile, FileDispositionInfo, &dispose, sizeof( dispose ) );
   CloseHandle( hFile );
   const BOOL bGone = GetFileAttributesW( szTo ) == INVALID_FILE_ATTRIBUTES && GetFileAttributesW( szFrom ) == INVALID_FILE_ATTRIBUTES;
   CHECK( bRenamed && bDispose && bExistedAsTo && bGone, "SetFileInformationByHandle rename %d (error %lu), new name there %d, delete on close %d, gone %d",
          (int) bRenamed, (unsigned long) dwRenameError, (int) bExistedAsTo, (int) bDispose, (int) bGone );
   DeleteFileW( szFrom ); DeleteFileW( szTo );

   // DPI
   const UINT uSystem = GetDpiForSystem();
   const UINT uWindow = GetDpiForWindow( GetDesktopWindow() );
   CHECK( uSystem >= 72 && uWindow >= 72, "GetDpiForSystem %u, GetDpiForWindow(desktop) %u", uSystem, uWindow );
   CHECK( GetSystemMetricsForDpi( SM_CXSCREEN, uSystem ) > 0, "GetSystemMetricsForDpi SM_CXSCREEN %d", GetSystemMetricsForDpi( SM_CXSCREEN, uSystem ) );

   // D3D12SerializeVersionedRootSignature (0.23.5): only cowkit's fallback is called (Windows' own one
   // is not given a NULL description); it must fail and leave both blobs NULL
   if ( szMode[0] == '1' ) {
      void* pBlob = (void*) 1; void* pError = (void*) 1;
      const HRESULT hrD3d12 = D3D12SerializeVersionedRootSignature( NULL, &pBlob, &pError );
      CHECK( FAILED( hrD3d12 ) && !pBlob && !pError, "D3D12SerializeVersionedRootSignature fallback 0x%08lx, blobs %p %p",
             (unsigned long) hrD3d12, pBlob, pError );
   }
   else
      printf( "     D3D12SerializeVersionedRootSignature: Windows' own, not called (informational)\n" );

   // CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface (0.23.7): xpthunk_qt6_test_win8.cpp
   nFailed += xpthunkWin8Checks( szMode[0] == '1' );

   printf( nFailed ? "%d FAILED\n" : "all ok\n", nFailed );
   return nFailed;
}
