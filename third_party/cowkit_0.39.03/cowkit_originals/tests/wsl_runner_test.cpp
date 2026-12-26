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
// wsl_runner_test.cpp -- CowKit 0.16.8: WslRunner (commands run in WSL from a Windows Qt program).
// On Linux a stand-in wsl.exe (a shell script on the PATH, which does what the real one does inside
// the distribution: "wsl.exe --exec bash -c CMD" starts bash itself; without --exec the command
// line goes through the default shell first -- 0.37.5, it ran bash itself there too, and so missed
// what the real one did to $ and ` in the arguments) lets every function run: the
// quoting of the arguments, the exit code, stdout / stderr, the time limit, the tools folder on
// the PATH, DISPLAY, the detached launch.  On Windows: the path conversion always; the commands
// only when the real WSL answers (otherwise skipped); the tools-folder tests need files in the WSL
// home and run on Linux only.

#include <cowkit_originals/process/WslRunner_qt.h>

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QObject>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using cowkit::originals::WslRunner;

namespace {

void writeScript( const QString& so, const QByteArray& ab )
{
   QDir().mkpath( QFileInfo( so ).path() );
   QFile f( so );
   if ( f.open( QIODevice::WriteOnly ) ) f.write( ab );
   f.setPermissions( QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner );
}

}   // namespace

class WslRunnerTest : public QObject {
   Q_OBJECT
   QTemporaryDir dir_;
   QByteArray abPath_, abHome_, abDisplay_;
   bool bHadDisplay_ = false;
   bool bFake_ = false;   // the stand-in wsl.exe is in use (Linux)
private slots:
   void initTestCase()
   {
      abPath_ = qgetenv( "PATH" );
      abHome_ = qgetenv( "HOME" );
      bHadDisplay_ = qEnvironmentVariableIsSet( "DISPLAY" );
      abDisplay_ = qgetenv( "DISPLAY" );
#ifndef _WIN32
      writeScript( dir_.filePath( QStringLiteral( "bin/wsl.exe" ) ),
                   "#!/bin/bash\n"
                   "# stand-in for wsl.exe: --exec starts the program; without it the command line, quoted\n"
                   "# as QProcess quotes it on Windows, goes to the default shell\n"
                   "if [ \"$1\" = --exec ]; then shift; exec \"$@\"; fi\n"
                   "line=\n"
                   "for a in \"$@\"; do a=${a//\\\"/\\\\\\\"}; line=\"$line \\\"$a\\\"\"; done\n"
                   "exec bash -c \"$line\"\n" );
      writeScript( dir_.filePath( QStringLiteral( "home/tools/cowkit_wsl_test_tool" ) ), "#!/bin/sh\necho tool:$1\n" );
      writeScript( dir_.filePath( QStringLiteral( "home/other/cowkit_wsl_other_tool" ) ), "#!/bin/sh\necho other\n" );
      qputenv( "PATH", dir_.filePath( QStringLiteral( "bin" ) ).toLocal8Bit() + ":" + abPath_ );
      qputenv( "HOME", dir_.filePath( QStringLiteral( "home" ) ).toLocal8Bit() );
      bFake_ = true;
#endif
   }
   void cleanupTestCase()
   {
      qputenv( "PATH", abPath_ );
      qputenv( "HOME", abHome_ );
      if ( bHadDisplay_ ) qputenv( "DISPLAY", abDisplay_ ); else qunsetenv( "DISPLAY" );
      WslRunner::setToolsFolder( QStringLiteral( "/tools" ) );
   }
   void init() { WslRunner::setToolsFolder( QStringLiteral( "/tools" ) ); }

   // Windows paths to WSL paths: drive letters, backslashes, the \\wsl.localhost\ and \\wsl$\ shares
   void windowsPathToWsl_data()
   {
      QTest::addColumn<QString>( "soIn" );
      QTest::addColumn<QString>( "soOut" );
      QTest::newRow( "drive" ) << "C:\\Users\\x\\edit_dir\\y.ace" << "/mnt/c/Users/x/edit_dir/y.ace";
      QTest::newRow( "slashes" ) << "D:/data/a b" << "/mnt/d/data/a b";
      QTest::newRow( "drive only" ) << "E:" << "/mnt/e";
      QTest::newRow( "drive root" ) << "Z:\\" << "/mnt/z/";
      QTest::newRow( "wsl.localhost" ) << "\\\\wsl.localhost\\Ubuntu\\home\\u\\f.ace" << "/home/u/f.ace";
      QTest::newRow( "wsl.localhost case" ) << "//WSL.LOCALHOST/Ubuntu-24.04/root" << "/root";
      QTest::newRow( "wsl$" ) << "\\\\wsl$\\Debian\\tmp" << "/tmp";
      QTest::newRow( "share only" ) << "\\\\wsl$\\Debian" << "/";
      QTest::newRow( "relative" ) << "edit_dir\\y.ace" << "edit_dir/y.ace";
      QTest::newRow( "other share" ) << "\\\\server\\share\\x" << "//server/share/x";
      QTest::newRow( "empty" ) << "" << "";
      QTest::newRow( "non-ASCII" ) << QString::fromUtf8( "C:\\猫\\é.ace" ) << QString::fromUtf8( "/mnt/c/猫/é.ace" );
   }
   void windowsPathToWsl()
   {
      QFETCH( QString, soIn );
      QFETCH( QString, soOut );
      QCOMPARE( WslRunner::soWindowsPathToWsl( soIn ), soOut );
   }

   void toolsFolderSetting()
   {
      QCOMPARE( WslRunner::soToolsFolder(), QStringLiteral( "/tools" ) );
      WslRunner::setToolsFolder( QStringLiteral( "/myapp/bin" ) );
      QCOMPARE( WslRunner::soToolsFolder(), QStringLiteral( "/myapp/bin" ) );
   }

   // every argument reaches the command as it was given (single quotes, spaces, $, `, ", \, newlines)
   void argumentsArrive()
   {
      if ( !bFake_ && !WslRunner::bIsWslAvailable() ) QSKIP( "no WSL answers on this machine" );
      const QStringList aArgs = { "plain", "two words", "it's", "$HOME", "`date`", "\"q\"", "back\\slash",
                                  "semi;colon", "*", "", QString::fromUtf8( "猫" ) };
      QString soOut, soErr;
      QVERIFY( WslRunner::bRunCommand( QStringLiteral( "printf '[%s]\\n'" ), aArgs, soOut, soErr ) );
      QString soExpected;
      for ( const QString& so : aArgs ) soExpected += "[" + so + "]\n";
      QCOMPARE( soOut, soExpected );
      QCOMPARE( soErr, QString() );
   }

   void exitCodeAndStderr()
   {
      if ( !bFake_ && !WslRunner::bIsWslAvailable() ) QSKIP( "no WSL answers on this machine" );
      QString soOut, soErr;
      QVERIFY( !WslRunner::bRunCommand( QStringLiteral( "echo out; echo err 1>&2; exit 3" ), {}, soOut, soErr ) );
      QCOMPARE( soOut, QStringLiteral( "out\n" ) );
      QCOMPARE( soErr, QStringLiteral( "err\n" ) );
      QVERIFY( WslRunner::bRunCommand( QStringLiteral( "true" ), {}, soOut, soErr ) );
   }

   // over the time limit: false, the message, and back soon (the process is killed and waited for)
   void timeLimit()
   {
      if ( !bFake_ && !WslRunner::bIsWslAvailable() ) QSKIP( "no WSL answers on this machine" );
      QString soOut, soErr;
      QElapsedTimer timer;
      timer.start();
      QVERIFY( !WslRunner::bRunCommand( QStringLiteral( "sleep" ), { "20" }, soOut, soErr, 300 ) );
      QCOMPARE( soErr, QStringLiteral( "Command timed out after 300 ms." ) );
      QVERIFY2( timer.elapsed() < 5000, qPrintable( QString::number( timer.elapsed() ) ) );
   }

   void wslAvailable()
   {
      if ( !bFake_ ) QSKIP( "only with the stand-in wsl.exe (Linux)" );
      QVERIFY( WslRunner::bIsWslAvailable() );
   }

   // no wsl.exe at all: false and the message, for every function
   void noWsl()
   {
      if ( !bFake_ ) QSKIP( "only with the stand-in wsl.exe (Linux)" );
      qputenv( "PATH", dir_.filePath( QStringLiteral( "nothing_here" ) ).toLocal8Bit() );
      QString soOut, soErr, soLaunchErr;
      const bool bRun = WslRunner::bRunCommand( QStringLiteral( "true" ), {}, soOut, soErr );
      const bool bAvailable = WslRunner::bIsWslAvailable();
      const bool bTool = WslRunner::bCheckToolExists( QStringLiteral( "sh" ) );
      const bool bLaunch = WslRunner::bLaunchGuiApp( QStringLiteral( "true" ), {}, QStringLiteral( ":0" ), soLaunchErr );
      qputenv( "PATH", dir_.filePath( QStringLiteral( "bin" ) ).toLocal8Bit() + ":" + abPath_ );
      QVERIFY( !bRun );
      QCOMPARE( soErr, QStringLiteral( "Could not start wsl.exe -- is WSL installed on this machine?" ) );
      QVERIFY( !bAvailable );
      QVERIFY( !bTool );
      QVERIFY( !bLaunch );
      QCOMPARE( soLaunchErr, QStringLiteral( "Could not start wsl.exe -- is WSL installed on this machine?" ) );
   }

   // the tools folder under $HOME is on every command's PATH; another folder once set
   void toolsFolderOnPath()
   {
      if ( !bFake_ ) QSKIP( "needs files in the WSL home (Linux stand-in only)" );
      QVERIFY( WslRunner::bCheckToolExists( QStringLiteral( "cowkit_wsl_test_tool" ) ) );
      QVERIFY( !WslRunner::bCheckToolExists( QStringLiteral( "cowkit_wsl_other_tool" ) ) );
      QVERIFY( !WslRunner::bCheckToolExists( QStringLiteral( "cowkit_no_such_tool" ) ) );
      QString soOut, soErr;
      QVERIFY( WslRunner::bRunCommand( QStringLiteral( "cowkit_wsl_test_tool" ), { "a b" }, soOut, soErr ) );
      QCOMPARE( soOut, QStringLiteral( "tool:a b\n" ) );
      WslRunner::setToolsFolder( QStringLiteral( "/other" ) );
      QVERIFY( WslRunner::bCheckToolExists( QStringLiteral( "cowkit_wsl_other_tool" ) ) );
      QVERIFY( !WslRunner::bCheckToolExists( QStringLiteral( "cowkit_wsl_test_tool" ) ) );
      // a full path is found too (command -v)
      QVERIFY( WslRunner::bCheckToolExists( dir_.filePath( QStringLiteral( "home/tools/cowkit_wsl_test_tool" ) ) ) );
   }

   // DISPLAY: kept when set, :0 when not (bRunCommand); the caller's value (bLaunchGuiApp)
   void display()
   {
      if ( !bFake_ ) QSKIP( "only with the stand-in wsl.exe (Linux)" );
      QString soOut, soErr;
      qunsetenv( "DISPLAY" );
      QVERIFY( WslRunner::bRunCommand( QStringLiteral( "printenv DISPLAY" ), {}, soOut, soErr ) );
      QCOMPARE( soOut, QStringLiteral( ":0\n" ) );
      qputenv( "DISPLAY", ":7" );
      QVERIFY( WslRunner::bRunCommand( QStringLiteral( "printenv DISPLAY" ), {}, soOut, soErr ) );
      QCOMPARE( soOut, QStringLiteral( ":7\n" ) );
      const QString soFile = dir_.filePath( QStringLiteral( "launched.txt" ) );
      QString soLaunchErr;
      WslRunner::setToolsFolder( QStringLiteral( "/odd%2folder" ) );   // a "%2" in the folder is not the display
      QVERIFY( WslRunner::bLaunchGuiApp( QStringLiteral( "echo \"$DISPLAY|$PATH\" >" ), { soFile },
                                         QStringLiteral( "192.168.1.5:0.0" ), soLaunchErr ) );
      QTRY_VERIFY( QFile( soFile ).size() > 0 );
      QFile f( soFile );
      QVERIFY( f.open( QIODevice::ReadOnly ) );
      const QString so = QString::fromUtf8( f.readAll() ).trimmed();
      QVERIFY2( so.startsWith( QStringLiteral( "192.168.1.5:0.0|" ) ), qPrintable( so ) );
      QVERIFY2( so.endsWith( dir_.filePath( QStringLiteral( "home/odd%2folder" ) ) ), qPrintable( so ) );
      QCOMPARE( soLaunchErr, QString() );
   }

   // xset q answers only with a working X display: a stand-in xset in the tools folder
   void x11()
   {
      if ( !bFake_ ) QSKIP( "only with the stand-in wsl.exe (Linux)" );
      if ( !QStandardPaths::findExecutable( QStringLiteral( "xset" ) ).isEmpty() ) QSKIP( "this machine has its own xset (found before the tools folder)" );
      QVERIFY( !WslRunner::bIsX11Available() );
      writeScript( dir_.filePath( QStringLiteral( "home/tools/xset" ) ), "#!/bin/sh\n[ \"$1\" = q ]\n" );
      QVERIFY( WslRunner::bIsX11Available() );
      QFile::remove( dir_.filePath( QStringLiteral( "home/tools/xset" ) ) );
   }
};

int runWslRunnerTest( int argc, char** argv )
{
   WslRunnerTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "wsl_runner_test.moc"
