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
// app_home_test.cpp -- CowKit 0.16.6: appHomeAppDataStartup (the program's home folder copied into
// the user's profile at the first start), with the two test folders instead of %LOCALAPPDATA% and
// the program's folder

#include <cowkit_originals/app/appHomeAppData.h>

#include <QDir>
#include <QFile>
#include <QObject>
#include <QTemporaryDir>
#include <QTest>

using cowkit::originals::AppHomeConfig;

namespace {

void writeFile( const QString& so, const QByteArray& ab )
{
   QDir().mkpath( QFileInfo( so ).path() );
   QFile f( so );
   if ( f.open( QIODevice::WriteOnly ) ) f.write( ab );
}
QByteArray readFile( const QString& so )
{
   QFile f( so );
   return f.open( QIODevice::ReadOnly ) ? f.readAll() : QByteArray( "(none)" );
}

}   // namespace

class AppHomeTest : public QObject {
   Q_OBJECT
   QTemporaryDir dir_;
   AppHomeConfig config_;
   QByteArray abPathBefore_;
   QString profile() const { return dir_.filePath( QStringLiteral( "appdata/test_home" ) ); }
private slots:
   void initTestCase()
   {
      abPathBefore_ = qgetenv( "PATH" );
      config_.soFolderName = "test_home";
      config_.soHomeVariable = "COWKIT_TEST_HOME";
      config_.aFileVariables = { { "COWKIT_TEST_PAR", "lib/par.dat" } };
      config_.soLogPrefix = "cowkittest";
      // (0.37.4: as Windows gives LOCALAPPDATA, with its own separators)
      config_.soProfileFolderForTest = QDir::toNativeSeparators( dir_.filePath( QStringLiteral( "appdata" ) ) ).toStdString();
      config_.soProgramFolderForTest = QDir::toNativeSeparators( dir_.filePath( QStringLiteral( "exe" ) ) ).toStdString();
      QDir().mkpath( dir_.filePath( QStringLiteral( "appdata" ) ) );
      writeFile( dir_.filePath( QStringLiteral( "exe/test_home/bin/tool" ) ), "tool" );
      writeFile( dir_.filePath( QStringLiteral( "exe/test_home/lib/par.dat" ) ), "master par" );
   }
   void init()
   {
      qunsetenv( "COWKIT_TEST_HOME" );
      qunsetenv( "COWKIT_TEST_PAR" );
      qputenv( "PATH", abPathBefore_ );
   }
   void cleanupTestCase() { qputenv( "PATH", abPathBefore_ ); qunsetenv( "COWKIT_TEST_HOME" ); qunsetenv( "COWKIT_TEST_PAR" ); }
   // the first start: copied, and the variables point at the copy
   void firstStart()
   {
      cowkit::originals::appHomeAppDataStartup( config_ );
      QCOMPARE( readFile( profile() + "/bin/tool" ), QByteArray( "tool" ) );
      QCOMPARE( qgetenv( "COWKIT_TEST_HOME" ), QFile::encodeName( QDir::toNativeSeparators( profile() ) ) );
      QVERIFY( qgetenv( "PATH" ).startsWith( QFile::encodeName( QDir::toNativeSeparators( profile() + "/bin" ) ) ) );
      QVERIFY( qgetenv( "PATH" ).endsWith( abPathBefore_ ) );
      QCOMPARE( qgetenv( "COWKIT_TEST_PAR" ), QFile::encodeName( QDir::toNativeSeparators( profile() + "/lib/par.dat" ) ) );
   }
   // the next start: the copy is used, an edited file kept
   void nextStart()
   {
      writeFile( profile() + "/lib/par.dat", "edited" );
      cowkit::originals::appHomeAppDataStartup( config_ );
      QCOMPARE( readFile( profile() + "/lib/par.dat" ), QByteArray( "edited" ) );
      QCOMPARE( qgetenv( "COWKIT_TEST_HOME" ), QFile::encodeName( QDir::toNativeSeparators( profile() ) ) );
   }
   // the user's own setting wins; a variable already set is left alone
   void usersChoice()
   {
      qputenv( "COWKIT_TEST_HOME", dir_.path().toUtf8() );
      cowkit::originals::appHomeAppDataStartup( config_ );
      QCOMPARE( qgetenv( "COWKIT_TEST_HOME" ), dir_.path().toUtf8() );
      QCOMPARE( qgetenv( "PATH" ), abPathBefore_ );
      qputenv( "COWKIT_TEST_HOME", "/no/such/folder" );   // set, but not there: the profile copy
      qputenv( "COWKIT_TEST_PAR", "/mine.dat" );
      cowkit::originals::appHomeAppDataStartup( config_ );
      QCOMPARE( qgetenv( "COWKIT_TEST_HOME" ), QFile::encodeName( QDir::toNativeSeparators( profile() ) ) );
      QCOMPARE( qgetenv( "COWKIT_TEST_PAR" ), QByteArray( "/mine.dat" ) );
   }
   // no master copy and no profile copy: nothing
   void nothingToDo()
   {
      AppHomeConfig c = config_;
      c.soFolderName = "other_home";
      cowkit::originals::appHomeAppDataStartup( c );
      QVERIFY( qgetenv( "COWKIT_TEST_HOME" ).isEmpty() );
      QCOMPARE( qgetenv( "PATH" ), abPathBefore_ );
      QVERIFY( !QFileInfo::exists( dir_.filePath( QStringLiteral( "appdata/other_home" ) ) ) );
#ifndef _WIN32
      c = config_;   // no test folders, not Windows: nothing
      c.soProfileFolderForTest.clear();
      cowkit::originals::appHomeAppDataStartup( c );
      QVERIFY( qgetenv( "COWKIT_TEST_HOME" ).isEmpty() );
#endif
   }
};

int runAppHomeTest( int argc, char** argv )
{
   AppHomeTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "app_home_test.moc"
