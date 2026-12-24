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
// xpthunk_threadpool.cpp -- the thread-pool wait objects of Vista
// (CreateThreadpoolWait and the three that go with it), on XP's
// RegisterWaitForSingleObject.  Qt 6 uses them to be told when a handle is
// signalled (QWinEventNotifier: processes ending, and the like).
//
// What differs from Windows: the callback gets NULL for its
// PTP_CALLBACK_INSTANCE (so the Callback*WhenCallbackReturns functions
// cannot be used with it, and Qt does not), and the small wait object is
// not freed by CloseThreadpoolWait (a callback might still be running; a
// few dozen bytes per object, which programs make few of).
//
// (CowKit 0.37.35.55) and the thread-pool work objects (CreateThreadpoolWork,
// SubmitThreadpoolWork, CloseThreadpoolWork) with FreeLibraryWhenCallbackReturns,
// on XP's QueueUserWorkItem: at the end of this file.

#include "xpthunk.h"

static const wchar_t szKernel32[] = L"kernel32.dll";

namespace {
struct xpthunkTpWait {
   PTP_WAIT_CALLBACK pfnCallback;
   PVOID pvContext;
   CRITICAL_SECTION cs;
   HANDLE hRegistered;        // the current RegisterWaitForSingleObject, or NULL
   volatile LONG nRunning;    // callbacks running now
};
}

static void CALLBACK xpthunkTpWaitFired( PVOID pvWait, BOOLEAN bTimedOut ) {
   xpthunkTpWait* pWait = static_cast< xpthunkTpWait* >( pvWait );
   InterlockedIncrement( &pWait->nRunning );
   pWait->pfnCallback( NULL, pWait->pvContext,
                       reinterpret_cast< PTP_WAIT >( pWait ),
                       bTimedOut ? WAIT_TIMEOUT : WAIT_OBJECT_0 );
   InterlockedDecrement( &pWait->nRunning );
}

// the registration of pWait ends (without waiting for its callback: this
// may be called from inside it); call with pWait->cs held
static void xpthunkTpWaitUnregister( xpthunkTpWait* pWait ) {
   if ( pWait->hRegistered ) {
      UnregisterWaitEx( pWait->hRegistered, NULL );
      pWait->hRegistered = NULL;
   }
}

XPTHUNK( szKernel32, PTP_WAIT, CreateThreadpoolWait, 12,
         ( PTP_WAIT_CALLBACK pfnwa, PVOID pv, PTP_CALLBACK_ENVIRON pcbe ),
         ( pfnwa, pv, pcbe ) ) {
   (void) pcbe;   // the environment (pool, priority): XP's pool only
   xpthunkTpWait* pWait = static_cast< xpthunkTpWait* >(
      HeapAlloc( GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof( xpthunkTpWait ) ) );
   if ( !pWait ) {
      SetLastError( ERROR_NOT_ENOUGH_MEMORY );
      return NULL;
   }
   pWait->pfnCallback = pfnwa;
   pWait->pvContext = pv;
   InitializeCriticalSection( &pWait->cs );
   return reinterpret_cast< PTP_WAIT >( pWait );
}

// SetThreadpoolWait: h NULL stops waiting; pftTimeout NULL = no time
// limit, negative = relative (100 ns units), 0 = check only, positive =
// an absolute FILETIME
XPTHUNK( szKernel32, VOID, SetThreadpoolWait, 12,
         ( PTP_WAIT pwa, HANDLE h, PFILETIME pftTimeout ),
         ( pwa, h, pftTimeout ) ) {
   xpthunkTpWait* pWait = reinterpret_cast< xpthunkTpWait* >( pwa );
   DWORD dwMilliseconds = INFINITE;
   if ( pftTimeout ) {
      LONGLONG llTimeout =
         (LONGLONG) ( ( (ULONGLONG) pftTimeout->dwHighDateTime << 32 ) |
                      pftTimeout->dwLowDateTime );
      if ( llTimeout > 0 ) {
         FILETIME ftNow;
         GetSystemTimeAsFileTime( &ftNow );
         const LONGLONG llNow =
            (LONGLONG) ( ( (ULONGLONG) ftNow.dwHighDateTime << 32 ) |
                         ftNow.dwLowDateTime );
         llTimeout = llTimeout > llNow ? -( llTimeout - llNow ) : 0;
      }
      const LONGLONG llMilliseconds = -llTimeout / 10000;
      dwMilliseconds = llMilliseconds >= (LONGLONG) INFINITE
                          ? INFINITE - 1 : (DWORD) llMilliseconds;
   }
   EnterCriticalSection( &pWait->cs );
   xpthunkTpWaitUnregister( pWait );
   if ( h &&
        !RegisterWaitForSingleObject( &pWait->hRegistered, h,
                                      xpthunkTpWaitFired, pWait,
                                      dwMilliseconds, WT_EXECUTEONLYONCE ) )
      pWait->hRegistered = NULL;
   LeaveCriticalSection( &pWait->cs );
}

// WaitForThreadpoolWaitCallbacks: waits until no callback of pwa runs;
// with fCancelPendingCallbacks the wait is also stopped first.  Not to be
// called from the callback itself (Windows says the same).
XPTHUNK( szKernel32, VOID, WaitForThreadpoolWaitCallbacks, 8,
         ( PTP_WAIT pwa, BOOL fCancelPendingCallbacks ),
         ( pwa, fCancelPendingCallbacks ) ) {
   xpthunkTpWait* pWait = reinterpret_cast< xpthunkTpWait* >( pwa );
   if ( fCancelPendingCallbacks ) {
      EnterCriticalSection( &pWait->cs );
      HANDLE hRegistered = pWait->hRegistered;
      pWait->hRegistered = NULL;
      LeaveCriticalSection( &pWait->cs );
      if ( hRegistered )
         UnregisterWaitEx( hRegistered, INVALID_HANDLE_VALUE );   // waits for its callback
   }
   while( pWait->nRunning > 0 )
      Sleep( 1 );
}

XPTHUNK( szKernel32, VOID, CloseThreadpoolWait, 4,
         ( PTP_WAIT pwa ), ( pwa ) ) {
   xpthunkTpWait* pWait = reinterpret_cast< xpthunkTpWait* >( pwa );
   EnterCriticalSection( &pWait->cs );
   xpthunkTpWaitUnregister( pWait );
   LeaveCriticalSection( &pWait->cs );
   // not freed: see the top of this file
}

// ---- (CowKit 0.37.35.55, requested by Forrest Cowcat) the thread-pool work
// objects of Vista, on XP's QueueUserWorkItem.  MSVC's C++ library runs
// std::async( std::launch::async, ... ) on CreateThreadpoolWork /
// SubmitThreadpoolWork / CloseThreadpoolWork and calls
// FreeLibraryWhenCallbackReturns in the callback; Qt Multimedia's FFmpeg plugin
// lists FFmpeg's codecs with std::async (qffmpegcodecstorage.cpp), so a program
// with that plugin imports the four from kernel32 and does not start on XP
// (found in the import table of mm4test's XP build, Forrest Cowcat, 2026-12-22).
//
// What differs from Windows: the environment (pool, priority, cleanup group)
// is not used, XP has one pool; the callback's PTP_CALLBACK_INSTANCE is
// cowkit's own small structure, good for FreeLibraryWhenCallbackReturns and
// nothing else.  As on Windows the work object is freed when it has been closed
// and its last submitted callback has returned, and a callback always runs on
// a thread other than the one that submitted it.
namespace {
const DWORD xpthunkTpInstanceMagic = 0x49547078;   // "xpTI"
struct xpthunkTpInstance {
   DWORD dwMagic;
   HMODULE hmodFreeOnReturn;
};
struct xpthunkTpWork {
   PTP_WORK_CALLBACK pfnCallback;
   PVOID pvContext;
   // 1 for the object until CloseThreadpoolWork, + 1 for each submitted
   // callback that has not returned yet
   volatile LONG nRefs;
};
}

static void xpthunkTpWorkRelease( xpthunkTpWork* pWork ) {
   if ( InterlockedDecrement( &pWork->nRefs ) == 0 )
      HeapFree( GetProcessHeap(), 0, pWork );
}

static DWORD WINAPI xpthunkTpWorkRun( LPVOID pvWork ) {
   xpthunkTpWork* pWork = static_cast< xpthunkTpWork* >( pvWork );
   xpthunkTpInstance instance = { xpthunkTpInstanceMagic, NULL };
   pWork->pfnCallback( reinterpret_cast< PTP_CALLBACK_INSTANCE >( &instance ), pWork->pvContext,
                       reinterpret_cast< PTP_WORK >( pWork ) );
   xpthunkTpWorkRelease( pWork );
   // what FreeLibraryWhenCallbackReturns asked for; last, the callback's own
   // code may be in that module
   if ( instance.hmodFreeOnReturn )
      FreeLibrary( instance.hmodFreeOnReturn );
   return 0;
}

XPTHUNK( szKernel32, PTP_WORK, CreateThreadpoolWork, 12,
         ( PTP_WORK_CALLBACK pfnwk, PVOID pv, PTP_CALLBACK_ENVIRON pcbe ),
         ( pfnwk, pv, pcbe ) ) {
   (void) pcbe;   // the environment (pool, priority): XP's pool only
   xpthunkTpWork* pWork = static_cast< xpthunkTpWork* >(
      HeapAlloc( GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof( xpthunkTpWork ) ) );
   if ( !pWork ) {
      SetLastError( ERROR_NOT_ENOUGH_MEMORY );
      return NULL;
   }
   pWork->pfnCallback = pfnwk;
   pWork->pvContext = pv;
   pWork->nRefs = 1;
   return reinterpret_cast< PTP_WORK >( pWork );
}

// SubmitThreadpoolWork: one more run of the callback (a work object may be
// submitted several times).  WT_EXECUTELONGFUNCTION: what std::async runs may
// take long, and XP's pool then starts another thread for the next item
// instead of making it wait.
XPTHUNK( szKernel32, VOID, SubmitThreadpoolWork, 4,
         ( PTP_WORK pwk ), ( pwk ) ) {
   xpthunkTpWork* pWork = reinterpret_cast< xpthunkTpWork* >( pwk );
   InterlockedIncrement( &pWork->nRefs );
   if ( QueueUserWorkItem( xpthunkTpWorkRun, pWork, WT_EXECUTELONGFUNCTION ) )
      return;
   // the pool did not take it (no memory).  Windows' SubmitThreadpoolWork
   // cannot fail, and a callback that never runs leaves its caller waiting for
   // ever (std::future::get), so: a thread of its own
   HANDLE hThread = CreateThread( NULL, 0, xpthunkTpWorkRun, pWork, 0, NULL );
   if ( hThread ) {
      CloseHandle( hThread );
      return;
   }
   xpthunkTpWorkRun( pWork );   // no thread either: here and now
}

XPTHUNK( szKernel32, VOID, CloseThreadpoolWork, 4,
         ( PTP_WORK pwk ), ( pwk ) ) {
   xpthunkTpWorkRelease( reinterpret_cast< xpthunkTpWork* >( pwk ) );
}

// FreeLibraryWhenCallbackReturns: only inside a callback of the work objects
// above; with any other instance (the wait objects' callbacks get NULL)
// nothing happens and the module stays loaded
XPTHUNK( szKernel32, VOID, FreeLibraryWhenCallbackReturns, 8,
         ( PTP_CALLBACK_INSTANCE pci, HMODULE mod ), ( pci, mod ) ) {
   xpthunkTpInstance* pInstance = reinterpret_cast< xpthunkTpInstance* >( pci );
   if ( pInstance && pInstance->dwMagic == xpthunkTpInstanceMagic )
      pInstance->hmodFreeOnReturn = mod;
}
