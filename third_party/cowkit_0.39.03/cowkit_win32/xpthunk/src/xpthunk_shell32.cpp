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
// xpthunk_shell32.cpp -- shell32.dll functions XP does not have (Vista and
// later).  The known folders become XP's CSIDL folders; the shell item
// (IShellItem) functions say E_NOTIMPL, and callers (Qt's file dialog,
// QFile::moveToTrash) then use their XP way or report the failure.

#include "xpthunk.h"
#include <shlobj.h>
#include <initguid.h>   // the FOLDERID_* GUIDs defined here (no -luuid needed)
#include <knownfolders.h>
#include <string.h>
#include <wchar.h>

static const wchar_t szShell32[] = L"shell32.dll";

// XP's own functions, by name (xpthunk.h)
#define xpSHGetFolderPathW      XPTHUNK_XP_FUNCTION( szShell32, SHGetFolderPathW )
#define xpSHGetFolderLocation   XPTHUNK_XP_FUNCTION( szShell32, SHGetFolderLocation )
#define xpCoTaskMemAlloc        XPTHUNK_XP_FUNCTION( L"ole32.dll", CoTaskMemAlloc )


// a Vista known folder as the XP CSIDL with the same folder; -1: none
// (Vista's Downloads, Links, Saved Games ... have no XP folder)
static int csidlOfKnownFolder( REFKNOWNFOLDERID rfid ) {
   static const struct { const KNOWNFOLDERID* pId; int nCsidl; } aMap[] = {
      { &FOLDERID_Desktop,          CSIDL_DESKTOPDIRECTORY },
      { &FOLDERID_Documents,        CSIDL_PERSONAL },
      { &FOLDERID_Music,            CSIDL_MYMUSIC },
      { &FOLDERID_Pictures,         CSIDL_MYPICTURES },
      { &FOLDERID_Videos,           CSIDL_MYVIDEO },
      { &FOLDERID_RoamingAppData,   CSIDL_APPDATA },
      { &FOLDERID_LocalAppData,     CSIDL_LOCAL_APPDATA },
      { &FOLDERID_LocalAppDataLow,  CSIDL_LOCAL_APPDATA },   // no "Low" on XP
      { &FOLDERID_ProgramData,      CSIDL_COMMON_APPDATA },
      { &FOLDERID_Profile,          CSIDL_PROFILE },
      { &FOLDERID_Fonts,            CSIDL_FONTS },
      { &FOLDERID_Programs,         CSIDL_PROGRAMS },
      { &FOLDERID_StartMenu,        CSIDL_STARTMENU },
      { &FOLDERID_Startup,          CSIDL_STARTUP },
      { &FOLDERID_Favorites,        CSIDL_FAVORITES },
      { &FOLDERID_Templates,        CSIDL_TEMPLATES },
      { &FOLDERID_Windows,          CSIDL_WINDOWS },
      { &FOLDERID_System,           CSIDL_SYSTEM },
      { &FOLDERID_ProgramFiles,     CSIDL_PROGRAM_FILES },
      { &FOLDERID_ProgramFilesX86,  CSIDL_PROGRAM_FILES },
      { &FOLDERID_PublicDesktop,    CSIDL_COMMON_DESKTOPDIRECTORY },
      { &FOLDERID_PublicDocuments,  CSIDL_COMMON_DOCUMENTS },
      { &FOLDERID_InternetCache,    CSIDL_INTERNET_CACHE },
      { &FOLDERID_Cookies,          CSIDL_COOKIES },
      { &FOLDERID_History,          CSIDL_HISTORY },
      { &FOLDERID_Recent,           CSIDL_RECENT },
      { &FOLDERID_SendTo,           CSIDL_SENDTO },
      { &FOLDERID_ComputerFolder,   CSIDL_DRIVES },
      { &FOLDERID_NetworkFolder,    CSIDL_NETWORK },
   };
   for( size_t n = 0; n < sizeof( aMap ) / sizeof( aMap[0] ); ++n ) {
      if ( IsEqualGUID( rfid, *aMap[n].pId ) )
         return aMap[n].nCsidl;
   }
   return -1;
}


// SHGetKnownFolderPath (Vista): SHGetFolderPathW of the CSIDL, in memory
// from CoTaskMemAlloc as Vista's.  KF_FLAG_CREATE (0x8000) becomes
// CSIDL_FLAG_CREATE.  Downloads: XP has none; "<profile>\Downloads" if
// that folder is there, else E_FAIL (the caller's own fallback).
XPTHUNK( szShell32, HRESULT, SHGetKnownFolderPath, 16,
         ( REFKNOWNFOLDERID rfid, DWORD dwFlags, HANDLE hToken,
           PWSTR* ppszPath ),
         ( rfid, dwFlags, hToken, ppszPath ) ) {
   wchar_t szPath[MAX_PATH];
   if ( !ppszPath )
      return E_INVALIDARG;
   *ppszPath = NULL;
   int nCsidl = csidlOfKnownFolder( rfid );
   if ( nCsidl < 0 ) {
      if ( !IsEqualGUID( rfid, FOLDERID_Downloads ) )
         return E_FAIL;
      if ( !xpSHGetFolderPathW ||
           FAILED( xpSHGetFolderPathW( NULL, CSIDL_PROFILE, hToken, 0, szPath ) ) )
         return E_FAIL;
      XPTHUNK_WCSCAT( szPath, MAX_PATH, L"\\Downloads" );   // (CowKit 0.23.1: no C4996 with MSVC)
      const DWORD dwAttributes = GetFileAttributesW( szPath );
      if ( dwAttributes == INVALID_FILE_ATTRIBUTES ||
           !( dwAttributes & FILE_ATTRIBUTE_DIRECTORY ) )
         return E_FAIL;
   }
   else {
      if ( dwFlags & 0x00008000 )   // KF_FLAG_CREATE
         nCsidl |= CSIDL_FLAG_CREATE;
      if ( !xpSHGetFolderPathW )
         return E_FAIL;
      const HRESULT hr = xpSHGetFolderPathW( NULL, nCsidl, hToken, 0, szPath );
      if ( hr != S_OK )
         return FAILED( hr ) ? hr : E_FAIL;
   }
   const size_t nBytes = ( wcslen( szPath ) + 1 ) * sizeof( wchar_t );
   if ( !xpCoTaskMemAlloc )
      return E_OUTOFMEMORY;
   *ppszPath = static_cast<PWSTR>( xpCoTaskMemAlloc( nBytes ) );
   if ( !*ppszPath )
      return E_OUTOFMEMORY;
   memcpy( *ppszPath, szPath, nBytes );
   return S_OK;
}


// SHGetKnownFolderIDList (Vista): SHGetFolderLocation of the CSIDL
XPTHUNK( szShell32, HRESULT, SHGetKnownFolderIDList, 16,
         ( REFKNOWNFOLDERID rfid, DWORD dwFlags, HANDLE hToken,
           PIDLIST_ABSOLUTE* ppidl ),
         ( rfid, dwFlags, hToken, ppidl ) ) {
   if ( !ppidl )
      return E_INVALIDARG;
   *ppidl = NULL;
   int nCsidl = csidlOfKnownFolder( rfid );
   if ( nCsidl < 0 )
      return E_FAIL;
   if ( dwFlags & 0x00008000 )   // KF_FLAG_CREATE
      nCsidl |= CSIDL_FLAG_CREATE;
   if ( !xpSHGetFolderLocation )
      return E_FAIL;
   return xpSHGetFolderLocation( NULL, nCsidl, hToken, 0, ppidl );
}


// the IShellItem functions (Vista): XP's shell has no IShellItem2 /
// IFileOperation behind them
XPTHUNK( szShell32, HRESULT, SHCreateItemFromParsingName, 16,
         ( PCWSTR pszPath, IBindCtx* pbc, REFIID riid, void** ppv ),
         ( pszPath, pbc, riid, ppv ) ) {
   (void) pszPath; (void) pbc; (void) riid;
   if ( ppv ) *ppv = NULL;
   return E_NOTIMPL;
}

XPTHUNK( szShell32, HRESULT, SHCreateItemFromIDList, 12,
         ( PCIDLIST_ABSOLUTE pidl, REFIID riid, void** ppv ),
         ( pidl, riid, ppv ) ) {
   (void) pidl; (void) riid;
   if ( ppv ) *ppv = NULL;
   return E_NOTIMPL;
}


// SHGetStockIconInfo (Vista): XP has no stock icon list; callers (Qt's
// QWindowsTheme) then use their own icons
XPTHUNK( szShell32, HRESULT, SHGetStockIconInfo, 12,
         ( SHSTOCKICONID siid, UINT uFlags, SHSTOCKICONINFO* psii ),
         ( siid, uFlags, psii ) ) {
   (void) siid; (void) uFlags; (void) psii;
   return E_NOTIMPL;
}


// Shell_NotifyIconGetRect (Windows 7): the tray icon's rectangle is not
// known on XP; callers (QSystemTrayIcon::geometry) then report none
XPTHUNK( szShell32, HRESULT, Shell_NotifyIconGetRect, 8,
         ( const NOTIFYICONIDENTIFIER* identifier, RECT* iconLocation ),
         ( identifier, iconLocation ) ) {
   (void) identifier; (void) iconLocation;
   return E_NOTIMPL;
}


// SetCurrentProcessExplicitAppUserModelID (Windows 7): the taskbar's
// grouping id; XP's taskbar groups by program, nothing to set
XPTHUNK( szShell32, HRESULT, SetCurrentProcessExplicitAppUserModelID, 4,
         ( PCWSTR AppID ), ( AppID ) ) {
   (void) AppID;
   return E_NOTIMPL;
}
