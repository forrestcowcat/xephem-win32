/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts (Cowcat Blue, the Glass theme, the
 * performance display, the HDR switch), first written for his Qt port of Consed, where they
 * were the port's own code (Consed has nothing of them); no Consed code is used.
 * cowkit_originals needs Qt 6 (Widgets; the HDR window: Qt 6.7 or later).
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
// win7_test.cpp -- CowKit 0.16.15: win7_qt (Windows, Qt 5 with WinExtras only).  The recent-files
// list in UiSettings' settings (newest first, each file once whatever its case, at most 10), and
// that preparing a window, the busy progress and the jump list's title do not fail on whatever
// Windows runs the test (XP / Vista: no taskbar extras; 7 and later: the real ones).

#include <cowkit_originals/window/win7_qt.h>
#include <cowkit_originals/settings/UiSettings_qt.h>

#include <QDir>
#include <QFileInfo>
#include <QObject>
#include <QSettings>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QWidget>

using namespace cowkit::originals;

class Win7Test : public QObject {
   Q_OBJECT
   QTemporaryDir dir_;
   QString file( int n ) const
   {
      return QDir::toNativeSeparators( QFileInfo( dir_.filePath( QStringLiteral( "file%1.ace" ).arg( n ) ) ).absoluteFilePath() );
   }
   static QStringList saved()
   {
      return UiSettings::settings().value( QStringLiteral( "win7RecentAceFiles" ) ).toStringList();
   }
private slots:
   void initTestCase()
   {
      UiSettings::settings().remove( QStringLiteral( "win7RecentAceFiles" ) );
   }
   void recentFiles()
   {
      win7AddRecentAceFile_qt( nullptr );   // nothing happens
      win7AddRecentAceFile_qt( "" );
      QVERIFY( saved().isEmpty() );
      win7AddRecentAceFile_qt( file( 1 ).toLocal8Bit().constData() );
      win7AddRecentAceFile_qt( file( 2 ).toLocal8Bit().constData() );
      QCOMPARE( saved(), QStringList() << file( 2 ) << file( 1 ) );
      // again, in other letters: moves to the front, once
      win7AddRecentAceFile_qt( file( 1 ).toUpper().toLocal8Bit().constData() );
      QCOMPARE( saved().size(), 2 );
      QCOMPARE( saved().first().compare( file( 1 ), Qt::CaseInsensitive ), 0 );
      for( int n = 3; n <= 14; ++n )
         win7AddRecentAceFile_qt( file( n ).toLocal8Bit().constData() );
      QCOMPARE( saved().size(), 10 );
      QCOMPARE( saved().first(), file( 14 ) );
      QCOMPARE( saved().last(), file( 5 ) );
   }
   void windowAndTaskbar()
   {
      win7SetJumpList_qt( QStringLiteral( "Recent Test Files" ), QStringLiteral( "-open" ) );
      QWidget window;
      win7PrepareMainWindow_qt( &window );
      window.show();
      win7TaskbarBusy_qt( true );
      win7TaskbarBusy_qt( true );
      win7TaskbarBusy_qt( false );
      win7TaskbarBusy_qt( false );
      win7TaskbarBusy_qt( false );   // more "not busy" than "busy": still fine
      win7SetJumpList_qt( QStringLiteral( "Recent Files" ), QString() );
      win7AddRecentAceFile_qt( file( 15 ).toLocal8Bit().constData() );
      QCOMPARE( saved().first(), file( 15 ) );
   }
};

int runWin7Test( int argc, char** argv )
{
   Win7Test test;
   return QTest::qExec( &test, argc, argv );
}

#include "win7_test.moc"
