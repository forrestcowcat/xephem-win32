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
// CowKit 0.16.8: moved from the Consed Qt port (29.2.5.64, askUserForAceFile_qt.cpp), where it was the
// port's own code (Consed's original code has nothing of it).  The comments still tell of
// Consed, where it was first used.
// shlobj_qt.cpp (Consed: askUserForAceFile_qt.cpp -- Qt port only.)  Since v472 the ace file
// window is the original filePopupAndGetAceFilename.cpp; this file only
// keeps the Windows folder browser it uses ([patched] there: consed on
// Windows is started from Explorer, so the user first picks the folder
// with the ace files and consed changes to it).
//
// Windows headers first: <shlobj.h> drags in rpcndr.h, whose "byte" is
// ambiguous with std::byte once <cstddef> has been included.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX   // (CowKit 0.37.0: windows.h's min / max macros kept out, as in the rest of CowKit)
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#include <string>
#endif

#include <cowkit_win32/shlobj_qt.h>
#include <QWidget>

#ifdef _WIN32
namespace cowkit::win32 {

// the browser's callback: when it is ready, select the start folder (lpData)
static int CALLBACK browseCallbackProc( HWND hwnd, UINT uMsg, LPARAM, LPARAM lpData ) {
   if ( uMsg == BFFM_INITIALIZED && lpData ) {
      SendMessageW( hwnd, BFFM_SETSELECTIONW, TRUE, lpData );
   }
   return 0;
}

// The classic Windows folder browser (SHBrowseForFolder: a tree view with
// "Make New Folder"); QFileDialog::getExistingDirectory() gives the modern
// Explorer-style one.  The start folder is selected through the
// BFFM_INITIALIZED callback.  Returns "" if the user cancelled.
QString soClassicBrowseForFolder( QWidget* pParent, const QString& soTitle,
                                  const QString& soStartDir )
{
   wchar_t szDisplayName[ MAX_PATH ] = { 0 };
   const std::wstring soTitleW = soTitle.toStdWString();

   BROWSEINFOW bi;
   ZeroMemory( &bi, sizeof( bi ) );
   bi.hwndOwner = pParent ? reinterpret_cast<HWND>( pParent->winId() ) : nullptr;
   bi.pszDisplayName = szDisplayName;
   bi.lpszTitle = soTitleW.c_str();
   bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

   // SHBrowseForFolder has no built-in "start here" parameter the way
   // QFileDialog does -- setting the initial selection requires a
   // callback (BFFM_INITIALIZED message), which is the standard,
   // documented way to do this with this API.
   const std::wstring soStartDirW = soStartDir.toStdWString();
   bi.lParam = reinterpret_cast<LPARAM>( soStartDirW.c_str() );
   // (0.16.15) a function of its own, declared CALLBACK: on 32-bit Windows the callback is
   // stdcall, and gcc (MinGW i686) does not turn a lambda into a stdcall function -- it only
   // compiled with -fpermissive, and Windows would then call it the wrong way (MSVC converts a
   // lambda to any calling convention; on x64 and ARM64 there is only one)
   bi.lpfn = browseCallbackProc;

   LPITEMIDLIST pidl = SHBrowseForFolderW( &bi );
   if ( !pidl )
      return QString(); // user cancelled

   wchar_t szPath[ MAX_PATH ] = { 0 };
   QString soResult;
   if ( SHGetPathFromIDListW( pidl, szPath ) )
      soResult = QString::fromWCharArray( szPath );

   CoTaskMemFree( pidl );
   return soResult;
}

}   // namespace cowkit::win32
#endif
