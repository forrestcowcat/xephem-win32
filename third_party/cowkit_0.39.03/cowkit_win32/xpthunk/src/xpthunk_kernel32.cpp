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
// xpthunk_kernel32.cpp -- kernel32.dll functions XP does not have (Vista and
// later).  Each falls back to what XP does have.

#include "xpthunk.h"
#include <string.h>
#include <wchar.h>

static const wchar_t szKernel32[] = L"kernel32.dll";


// ---------------------------------------------------------------- times

// GetTickCount64 (Vista): GetTickCount() is 32-bit and wraps after 49.7
// days; the high part is counted here each time a wrap is seen.  Correct as
// long as it is called at least once every 49.7 days (any program that
// asks the time does).
XPTHUNK( szKernel32, ULONGLONG, GetTickCount64, 0, ( void ), () ) {
   static volatile LONGLONG llLast = 0;
   for( ;; ) {
      const LONGLONG llOld = llLast;
      const DWORD dwNow = GetTickCount();
      LONGLONG llHigh = llOld & ~(LONGLONG) 0xFFFFFFFF;
      if ( dwNow < (DWORD) llOld )
         llHigh += (LONGLONG) 1 << 32;
      const LONGLONG llNew = llHigh | dwNow;
      if ( XPTHUNK_CAS64( &llLast, llOld, llNew ) )
         return (ULONGLONG) llNew;
   }
}


// ---------------------------------------------------------------- I/O

// CancelIoEx (Vista): XP's CancelIo() cancels all of this handle's pending
// I/O started by the calling thread (not by other threads, and not just
// the one lpOverlapped)
XPTHUNK( szKernel32, BOOL, CancelIoEx, 8,
         ( HANDLE hFile, LPOVERLAPPED lpOverlapped ),
         ( hFile, lpOverlapped ) ) {
   (void) lpOverlapped;
   return CancelIo( hFile );
}


// GetFileInformationByHandleEx (Vista): the classes that can be made from
// XP's GetFileInformationByHandle(): FileBasicInfo, FileStandardInfo and
// FileIdInfo (Windows 8's 128-bit file id: the 64-bit one, zero-extended).
// Any other class: ERROR_INVALID_PARAMETER, as Windows says for a class it
// does not support.
XPTHUNK( szKernel32, BOOL, GetFileInformationByHandleEx, 16,
         ( HANDLE hFile, FILE_INFO_BY_HANDLE_CLASS eClass,
           LPVOID lpInfo, DWORD dwBufferSize ),
         ( hFile, eClass, lpInfo, dwBufferSize ) ) {
   BY_HANDLE_FILE_INFORMATION info;
   if ( !lpInfo ) {
      SetLastError( ERROR_INVALID_PARAMETER );
      return FALSE;
   }
   switch( (int) eClass ) {
   case 0: {   // FileBasicInfo
      FILE_BASIC_INFO* pBasic = (FILE_BASIC_INFO*) lpInfo;
      if ( dwBufferSize < sizeof( *pBasic ) ) {
         SetLastError( ERROR_BAD_LENGTH );
         return FALSE;
      }
      if ( !GetFileInformationByHandle( hFile, &info ) )
         return FALSE;
      pBasic->CreationTime.LowPart = info.ftCreationTime.dwLowDateTime;
      pBasic->CreationTime.HighPart = (LONG) info.ftCreationTime.dwHighDateTime;
      pBasic->LastAccessTime.LowPart = info.ftLastAccessTime.dwLowDateTime;
      pBasic->LastAccessTime.HighPart = (LONG) info.ftLastAccessTime.dwHighDateTime;
      pBasic->LastWriteTime.LowPart = info.ftLastWriteTime.dwLowDateTime;
      pBasic->LastWriteTime.HighPart = (LONG) info.ftLastWriteTime.dwHighDateTime;
      // XP's call has no change time (metadata change): the write time
      pBasic->ChangeTime = pBasic->LastWriteTime;
      pBasic->FileAttributes = info.dwFileAttributes;
      return TRUE;
   }
   case 1: {   // FileStandardInfo
      FILE_STANDARD_INFO* pStandard = (FILE_STANDARD_INFO*) lpInfo;
      if ( dwBufferSize < sizeof( *pStandard ) ) {
         SetLastError( ERROR_BAD_LENGTH );
         return FALSE;
      }
      if ( !GetFileInformationByHandle( hFile, &info ) )
         return FALSE;
      pStandard->EndOfFile.LowPart = info.nFileSizeLow;
      pStandard->EndOfFile.HighPart = (LONG) info.nFileSizeHigh;
      // the allocated size is not in XP's call: the size
      pStandard->AllocationSize = pStandard->EndOfFile;
      pStandard->NumberOfLinks = info.nNumberOfLinks;
      pStandard->DeletePending = FALSE;
      pStandard->Directory =
         ( info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ) ? TRUE : FALSE;
      return TRUE;
   }
   case 18: {   // FileIdInfo (Windows 8): ULONGLONG volume + 16-byte id
      struct fileIdInfo {
         ULONGLONG VolumeSerialNumber;
         BYTE FileId[16];
      };
      fileIdInfo* pId = static_cast<fileIdInfo*>( lpInfo );
      if ( dwBufferSize < sizeof( *pId ) ) {
         SetLastError( ERROR_BAD_LENGTH );
         return FALSE;
      }
      if ( !GetFileInformationByHandle( hFile, &info ) )
         return FALSE;
      pId->VolumeSerialNumber = info.dwVolumeSerialNumber;
      ZeroMemory( pId->FileId, sizeof( pId->FileId ) );
      memcpy( pId->FileId, &info.nFileIndexLow, sizeof( DWORD ) );
      memcpy( pId->FileId + 4, &info.nFileIndexHigh, sizeof( DWORD ) );
      return TRUE;
   }
   default:
      SetLastError( ERROR_INVALID_PARAMETER );
      return FALSE;
   }
}


// ---------------------------------------------------------------- locales

// a locale name ("en-US", "de-DE" ...) as XP's LCID: XP has no
// LocaleNameToLCID, so the installed locales are searched for the one whose
// ISO language and country make that name
static volatile LCID lcidFound;
static const wchar_t* szNameWanted;

static BOOL CALLBACK matchLocale( LPWSTR szLcidHex ) {
   wchar_t szLanguage[16], szCountry[16], szName[40];
   const LCID lcid = (LCID) wcstoul( szLcidHex, NULL, 16 );
   if ( !GetLocaleInfoW( lcid, LOCALE_SISO639LANGNAME, szLanguage, 16 ) ||
        !GetLocaleInfoW( lcid, LOCALE_SISO3166CTRYNAME, szCountry, 16 ) )
      return TRUE;
   XPTHUNK_SNWPRINTF( szName, 40, L"%ls-%ls", szLanguage, szCountry );
   szName[39] = 0;
   if ( _wcsicmp( szName, szNameWanted ) == 0 ||
        _wcsicmp( szLanguage, szNameWanted ) == 0 ) {
      lcidFound = lcid;
      return FALSE;
   }
   return TRUE;
}

// bUserDefault: a name that is not found gives the user's locale (what
// CompareStringEx does); otherwise 0 (what LocaleNameToLCID does)
static LCID lcidFromLocaleName( const wchar_t* szName, bool bUserDefault = true ) {
   static CRITICAL_SECTION cs;
   static volatile LONG nInit = 0;
   LCID lcid;
   // NULL: the user's locale; "": the invariant locale;
   // "!x-sys-default-locale": the system's
   if ( !szName )
      return LOCALE_USER_DEFAULT;
   if ( !*szName )
      return LOCALE_INVARIANT;
   if ( _wcsicmp( szName, L"!x-sys-default-locale" ) == 0 )
      return LOCALE_SYSTEM_DEFAULT;

   if ( InterlockedCompareExchange( &nInit, 1, 0 ) == 0 ) {
      InitializeCriticalSection( &cs );
      nInit = 2;
   }
   while( nInit != 2 )
      Sleep( 0 );

   EnterCriticalSection( &cs );   // EnumSystemLocalesW has no context argument
   lcidFound = 0;
   szNameWanted = szName;
   EnumSystemLocalesW( matchLocale, LCID_INSTALLED );
   lcid = lcidFound ? lcidFound : ( bUserDefault ? LOCALE_USER_DEFAULT : 0 );
   LeaveCriticalSection( &cs );
   return lcid;
}


// CompareStringEx (Vista): CompareStringW with the name's LCID.  Vista's
// LINGUISTIC_IGNORECASE / LINGUISTIC_IGNOREDIACRITIC become XP's
// NORM_IGNORECASE / NORM_IGNORENONSPACE; NORM_LINGUISTIC_CASING (Vista) and
// SORT_DIGITSASNUMBERS (Windows 7) are dropped (XP has no such sorting).
XPTHUNK( szKernel32, int, CompareStringEx, 36,
         ( LPCWSTR lpLocaleName, DWORD dwCmpFlags,
           LPCWCH lpString1, int cchCount1, LPCWCH lpString2, int cchCount2,
           LPNLSVERSIONINFO lpVersionInformation, LPVOID lpReserved,
           LPARAM lParam ),
         ( lpLocaleName, dwCmpFlags, lpString1, cchCount1, lpString2,
           cchCount2, lpVersionInformation, lpReserved, lParam ) ) {
   (void) lpVersionInformation; (void) lpReserved; (void) lParam;
   DWORD dwFlags = dwCmpFlags;
   if ( dwFlags & 0x00000010 ) dwFlags = ( dwFlags & ~0x00000010u ) | NORM_IGNORECASE;      // LINGUISTIC_IGNORECASE
   if ( dwFlags & 0x00000020 ) dwFlags = ( dwFlags & ~0x00000020u ) | NORM_IGNORENONSPACE;  // LINGUISTIC_IGNOREDIACRITIC
   dwFlags &= ~( 0x08000000u | 0x00000008u );   // NORM_LINGUISTIC_CASING, SORT_DIGITSASNUMBERS
   return CompareStringW( lcidFromLocaleName( lpLocaleName ), dwFlags,
                          lpString1, cchCount1, lpString2, cchCount2 );
}


// GetUserPreferredUILanguages (Vista): XP has one UI language
// (GetUserDefaultUILanguage); given as "ll-CC" (MUI_LANGUAGE_NAME, the
// default) or as "0409" (MUI_LANGUAGE_ID), in a double-0-terminated list
XPTHUNK( szKernel32, BOOL, GetUserPreferredUILanguages, 16,
         ( DWORD dwFlags, PULONG pulNumLanguages, PZZWSTR pwszLanguagesBuffer,
           PULONG pcchLanguagesBuffer ),
         ( dwFlags, pulNumLanguages, pwszLanguagesBuffer,
           pcchLanguagesBuffer ) ) {
   wchar_t szOne[40];
   ULONG cchNeeded;
   if ( !pulNumLanguages || !pcchLanguagesBuffer ) {
      SetLastError( ERROR_INVALID_PARAMETER );
      return FALSE;
   }
   const LANGID langId = GetUserDefaultUILanguage();
   if ( dwFlags & 0x4 ) {   // MUI_LANGUAGE_ID
      XPTHUNK_SNWPRINTF( szOne, 40, L"%04X", (unsigned) langId );
   }
   else {
      wchar_t szLanguage[16] = L"en", szCountry[16] = L"US";
      const LCID lcid = MAKELCID( langId, SORT_DEFAULT );
      GetLocaleInfoW( lcid, LOCALE_SISO639LANGNAME, szLanguage, 16 );
      GetLocaleInfoW( lcid, LOCALE_SISO3166CTRYNAME, szCountry, 16 );
      XPTHUNK_SNWPRINTF( szOne, 40, L"%ls-%ls", szLanguage, szCountry );
   }
   szOne[39] = 0;
   cchNeeded = (ULONG) wcslen( szOne ) + 2;   // the name, its 0, the list's 0
   *pulNumLanguages = 1;
   if ( !pwszLanguagesBuffer ) {
      *pcchLanguagesBuffer = cchNeeded;
      return TRUE;
   }
   if ( *pcchLanguagesBuffer < cchNeeded ) {
      *pcchLanguagesBuffer = cchNeeded;
      SetLastError( ERROR_INSUFFICIENT_BUFFER );
      return FALSE;
   }
   XPTHUNK_WCSCPY( pwszLanguagesBuffer, *pcchLanguagesBuffer, szOne );
   pwszLanguagesBuffer[cchNeeded - 1] = 0;
   *pcchLanguagesBuffer = cchNeeded;
   return TRUE;
}


// ---------------------------------------------------------------- errors

// RaiseFailFastException (Windows 7): end the process at once, with the
// exception's code (STATUS_FAIL_FAST_EXCEPTION without one), as Windows 7
// does when no debugger takes it
XPTHUNK( szKernel32, VOID, RaiseFailFastException, 12,
         ( PEXCEPTION_RECORD pExceptionRecord, PCONTEXT pContextRecord,
           DWORD dwFlags ),
         ( pExceptionRecord, pContextRecord, dwFlags ) ) {
   (void) pContextRecord; (void) dwFlags;
   TerminateProcess( GetCurrentProcess(),
                     pExceptionRecord ? pExceptionRecord->ExceptionCode
                                      : 0xC0000602 );
}


// ---------------------------------------------------------------- psapi

// K32GetProcessMemoryInfo (Windows 7): what <psapi.h> calls
// GetProcessMemoryInfo when built for Windows 7 (PSAPI_VERSION 2); XP has
// it in psapi.dll under its own name
XPTHUNK( szKernel32, BOOL, K32GetProcessMemoryInfo, 12,
         ( HANDLE Process, PVOID ppsmemCounters, DWORD cb ),
         ( Process, ppsmemCounters, cb ) ) {
   typedef BOOL ( WINAPI* psapiGetProcessMemoryInfo )( HANDLE, PVOID, DWORD );
   const psapiGetProcessMemoryInfo pPsapi = (psapiGetProcessMemoryInfo) (void*)
      xpthunkLookup( L"psapi.dll", "GetProcessMemoryInfo" );
   if ( !pPsapi ) {
      SetLastError( ERROR_CALL_NOT_IMPLEMENTED );
      return FALSE;
   }
   return pPsapi( Process, ppsmemCounters, cb );
}


// ---------------------------------------------------------------- more for Qt 6 (cowkit 0.16.16)
// What Qt 6.12 and MSVC's runtime import from kernel32 beyond Qt 5.15's set
// (requested by Forrest Cowcat, for the Qt 6 XP / Vista builds with MSVC).

// a locale's "ll-CC" name (XP has the parts, not the name)
static int localeNameOf( LCID lcid, wchar_t* szName, int cchName ) {
   wchar_t szLanguage[16], szCountry[16], szOne[40];
   if ( !GetLocaleInfoW( lcid, LOCALE_SISO639LANGNAME, szLanguage, 16 ) )
      return 0;
   if ( GetLocaleInfoW( lcid, LOCALE_SISO3166CTRYNAME, szCountry, 16 ) )
      XPTHUNK_SNWPRINTF( szOne, 40, L"%ls-%ls", szLanguage, szCountry );
   else
      XPTHUNK_SNWPRINTF( szOne, 40, L"%ls", szLanguage );
   szOne[39] = 0;
   const int cchNeeded = (int) wcslen( szOne ) + 1;
   if ( !szName || cchName == 0 )
      return cchNeeded;
   if ( cchName < cchNeeded ) {
      SetLastError( ERROR_INSUFFICIENT_BUFFER );
      return 0;
   }
   XPTHUNK_WCSCPY( szName, (size_t) cchName, szOne );
   return cchNeeded;
}

// GetUserDefaultLocaleName (Vista)
XPTHUNK( szKernel32, int, GetUserDefaultLocaleName, 8,
         ( LPWSTR lpLocaleName, int cchLocaleName ),
         ( lpLocaleName, cchLocaleName ) ) {
   if ( !lpLocaleName ) {
      SetLastError( ERROR_INVALID_PARAMETER );
      return 0;
   }
   return localeNameOf( GetUserDefaultLCID(), lpLocaleName, cchLocaleName );
}

// LocaleNameToLCID (Vista): 0 for a name XP does not have
XPTHUNK( szKernel32, LCID, LocaleNameToLCID, 8,
         ( LPCWSTR lpName, DWORD dwFlags ), ( lpName, dwFlags ) ) {
   (void) dwFlags;   // LOCALE_ALLOW_NEUTRAL_NAMES: "de" finds a German locale anyway
   const LCID lcid = lcidFromLocaleName( lpName, false );
   if ( !lcid )
      SetLastError( ERROR_INVALID_PARAMETER );
   return lcid;
}

// LCMapStringEx (Vista): LCMapStringW with the name's LCID.  The Vista
// flags XP knows under another name are changed, as for CompareStringEx;
// sort handles, title case (Windows 7) and hashes (Windows 8.1) XP cannot
// make: ERROR_INVALID_FLAGS.
XPTHUNK( szKernel32, int, LCMapStringEx, 36,
         ( LPCWSTR lpLocaleName, DWORD dwMapFlags, LPCWSTR lpSrcStr,
           int cchSrc, LPWSTR lpDestStr, int cchDest,
           LPNLSVERSIONINFO lpVersionInformation, LPVOID lpReserved,
           LPARAM sortHandle ),
         ( lpLocaleName, dwMapFlags, lpSrcStr, cchSrc, lpDestStr, cchDest,
           lpVersionInformation, lpReserved, sortHandle ) ) {
   (void) lpVersionInformation; (void) lpReserved; (void) sortHandle;
   DWORD dwFlags = dwMapFlags;
   if ( ( dwFlags & 0x20000000 ) ||                  // LCMAP_SORTHANDLE
        ( dwFlags & 0x00040000 ) ||                  // LCMAP_HASH
        ( dwFlags & 0x00000300 ) == 0x00000300 ) {   // LCMAP_TITLECASE
      SetLastError( ERROR_INVALID_FLAGS );
      return 0;
   }
   if ( dwFlags & 0x00000010 ) dwFlags = ( dwFlags & ~0x00000010u ) | NORM_IGNORECASE;      // LINGUISTIC_IGNORECASE
   if ( dwFlags & 0x00000020 ) dwFlags = ( dwFlags & ~0x00000020u ) | NORM_IGNORENONSPACE;  // LINGUISTIC_IGNOREDIACRITIC
   dwFlags &= ~( 0x01000000u | 0x00000008u );   // LCMAP_LINGUISTIC_CASING, SORT_DIGITSASNUMBERS
   return LCMapStringW( lcidFromLocaleName( lpLocaleName ), dwFlags,
                        lpSrcStr, cchSrc, lpDestStr, cchDest );
}

// processor groups (Windows 7): XP has one group with every processor
XPTHUNK( szKernel32, DWORD, GetActiveProcessorCount, 4,
         ( WORD GroupNumber ), ( GroupNumber ) ) {
   if ( GroupNumber != 0 && GroupNumber != 0xFFFF ) {   // ALL_PROCESSOR_GROUPS
      SetLastError( ERROR_INVALID_PARAMETER );
      return 0;
   }
   SYSTEM_INFO info;
   GetSystemInfo( &info );
   return info.dwNumberOfProcessors;
}

XPTHUNK( szKernel32, BOOL, GetProcessGroupAffinity, 12,
         ( HANDLE hProcess, PUSHORT GroupCount, PUSHORT GroupArray ),
         ( hProcess, GroupCount, GroupArray ) ) {
   (void) hProcess;
   if ( !GroupCount ) {
      SetLastError( ERROR_INVALID_PARAMETER );
      return FALSE;
   }
   if ( *GroupCount < 1 || !GroupArray ) {
      *GroupCount = 1;
      SetLastError( ERROR_INSUFFICIENT_BUFFER );
      return FALSE;
   }
   *GroupCount = 1;
   GroupArray[0] = 0;
   return TRUE;
}

// waitable timers with flags (Vista) / a tolerable delay (Windows 7):
// XP's timers; only the manual-reset flag means anything there
XPTHUNK( szKernel32, HANDLE, CreateWaitableTimerExW, 16,
         ( LPSECURITY_ATTRIBUTES lpTimerAttributes, LPCWSTR lpTimerName,
           DWORD dwFlags, DWORD dwDesiredAccess ),
         ( lpTimerAttributes, lpTimerName, dwFlags, dwDesiredAccess ) ) {
   (void) dwDesiredAccess;
   return CreateWaitableTimerW( lpTimerAttributes,
                                ( dwFlags & 0x00000001 ) ? TRUE : FALSE,   // CREATE_WAITABLE_TIMER_MANUAL_RESET
                                lpTimerName );
}

XPTHUNK( szKernel32, BOOL, SetWaitableTimerEx, 28,
         ( HANDLE hTimer, const LARGE_INTEGER* lpDueTime, LONG lPeriod,
           PTIMERAPCROUTINE pfnCompletionRoutine,
           LPVOID lpArgToCompletionRoutine, void* WakeContext,
           ULONG TolerableDelay ),
         ( hTimer, lpDueTime, lPeriod, pfnCompletionRoutine,
           lpArgToCompletionRoutine, WakeContext, TolerableDelay ) ) {
   (void) WakeContext; (void) TolerableDelay;
   return SetWaitableTimer( hTimer, lpDueTime, lPeriod, pfnCompletionRoutine,
                            lpArgToCompletionRoutine, FALSE );
}

// thread names and thread information (Windows 10 / 8): nothing to set on
// XP; the name reads back empty
XPTHUNK( szKernel32, HRESULT, SetThreadDescription, 8,
         ( HANDLE hThread, PCWSTR lpThreadDescription ),
         ( hThread, lpThreadDescription ) ) {
   (void) hThread; (void) lpThreadDescription;
   return E_NOTIMPL;
}

XPTHUNK( szKernel32, HRESULT, GetThreadDescription, 8,
         ( HANDLE hThread, PWSTR* ppszThreadDescription ),
         ( hThread, ppszThreadDescription ) ) {
   (void) hThread;
   if ( ppszThreadDescription )
      *ppszThreadDescription = NULL;
   return E_NOTIMPL;
}

XPTHUNK( szKernel32, BOOL, SetThreadInformation, 16,
         ( HANDLE hThread, int ThreadInformationClass, LPVOID ThreadInformation,
           DWORD ThreadInformationSize ),
         ( hThread, ThreadInformationClass, ThreadInformation,
           ThreadInformationSize ) ) {
   (void) hThread;
   // (CowKit 0.37.35.52, requested by Forrest Cowcat) ThreadPowerThrottling (3) asking for "not
   // throttled" -- Qt's QThread::setServiceLevel( High / Auto ), which Qt Multimedia's audio
   // threads call -- is already so on Windows before 10 (there is no power throttling), so that
   // request succeeds, as Windows 10's would; asking for throttling (Eco) still fails.  Found as
   // Qt's warning "Failed to set thread power throttling state" in mmxptest's fallback run.
   // The structure is THREAD_POWER_THROTTLING_STATE: ULONG Version (1), ControlMask, StateMask.
   if ( ThreadInformationClass == 3 && ThreadInformation &&
        ThreadInformationSize >= 3 * sizeof( ULONG ) ) {
      const ULONG* pState = static_cast< const ULONG* >( ThreadInformation );
      if ( pState[0] == 1 && ( pState[1] & pState[2] ) == 0 )
         return TRUE;
   }
   SetLastError( ERROR_INVALID_PARAMETER );
   return FALSE;
}

// GetCurrentPackageFullName (Windows 8): an ordinary program has no package
XPTHUNK( szKernel32, LONG, GetCurrentPackageFullName, 8,
         ( UINT32* packageFullNameLength, PWSTR packageFullName ),
         ( packageFullNameLength, packageFullName ) ) {
   (void) packageFullNameLength; (void) packageFullName;
   return 15700L;   // APPMODEL_ERROR_NO_PACKAGE
}

// GetSystemTimePreciseAsFileTime (Windows 8): XP's clock
XPTHUNK( szKernel32, VOID, GetSystemTimePreciseAsFileTime, 4,
         ( LPFILETIME lpSystemTimeAsFileTime ), ( lpSystemTimeAsFileTime ) ) {
   GetSystemTimeAsFileTime( lpSystemTimeAsFileTime );
}

// K32GetModuleFileNameExW (Windows 7): psapi.dll's GetModuleFileNameExW,
// as for K32GetProcessMemoryInfo above
XPTHUNK( szKernel32, DWORD, K32GetModuleFileNameExW, 16,
         ( HANDLE hProcess, HMODULE hModule, LPWSTR lpFilename, DWORD nSize ),
         ( hProcess, hModule, lpFilename, nSize ) ) {
   typedef DWORD ( WINAPI* psapiGetModuleFileNameExW )( HANDLE, HMODULE, LPWSTR, DWORD );
   const psapiGetModuleFileNameExW pPsapi = (psapiGetModuleFileNameExW) (void*)
      xpthunkLookup( L"psapi.dll", "GetModuleFileNameExW" );
   if ( !pPsapi ) {
      SetLastError( ERROR_CALL_NOT_IMPLEMENTED );
      return 0;
   }
   return pPsapi( hProcess, hModule, lpFilename, nSize );
}

// SetFileInformationByHandle (Vista): XP has the same thing one level
// down, ntdll's NtSetInformationFile.  The classes with the same layout
// there are passed on: basic info (times, attributes), rename, delete on
// close, allocation size, end of file.  A rename's target, a Win32 path,
// becomes an NT path ("C:\x" -> "\??\C:\x", "\\srv\s" -> "\??\UNC\srv\s").
// Other classes: ERROR_INVALID_PARAMETER.
namespace {
struct xpthunkIoStatus {
   union { LONG Status; PVOID Pointer; };
   ULONG_PTR Information;
};
struct xpthunkRenameInfo {   // FILE_RENAME_INFO = FILE_RENAME_INFORMATION
   BOOLEAN ReplaceIfExists;
   HANDLE RootDirectory;
   DWORD FileNameLength;     // bytes
   WCHAR FileName[1];
};
}

XPTHUNK( szKernel32, BOOL, SetFileInformationByHandle, 16,
         ( HANDLE hFile, FILE_INFO_BY_HANDLE_CLASS FileInformationClass,
           LPVOID lpFileInformation, DWORD dwBufferSize ),
         ( hFile, FileInformationClass, lpFileInformation, dwBufferSize ) ) {
   typedef LONG ( NTAPI* ntSetInformationFile )( HANDLE, xpthunkIoStatus*, PVOID, ULONG, int );
   typedef ULONG ( NTAPI* rtlNtStatusToDosError )( LONG );
   const ntSetInformationFile pSet = (ntSetInformationFile) (void*)
      xpthunkLookup( L"ntdll.dll", "NtSetInformationFile" );
   const rtlNtStatusToDosError pToDos = (rtlNtStatusToDosError) (void*)
      xpthunkLookup( L"ntdll.dll", "RtlNtStatusToDosError" );
   if ( !pSet || !pToDos ) {
      SetLastError( ERROR_CALL_NOT_IMPLEMENTED );
      return FALSE;
   }
   if ( !lpFileInformation ) {
      SetLastError( ERROR_INVALID_PARAMETER );
      return FALSE;
   }
   int nNtClass;
   switch( (int) FileInformationClass ) {
   case 0: nNtClass = 4;  break;   // FileBasicInfo -> FileBasicInformation
   case 3: nNtClass = 10; break;   // FileRenameInfo -> FileRenameInformation
   case 4: nNtClass = 13; break;   // FileDispositionInfo -> FileDispositionInformation
   case 5: nNtClass = 19; break;   // FileAllocationInfo -> FileAllocationInformation
   case 6: nNtClass = 20; break;   // FileEndOfFileInfo -> FileEndOfFileInformation
   default:
      SetLastError( ERROR_INVALID_PARAMETER );
      return FALSE;
   }
   PVOID pInfo = lpFileInformation;
   ULONG ulSize = dwBufferSize;
   void* pCopy = NULL;
   if ( nNtClass == 10 ) {
      const xpthunkRenameInfo* pRename =
         static_cast< const xpthunkRenameInfo* >( lpFileInformation );
      const WCHAR* szName = pRename->FileName;
      const DWORD cbName = pRename->FileNameLength;
      const WCHAR* szPrefix = L"";
      DWORD cchSkip = 0;
      if ( !pRename->RootDirectory && cbName >= 3 * sizeof( WCHAR ) ) {
         if ( szName[1] == L':' && szName[2] == L'\\' )
            szPrefix = L"\\??\\";
         else if ( szName[0] == L'\\' && szName[1] == L'\\' &&
                   szName[2] != L'?' && szName[2] != L'.' ) {
            szPrefix = L"\\??\\UNC";
            cchSkip = 1;   // "\\srv" -> "\??\UNC\srv"
         }
      }
      const DWORD cbPrefix = (DWORD) ( wcslen( szPrefix ) * sizeof( WCHAR ) );
      const DWORD cbNew = cbPrefix + cbName - cchSkip * (DWORD) sizeof( WCHAR );
      ulSize = (ULONG) ( FIELD_OFFSET( xpthunkRenameInfo, FileName ) + cbNew + sizeof( WCHAR ) );
      pCopy = HeapAlloc( GetProcessHeap(), HEAP_ZERO_MEMORY, ulSize );
      if ( !pCopy ) {
         SetLastError( ERROR_NOT_ENOUGH_MEMORY );
         return FALSE;
      }
      xpthunkRenameInfo* pNew = static_cast< xpthunkRenameInfo* >( pCopy );
      pNew->ReplaceIfExists = pRename->ReplaceIfExists;
      pNew->RootDirectory = pRename->RootDirectory;
      pNew->FileNameLength = cbNew;
      memcpy( pNew->FileName, szPrefix, cbPrefix );
      memcpy( (BYTE*) pNew->FileName + cbPrefix, szName + cchSkip,
              cbName - cchSkip * sizeof( WCHAR ) );
      pInfo = pCopy;
   }
   xpthunkIoStatus status;
   const LONG nStatus = pSet( hFile, &status, pInfo, ulSize, nNtClass );
   if ( pCopy )
      HeapFree( GetProcessHeap(), 0, pCopy );
   if ( nStatus < 0 ) {
      SetLastError( pToDos( nStatus ) );
      return FALSE;
   }
   return TRUE;
}


// ---------------------------------------------------------------- Windows 8 file functions
// (cowkit 0.23.7, requested by Forrest Cowcat: Consed 29.2.5.70's Vista build -- a static Qt 6.12
// and VS 2026's static C++ library -- imported these two from kernel32 directly; Vista and XP do
// not have them, so the exe would not have loaded there.  The DLLs measured for 0.23.5 did not
// import them: the static libraries do.)

// CREATEFILE2_EXTENDED_PARAMETERS / COPYFILE2_EXTENDED_PARAMETERS (Windows 8 headers; ours, so the
// Windows 7 headers xpthunk is compiled with need not have them)
struct xpthunkCreateFile2Params {
   DWORD dwSize;
   DWORD dwFileAttributes;
   DWORD dwFileFlags;
   DWORD dwSecurityQosFlags;
   LPSECURITY_ATTRIBUTES lpSecurityAttributes;
   HANDLE hTemplateFile;
};
struct xpthunkCopyFile2Params {
   DWORD dwSize;
   DWORD dwCopyFlags;
   BOOL* pfCancel;
   void* pProgressRoutine;
   PVOID pvCallbackContext;
};

// CreateFile2 (Windows 8): CreateFileW with the attributes, the flags and the security-QoS flags
// put back together (CreateFile2 only splits CreateFileW's one argument into three)
XPTHUNK( szKernel32, HANDLE, CreateFile2, 20,
         ( LPCWSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode,
           DWORD dwCreationDisposition, void* pCreateExParams ),
         ( lpFileName, dwDesiredAccess, dwShareMode, dwCreationDisposition, pCreateExParams ) ) {
   const xpthunkCreateFile2Params* pParams = (const xpthunkCreateFile2Params*) pCreateExParams;
   if ( pParams && pParams->dwSize < sizeof( xpthunkCreateFile2Params ) ) {
      SetLastError( ERROR_INVALID_PARAMETER );
      return INVALID_HANDLE_VALUE;
   }
   const DWORD dwFlagsAndAttributes = pParams
      ? ( pParams->dwFileAttributes | pParams->dwFileFlags | pParams->dwSecurityQosFlags )
      : FILE_ATTRIBUTE_NORMAL;
   return CreateFileW( lpFileName, dwDesiredAccess, dwShareMode,
                       pParams ? pParams->lpSecurityAttributes : NULL, dwCreationDisposition,
                       dwFlagsAndAttributes, pParams ? pParams->hTemplateFile : NULL );
}

// CopyFile2 (Windows 8): CopyFileExW with the same copy flags and the cancel flag; the result as an
// HRESULT (S_OK, or HRESULT_FROM_WIN32 of the error).  CopyFile2's progress routine has another
// signature than CopyFileExW's and is not called (nothing in Qt or the C++ library passes one).
// COPY_FILE_COPY_SYMLINK / COPY_FILE_NO_BUFFERING (Vista) on XP: when CopyFileExW refuses the flags,
// once more without those two.
XPTHUNK( szKernel32, HRESULT, CopyFile2, 12,
         ( PCWSTR pwszExistingFileName, PCWSTR pwszNewFileName, void* pExtendedParameters ),
         ( pwszExistingFileName, pwszNewFileName, pExtendedParameters ) ) {
   const xpthunkCopyFile2Params* pParams = (const xpthunkCopyFile2Params*) pExtendedParameters;
   if ( pParams && pParams->dwSize < sizeof( xpthunkCopyFile2Params ) )
      return HRESULT_FROM_WIN32( ERROR_INVALID_PARAMETER );
   // the flags CopyFileExW knows: FAIL_IF_EXISTS 0x1, RESTARTABLE 0x2, OPEN_SOURCE_FOR_WRITE 0x4,
   // ALLOW_DECRYPTED_DESTINATION 0x8, COPY_SYMLINK 0x800, NO_BUFFERING 0x1000
   const DWORD dwVistaFlags = 0x800 | 0x1000;
   DWORD dwFlags = pParams ? ( pParams->dwCopyFlags & ( 0x1 | 0x2 | 0x4 | 0x8 | dwVistaFlags ) ) : 0;
   BOOL* pfCancel = pParams ? pParams->pfCancel : NULL;
   BOOL bOk = CopyFileExW( pwszExistingFileName, pwszNewFileName, NULL, NULL, pfCancel, dwFlags );
   if ( !bOk && GetLastError() == ERROR_INVALID_PARAMETER && ( dwFlags & dwVistaFlags ) ) {
      dwFlags &= ~dwVistaFlags;
      bOk = CopyFileExW( pwszExistingFileName, pwszNewFileName, NULL, NULL, pfCancel, dwFlags );
   }
   return bOk ? S_OK : HRESULT_FROM_WIN32( GetLastError() );
}


// ---------------------------------------------------------------- 0.23.8: two more Vista functions
// (cowkit 0.23.8, requested by Forrest Cowcat: Consed 29.2.5.71's XP build -- static Qt 6.12 x86
// and VS 2026's static C++ library -- imported these two from kernel32; XP SP3 has neither.)

// GetLocaleInfoEx (Vista): GetLocaleInfoW with the name's LCID.  LOCALE_SNAME (Vista; XP has
// the parts, not the name) is made from the ISO language and country, as for
// GetUserDefaultLocaleName.  A name XP does not know: ERROR_INVALID_PARAMETER, as Windows.
XPTHUNK( szKernel32, int, GetLocaleInfoEx, 16,
         ( LPCWSTR lpLocaleName, LCTYPE LCType, LPWSTR lpLCData, int cchData ),
         ( lpLocaleName, LCType, lpLCData, cchData ) ) {
   const LCID lcid = lcidFromLocaleName( lpLocaleName, false );
   if ( !lcid ) {
      SetLastError( ERROR_INVALID_PARAMETER );
      return 0;
   }
   // the low bits are the item, the high bits the modifiers (LOCALE_NOUSEROVERRIDE ...)
   if ( ( LCType & 0x0FFFFFFF ) == 0x0000005C )   // LOCALE_SNAME
      return localeNameOf( lcid, lpLCData, cchData );
   return GetLocaleInfoW( lcid, LCType, lpLCData, cchData );
}

// CreateSymbolicLinkW (Vista): XP's NTFS has no symbolic links (only junctions, for folders,
// made another way), so: FALSE, ERROR_NOT_SUPPORTED.
XPTHUNK( szKernel32, BOOLEAN, CreateSymbolicLinkW, 12,
         ( LPCWSTR lpSymlinkFileName, LPCWSTR lpTargetFileName, DWORD dwFlags ),
         ( lpSymlinkFileName, lpTargetFileName, dwFlags ) ) {
   (void) lpSymlinkFileName; (void) lpTargetFileName; (void) dwFlags;
   SetLastError( ERROR_NOT_SUPPORTED );
   return FALSE;
}
