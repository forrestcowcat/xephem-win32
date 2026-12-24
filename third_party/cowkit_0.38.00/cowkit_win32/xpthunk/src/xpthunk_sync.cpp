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
// xpthunk_sync.cpp -- the locks and waits XP does not have: slim
// reader/writer locks and condition variables (Vista), one-time
// initialisation (Vista; also the two-step form, CowKit 0.37.35.01), WaitOnAddress (Windows 8), fiber-local storage
// and InitializeCriticalSectionEx (Vista).  Qt 6 and MSVC's C++ runtime
// (std::mutex, std::condition_variable) use them.
//
// The fallbacks keep all their state in the one pointer-size word the real
// structures have (SRWLOCK, CONDITION_VARIABLE, INIT_ONCE are all a single
// PVOID, zero meaning "initialised"), so they work on objects the program
// set up with the *_INIT constants.  A thread that has to wait spins
// briefly, then yields, then sleeps 1 ms at a time.  That is correct but
// slower than Windows' own waits: on XP a contended wait takes about one
// timer tick (10-16 ms).
//
// Within one process either all of these are the real functions (Vista and
// later) or all are fallbacks (XP, or COWKIT_XPTHUNK_FALLBACK=1), so a lock
// is never taken by one and released by the other.

#include "xpthunk.h"

static const wchar_t szKernel32[] = L"kernel32.dll";
static const wchar_t szSynch[] = L"api-ms-win-core-synch-l1-2-0.dll";


// waiting a little longer each time: a few pause instructions, then giving
// the processor to another thread, then 1 ms sleeps
static void xpthunkBackoff( unsigned& nTries ) {
   if ( nTries < 64 )
      YieldProcessor();
   else if ( nTries < 128 )
      SwitchToThread();
   else
      Sleep( 1 );
   ++nTries;
}

// the word of a SRWLOCK / CONDITION_VARIABLE / INIT_ONCE (its first 32
// bits: enough, and the same on i686 and x86_64)
static volatile LONG* xpthunkWord( void* pObject ) {
   return static_cast< volatile LONG* >( pObject );
}


// ---------------------------------------------------------------- SRW locks
// The word: bit 0 = held exclusively; the rest = 2 x the number of shared
// holders.  Like Windows' own, these locks are not recursive.

XPTHUNK( szKernel32, VOID, InitializeSRWLock, 4,
         ( PSRWLOCK SRWLock ), ( SRWLock ) ) {
   SRWLock->Ptr = NULL;
}

XPTHUNK( szKernel32, VOID, AcquireSRWLockExclusive, 4,
         ( PSRWLOCK SRWLock ), ( SRWLock ) ) {
   volatile LONG* pWord = xpthunkWord( SRWLock );
   unsigned nTries = 0;
   while( InterlockedCompareExchange( pWord, 1, 0 ) != 0 )
      xpthunkBackoff( nTries );
}

// TryAcquireSRWLockExclusive / Shared are Windows 7.  On Vista the lock
// itself is Windows' own, so the fallback has to work on Windows' layout:
// bit 0 is "held", as Windows 7's own try does it.  A shared try on Vista
// is not attempted (it reports "not taken"; callers then wait or retry).
static bool bSrwLocksAreWindows() {
   static volatile LONG nState = 0;   // 0 not checked, 1 cowkit's, 2 Windows'
   if ( nState == 0 )
      nState = xpthunkResolve( szKernel32, "AcquireSRWLockExclusive" ) ? 2 : 1;
   return nState == 2;
}

XPTHUNK( szKernel32, BOOLEAN, TryAcquireSRWLockExclusive, 4,
         ( PSRWLOCK SRWLock ), ( SRWLock ) ) {
   if ( bSrwLocksAreWindows() )
      return !InterlockedBitTestAndSet( xpthunkWord( SRWLock ), 0 );
   return InterlockedCompareExchange( xpthunkWord( SRWLock ), 1, 0 ) == 0;
}

XPTHUNK( szKernel32, VOID, ReleaseSRWLockExclusive, 4,
         ( PSRWLOCK SRWLock ), ( SRWLock ) ) {
   InterlockedExchange( xpthunkWord( SRWLock ), 0 );
}

XPTHUNK( szKernel32, VOID, AcquireSRWLockShared, 4,
         ( PSRWLOCK SRWLock ), ( SRWLock ) ) {
   volatile LONG* pWord = xpthunkWord( SRWLock );
   unsigned nTries = 0;
   for( ;; ) {
      const LONG nOld = *pWord;
      if ( !( nOld & 1 ) &&
           InterlockedCompareExchange( pWord, nOld + 2, nOld ) == nOld )
         return;
      xpthunkBackoff( nTries );
   }
}

XPTHUNK( szKernel32, BOOLEAN, TryAcquireSRWLockShared, 4,
         ( PSRWLOCK SRWLock ), ( SRWLock ) ) {
   if ( bSrwLocksAreWindows() )
      return FALSE;
   volatile LONG* pWord = xpthunkWord( SRWLock );
   for( ;; ) {
      const LONG nOld = *pWord;
      if ( nOld & 1 )
         return FALSE;
      if ( InterlockedCompareExchange( pWord, nOld + 2, nOld ) == nOld )
         return TRUE;
   }
}

XPTHUNK( szKernel32, VOID, ReleaseSRWLockShared, 4,
         ( PSRWLOCK SRWLock ), ( SRWLock ) ) {
   InterlockedExchangeAdd( xpthunkWord( SRWLock ), -2 );
}


// ---------------------------------------------------------------- condition variables
// The word counts the wakes.  A sleeper notes the count, lets go of its
// lock and waits until the count changes (or the time is up), then takes
// the lock again.  A wake of one may wake several sleepers; Windows allows
// that (callers must check their condition again anyway).

// waits until the wake count is no longer nSeen; FALSE when the time is up
static BOOL xpthunkWaitForWake( volatile LONG* pWord, LONG nSeen,
                                DWORD dwMilliseconds ) {
   const DWORD dwStart = GetTickCount();
   unsigned nTries = 0;
   while( *pWord == nSeen ) {
      if ( dwMilliseconds != INFINITE &&
           GetTickCount() - dwStart >= dwMilliseconds )
         return FALSE;
      xpthunkBackoff( nTries );
   }
   return TRUE;
}

XPTHUNK( szKernel32, VOID, InitializeConditionVariable, 4,
         ( PCONDITION_VARIABLE ConditionVariable ), ( ConditionVariable ) ) {
   ConditionVariable->Ptr = NULL;
}

XPTHUNK( szKernel32, BOOL, SleepConditionVariableSRW, 16,
         ( PCONDITION_VARIABLE ConditionVariable, PSRWLOCK SRWLock,
           DWORD dwMilliseconds, ULONG Flags ),
         ( ConditionVariable, SRWLock, dwMilliseconds, Flags ) ) {
   volatile LONG* pWord = xpthunkWord( ConditionVariable );
   const LONG nSeen = *pWord;
   const bool bShared = ( Flags & CONDITION_VARIABLE_LOCKMODE_SHARED ) != 0;
   if ( bShared )
      xpthunkFallback_ReleaseSRWLockShared( SRWLock );
   else
      xpthunkFallback_ReleaseSRWLockExclusive( SRWLock );
   const BOOL bWoken = xpthunkWaitForWake( pWord, nSeen, dwMilliseconds );
   if ( bShared )
      xpthunkFallback_AcquireSRWLockShared( SRWLock );
   else
      xpthunkFallback_AcquireSRWLockExclusive( SRWLock );
   if ( !bWoken )
      SetLastError( ERROR_TIMEOUT );
   return bWoken;
}

XPTHUNK( szKernel32, BOOL, SleepConditionVariableCS, 12,
         ( PCONDITION_VARIABLE ConditionVariable,
           PCRITICAL_SECTION CriticalSection, DWORD dwMilliseconds ),
         ( ConditionVariable, CriticalSection, dwMilliseconds ) ) {
   volatile LONG* pWord = xpthunkWord( ConditionVariable );
   const LONG nSeen = *pWord;
   LeaveCriticalSection( CriticalSection );
   const BOOL bWoken = xpthunkWaitForWake( pWord, nSeen, dwMilliseconds );
   EnterCriticalSection( CriticalSection );
   if ( !bWoken )
      SetLastError( ERROR_TIMEOUT );
   return bWoken;
}

XPTHUNK( szKernel32, VOID, WakeConditionVariable, 4,
         ( PCONDITION_VARIABLE ConditionVariable ), ( ConditionVariable ) ) {
   InterlockedIncrement( xpthunkWord( ConditionVariable ) );
}

XPTHUNK( szKernel32, VOID, WakeAllConditionVariable, 4,
         ( PCONDITION_VARIABLE ConditionVariable ), ( ConditionVariable ) ) {
   InterlockedIncrement( xpthunkWord( ConditionVariable ) );
}


// ---------------------------------------------------------------- one-time initialisation
// InitOnceExecuteOnce (Vista).  The word: 0 not done, 1 running, 2 done.
// The optional context value the init function may hand back is not kept
// (*Context is NULL afterwards); Qt and MSVC's runtime do not use it.

XPTHUNK( szKernel32, BOOL, InitOnceExecuteOnce, 16,
         ( PINIT_ONCE InitOnce, PINIT_ONCE_FN InitFn, PVOID Parameter,
           LPVOID* Context ),
         ( InitOnce, InitFn, Parameter, Context ) ) {
   volatile LONG* pWord = xpthunkWord( InitOnce );
   unsigned nTries = 0;
   for( ;; ) {
      const LONG nOld = InterlockedCompareExchange( pWord, 1, 0 );
      if ( nOld == 2 )
         break;
      if ( nOld == 0 ) {
         // this thread runs it
         if ( !InitFn( InitOnce, Parameter, Context ) ) {
            InterlockedExchange( pWord, 0 );
            return FALSE;
         }
         InterlockedExchange( pWord, 2 );
         return TRUE;
      }
      xpthunkBackoff( nTries );   // another thread is running it
   }
   if ( Context )
      *Context = NULL;
   return TRUE;
}

// InitOnceBeginInitialize / InitOnceComplete (Vista; CowKit 0.37.35.01, requested by Forrest
// Cowcat): the two-step form of InitOnceExecuteOnce, on the same word.  MSVC's C++ library
// (std::call_once, the static locals of /Zc:threadSafeInit) uses it; found in the import table
// of a static Qt 6.12 Multimedia program (mmxptest, 2026-12-22).
// Begin: done -> *fPending FALSE; nobody has started -> this thread owns it, *fPending TRUE (it
// must call InitOnceComplete); another thread is running it -> wait for that one.
// INIT_ONCE_CHECK_ONLY only looks: FALSE (ERROR_GEN_FAILURE) while not done.
// INIT_ONCE_ASYNC is not supported here (FALSE, ERROR_NOT_SUPPORTED): nothing in Qt or MSVC's
// runtime uses it.  As in InitOnceExecuteOnce, the context value is not kept (*lpContext NULL).

XPTHUNK( szKernel32, BOOL, InitOnceBeginInitialize, 16,
         ( LPINIT_ONCE lpInitOnce, DWORD dwFlags, PBOOL fPending, LPVOID* lpContext ),
         ( lpInitOnce, dwFlags, fPending, lpContext ) ) {
   if ( !lpInitOnce || !fPending ||
        ( dwFlags & ~(DWORD) ( INIT_ONCE_CHECK_ONLY | INIT_ONCE_ASYNC ) ) != 0 ) {
      SetLastError( ERROR_INVALID_PARAMETER );
      return FALSE;
   }
   if ( dwFlags & INIT_ONCE_ASYNC ) {
      SetLastError( ERROR_NOT_SUPPORTED );
      return FALSE;
   }
   volatile LONG* pWord = xpthunkWord( lpInitOnce );
   if ( dwFlags & INIT_ONCE_CHECK_ONLY ) {
      if ( InterlockedCompareExchange( pWord, 2, 2 ) != 2 ) {
         SetLastError( ERROR_GEN_FAILURE );
         return FALSE;
      }
      *fPending = FALSE;
      if ( lpContext )
         *lpContext = NULL;
      return TRUE;
   }
   unsigned nTries = 0;
   for( ;; ) {
      const LONG nOld = InterlockedCompareExchange( pWord, 1, 0 );
      if ( nOld == 0 ) {
         *fPending = TRUE;   // this thread runs it, then calls InitOnceComplete
         return TRUE;
      }
      if ( nOld == 2 ) {
         *fPending = FALSE;
         if ( lpContext )
            *lpContext = NULL;
         return TRUE;
      }
      xpthunkBackoff( nTries );   // another thread is running it
   }
}

// Complete: 0 -> done; INIT_ONCE_INIT_FAILED -> back to "not done", so the next Begin runs it
// again.  Only the thread whose Begin said pending may call it: FALSE (ERROR_GEN_FAILURE) if
// nobody is running it.

XPTHUNK( szKernel32, BOOL, InitOnceComplete, 12,
         ( LPINIT_ONCE lpInitOnce, DWORD dwFlags, LPVOID lpContext ),
         ( lpInitOnce, dwFlags, lpContext ) ) {
   (void) lpContext;
   if ( !lpInitOnce ||
        ( dwFlags & ~(DWORD) ( INIT_ONCE_ASYNC | INIT_ONCE_INIT_FAILED ) ) != 0 ) {
      SetLastError( ERROR_INVALID_PARAMETER );
      return FALSE;
   }
   if ( dwFlags & INIT_ONCE_ASYNC ) {
      SetLastError( ERROR_NOT_SUPPORTED );
      return FALSE;
   }
   const LONG nNew = ( dwFlags & INIT_ONCE_INIT_FAILED ) ? 0 : 2;
   if ( InterlockedCompareExchange( xpthunkWord( lpInitOnce ), nNew, 1 ) != 1 ) {
      SetLastError( ERROR_GEN_FAILURE );
      return FALSE;
   }
   return TRUE;
}


// ---------------------------------------------------------------- WaitOnAddress (Windows 8)
// The waiter checks the value itself, a little later each time; so waking
// needs nothing.  Windows also allows a wait to end without a wake: the
// caller checks the value again.

XPTHUNK( szSynch, BOOL, WaitOnAddress, 16,
         ( volatile VOID* Address, PVOID CompareAddress, SIZE_T AddressSize,
           DWORD dwMilliseconds ),
         ( Address, CompareAddress, AddressSize, dwMilliseconds ) ) {
   const DWORD dwStart = GetTickCount();
   unsigned nTries = 0;
   for( ;; ) {
      bool bSame;
      switch( AddressSize ) {
      case 1: bSame = *(volatile BYTE*) Address == *(BYTE*) CompareAddress; break;
      case 2: bSame = *(volatile WORD*) Address == *(WORD*) CompareAddress; break;
      case 4: bSame = *(volatile DWORD*) Address == *(DWORD*) CompareAddress; break;
      case 8: bSame = *(volatile ULONGLONG*) Address == *(ULONGLONG*) CompareAddress; break;
      default:
         SetLastError( ERROR_INVALID_PARAMETER );
         return FALSE;
      }
      if ( !bSame )
         return TRUE;
      if ( dwMilliseconds != INFINITE &&
           GetTickCount() - dwStart >= dwMilliseconds ) {
         SetLastError( ERROR_TIMEOUT );
         return FALSE;
      }
      xpthunkBackoff( nTries );
   }
}

XPTHUNK( szSynch, VOID, WakeByAddressSingle, 4,
         ( PVOID Address ), ( Address ) ) {
   (void) Address;
}

XPTHUNK( szSynch, VOID, WakeByAddressAll, 4,
         ( PVOID Address ), ( Address ) ) {
   (void) Address;
}


// ---------------------------------------------------------------- critical sections, fiber-local storage

// InitializeCriticalSectionEx (Vista): the flags (debug info) are dropped
XPTHUNK( szKernel32, BOOL, InitializeCriticalSectionEx, 12,
         ( LPCRITICAL_SECTION lpCriticalSection, DWORD dwSpinCount,
           DWORD Flags ),
         ( lpCriticalSection, dwSpinCount, Flags ) ) {
   (void) Flags;
   return InitializeCriticalSectionAndSpinCount( lpCriticalSection,
                                                 dwSpinCount );
}

// fiber-local storage (Server 2003 / Vista): XP's thread-local storage.
// What XP cannot do: call the cleanup function when a thread ends (the
// value is left behind, as TLS leaves it).
XPTHUNK( szKernel32, DWORD, FlsAlloc, 4,
         ( PFLS_CALLBACK_FUNCTION lpCallback ), ( lpCallback ) ) {
   (void) lpCallback;
   return TlsAlloc();
}

XPTHUNK( szKernel32, BOOL, FlsFree, 4,
         ( DWORD dwFlsIndex ), ( dwFlsIndex ) ) {
   return TlsFree( dwFlsIndex );
}

XPTHUNK( szKernel32, PVOID, FlsGetValue, 4,
         ( DWORD dwFlsIndex ), ( dwFlsIndex ) ) {
   return TlsGetValue( dwFlsIndex );
}

XPTHUNK( szKernel32, BOOL, FlsSetValue, 8,
         ( DWORD dwFlsIndex, PVOID lpFlsData ), ( dwFlsIndex, lpFlsData ) ) {
   return TlsSetValue( dwFlsIndex, lpFlsData );
}
