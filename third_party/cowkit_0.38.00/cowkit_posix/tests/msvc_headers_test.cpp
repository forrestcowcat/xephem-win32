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
// msvc_headers_test.cpp -- CowKit 0.16.6: cowkit_posix/msvc (built with MSVC only; the test
// program is built with -FI msvcPosix.h and cowkit_posix/msvc on the include path, as a program
// that uses them).  What MinGW gives and MSVC lacks is there and behaves as MinGW's.

#include <unistd.h>
#include <strings.h>
#include <sys/stat.h>
#include <fcntl.h>

#include <QObject>
#include <QTemporaryDir>
#include <QTest>
#include <QElapsedTimer>
#include <io.h>

class MsvcHeadersTest : public QObject {
   Q_OBJECT
private slots:
   void types()
   {
      QCOMPARE( sizeof( off_t ), size_t( 8 ) );
      QCOMPARE( sizeof( ssize_t ), size_t( 8 ) );
      QVERIFY( sizeof( pid_t ) >= 4 );
      QCOMPARE( F_OK, 0 ); QCOMPARE( R_OK, 4 ); QCOMPARE( W_OK, 2 ); QCOMPARE( X_OK, 0 );
      QCOMPARE( STDIN_FILENO, 0 ); QCOMPARE( STDERR_FILENO, 2 );
      QCOMPARE( S_IRWXU, S_IRUSR | S_IWUSR | S_IXUSR );
   }
   void strings()
   {
      QCOMPARE( strcasecmp( "Consed", "CONSED" ), 0 );
      QVERIFY( strcasecmp( "a", "B" ) < 0 );
      QCOMPARE( strncasecmp( "Phrap", "PHRED", 3 ), 0 );
   }
   // a file past 4 GB: lseek / ftello with 64-bit offsets (sparse, nothing written in between)
   void bigOffsets()
   {
      QTemporaryDir dir;
      const QByteArray abPath = QFile::encodeName( dir.filePath( QStringLiteral( "big" ) ) );
      FILE* p = std::fopen( abPath.constData(), "wb" );
      QVERIFY( p );
      const off_t nFar = (off_t) 5 * 1024 * 1024 * 1024;
      QCOMPARE( fseeko( p, nFar, SEEK_SET ), 0 );
      QCOMPARE( ftello( p ), nFar );
      std::fclose( p );
      const int fd = _open( abPath.constData(), _O_RDWR | _O_BINARY );
      QVERIFY( fd >= 0 );
      QCOMPARE( lseek( fd, nFar, SEEK_SET ), nFar );
      QCOMPARE( ftruncate( fd, 10 ), 0 );
      QCOMPARE( lseek( fd, 0, SEEK_END ), (off_t) 10 );
      _close( fd );
   }
   void access()
   {
      QTemporaryDir dir;
      QCOMPARE( ::access( QFile::encodeName( dir.path() ).constData(), F_OK ), 0 );
      QVERIFY( ::access( QFile::encodeName( dir.filePath( QStringLiteral( "none" ) ) ).constData(), F_OK ) != 0 );
      QCOMPARE( ::access( QFile::encodeName( dir.path() ).constData(), X_OK ), 0 );   // (exists)
   }
   void sleeps()
   {
      QElapsedTimer t; t.start();
      QCOMPARE( usleep( 30000 ), 0 );
      QCOMPARE( sleep( 0 ), 0u );
      QVERIFY( t.elapsed() >= 25 );
   }
   void popenPclose()
   {
      FILE* p = popen( "echo cowkit", "r" );
      QVERIFY( p );
      char sz[ 64 ] = {};
      QVERIFY( std::fgets( sz, sizeof( sz ), p ) );
      QVERIFY( QByteArray( sz ).startsWith( "cowkit" ) );
      QCOMPARE( pclose( p ), 0 );
   }
};

int runMsvcHeadersTest( int argc, char** argv )
{
   MsvcHeadersTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "msvc_headers_test.moc"
