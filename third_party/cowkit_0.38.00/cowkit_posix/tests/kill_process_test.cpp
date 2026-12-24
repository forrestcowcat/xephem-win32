/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_posix: what POSIX / Unix gives a program and Windows does not (and the other way round),
 * written from scratch (first for Forrest Cowcat's Qt port of Consed, where it was the port's own
 * code; no Consed, MinGW or POSIX code is used). Names follow POSIX and the C library so that
 * ported code keeps its call sites. Uses only the C / C++ standard library and the system's own
 * API (Windows: windows.h).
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
// kill_process_test.cpp -- CowKit 0.16.6: killListOfProcessesAndDescendants (Windows only: a
// process tree -- cmd.exe that starts ping.exe -- is ended, the child too; skipped elsewhere)

#ifdef _WIN32
#include <cowkit_posix/process/killListOfProcessesAndDescendants.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#endif

#include <QObject>
#include <QProcess>
#include <QTest>

namespace {
#ifdef _WIN32
// the children of nPid now
QList<int> childPids( int nPid )
{
   QList<int> list;
   HANDLE h = CreateToolhelp32Snapshot( TH32CS_SNAPPROCESS, 0 );
   PROCESSENTRY32 e;
   e.dwSize = sizeof( e );
   if ( Process32First( h, &e ) )
      do { if ( (int) e.th32ParentProcessID == nPid && (int) e.th32ProcessID != nPid ) list << (int) e.th32ProcessID; } while ( Process32Next( h, &e ) );
   CloseHandle( h );
   return list;
}
bool bAlive( int nPid )
{
   HANDLE h = OpenProcess( SYNCHRONIZE, FALSE, (DWORD) nPid );
   if ( !h ) return false;
   const bool b = WaitForSingleObject( h, 0 ) == WAIT_TIMEOUT;
   CloseHandle( h );
   return b;
}
#endif
}   // namespace

class KillProcessTest : public QObject {
   Q_OBJECT
private slots:
   void tree()
   {
#ifndef _WIN32
      QSKIP( "Windows only" );
#else
      QProcess process;
      process.start( QStringLiteral( "cmd.exe" ), { QStringLiteral( "/c" ), QStringLiteral( "ping -n 60 127.0.0.1 > nul" ) } );
      QVERIFY( process.waitForStarted() );
      const int nPid = (int) process.processId();
      QTRY_VERIFY_WITH_TIMEOUT( !childPids( nPid ).isEmpty(), 10000 );   // ping started
      const QList<int> aChildren = childPids( nPid );
      cowkit::posix::killListOfProcessesAndDescendants( { nPid } );
      QVERIFY( process.waitForFinished( 10000 ) );
      for ( int n : aChildren ) QTRY_VERIFY_WITH_TIMEOUT( !bAlive( n ), 10000 );
#endif
   }
   // a pid that is not there: a line on stderr, nothing else
   void notThere()
   {
#ifndef _WIN32
      QSKIP( "Windows only" );
#else
      cowkit::posix::killListOfProcessesAndDescendants( { 0x7FFFFFF0 } );
      cowkit::posix::killListOfProcessesAndDescendants( {} );
#endif
   }
};

int runKillProcessTest( int argc, char** argv )
{
   KillProcessTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "kill_process_test.moc"
