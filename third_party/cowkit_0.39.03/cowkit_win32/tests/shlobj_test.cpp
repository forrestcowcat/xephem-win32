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
// shlobj_test.cpp -- CowKit 0.16.8: soClassicBrowseForFolder (the classic folder browser).  The real
// browser opens on the screen for a moment: a second thread waits for it (a "#32770" window of
// this thread), reads its title line and owner, and presses OK or Cancel (WM_COMMAND IDOK /
// IDCANCEL, as a click does).  OK right away returns the start folder (selected through
// BFFM_SETSELECTIONW when the browser opens); Cancel returns "".

// Windows headers first (as shlobj_qt.cpp: rpcndr.h's "byte" and std::byte)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX   // (CowKit 0.37.0: windows.h's min / max macros kept out, as in the rest of CowKit)
#define NOMINMAX
#endif
#include <windows.h>

#include <cowkit_win32/shlobj_qt.h>

#include <QDir>
#include <QFileInfo>
#include <QObject>
#include <QTemporaryDir>
#include <QTest>
#include <QWidget>

#include <atomic>
#include <chrono>
#include <string>
#include <thread>

using cowkit::win32::soClassicBrowseForFolder;

namespace {

// what the second thread saw
struct Seen {
   std::atomic<bool> bFound{ false };
   std::atomic<bool> bTitle{ false };
   std::atomic<HWND> hOwner{ nullptr };
};

struct FindArgs { HWND hDialog = nullptr; };
BOOL CALLBACK findDialog( HWND h, LPARAM l )
{
   wchar_t sz[ 64 ] = { 0 };
   GetClassNameW( h, sz, 64 );
   if ( std::wstring( sz ) == L"#32770" && IsWindowVisible( h ) ) {
      reinterpret_cast<FindArgs*>( l )->hDialog = h;
      return FALSE;
   }
   return TRUE;
}

struct TitleArgs { const std::wstring* pTitle; bool bFound = false; };
BOOL CALLBACK findTitle( HWND h, LPARAM l )
{
   TitleArgs* p = reinterpret_cast<TitleArgs*>( l );
   wchar_t sz[ 512 ] = { 0 };
   GetWindowTextW( h, sz, 512 );
   if ( *p->pTitle == sz ) { p->bFound = true; return FALSE; }
   return TRUE;
}

// waits (up to 20 s) for the browser of thread nThread, then presses nButton
void pressWhenOpen( DWORD nThread, int nButton, std::wstring soTitle, Seen* pSeen )
{
   for ( int n = 0; n < 200; ++n ) {
      FindArgs find;
      EnumThreadWindows( nThread, findDialog, reinterpret_cast<LPARAM>( &find ) );
      if ( find.hDialog ) {
         std::this_thread::sleep_for( std::chrono::milliseconds( 500 ) );   // the selection is set
         pSeen->bFound = true;
         pSeen->hOwner = GetWindow( find.hDialog, GW_OWNER );
         TitleArgs title{ &soTitle };
         EnumChildWindows( find.hDialog, findTitle, reinterpret_cast<LPARAM>( &title ) );
         pSeen->bTitle = title.bFound;
         PostMessageW( find.hDialog, WM_COMMAND, MAKEWPARAM( nButton, BN_CLICKED ), 0 );
         return;
      }
      std::this_thread::sleep_for( std::chrono::milliseconds( 100 ) );
   }
}

QString canonical( const QString& so ) { return QFileInfo( so ).canonicalFilePath().toLower(); }

}   // namespace

class ShlobjTest : public QObject {
   Q_OBJECT
   QTemporaryDir dir_;
   QString browse( QWidget* pParent, const QString& soTitle, const QString& soStart, int nButton, Seen& seen )
   {
      std::thread t( pressWhenOpen, GetCurrentThreadId(), nButton, soTitle.toStdWString(), &seen );
      const QString so = soClassicBrowseForFolder( pParent, soTitle, soStart );
      t.join();
      return so;
   }
private slots:
   // OK right away: the start folder comes back
   void okReturnsStartFolder()
   {
      Seen seen;
      const QString so = browse( nullptr, QStringLiteral( "Pick a folder" ), QDir::toNativeSeparators( dir_.path() ), IDOK, seen );
      QVERIFY( seen.bFound );
      QVERIFY( !so.isEmpty() );
      QCOMPARE( canonical( so ), canonical( dir_.path() ) );
   }
   void cancelReturnsEmpty()
   {
      Seen seen;
      const QString so = browse( nullptr, QStringLiteral( "Pick a folder" ), QDir::toNativeSeparators( dir_.path() ), IDCANCEL, seen );
      QVERIFY( seen.bFound );
      QCOMPARE( so, QString() );
   }
   // the title line is in the browser, and the parent owns it
   void titleAndOwner()
   {
      QWidget parent;
      parent.setWindowTitle( QStringLiteral( "cowkit_win32_tests" ) );
      parent.show();
      QVERIFY( QTest::qWaitForWindowExposed( &parent ) );
      Seen seen;
      const QString soTitle = QStringLiteral( "Choose the folder with the files" );
      browse( &parent, soTitle, QDir::toNativeSeparators( dir_.path() ), IDCANCEL, seen );
      QVERIFY( seen.bFound );
      QVERIFY( seen.bTitle );
      QCOMPARE( seen.hOwner.load(), reinterpret_cast<HWND>( parent.winId() ) );
   }
   // a folder name outside ASCII, with spaces
   void unicodeFolder()
   {
      const QString soSub = dir_.filePath( QString::fromUtf8( "猫 folder é" ) );
      QVERIFY( QDir().mkpath( soSub ) );
      Seen seen;
      const QString so = browse( nullptr, QString::fromUtf8( "选文件夹" ), QDir::toNativeSeparators( soSub ), IDOK, seen );
      QVERIFY( seen.bFound );
      QCOMPARE( canonical( so ), canonical( soSub ) );
   }
};

int runShlobjTest( int argc, char** argv )
{
   ShlobjTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "shlobj_test.moc"
