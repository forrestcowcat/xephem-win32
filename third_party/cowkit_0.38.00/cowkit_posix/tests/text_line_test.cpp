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
// text_line_test.cpp -- CowKit 0.16.6: fgetsWithoutCarriageReturn (a file's "\r\n" lines read as
// "\n" lines on every system)

#include <cowkit_posix/stdio/textLine.h>

#include <QObject>
#include <QTemporaryFile>
#include <QTest>

namespace {

// every line fgetsWithoutCarriageReturn gives for the file's bytes, with a buffer of nSize
QList<QByteArray> lines( const QByteArray& abFile, int nSize )
{
   QTemporaryFile file;
   if ( !file.open() ) return {};
   file.write( abFile );
   file.close();
   FILE* p = std::fopen( QFile::encodeName( file.fileName() ).constData(), "rb" );
   QList<QByteArray> list;
   QByteArray ab( nSize, '\0' );
   while ( cowkit::posix::fgetsWithoutCarriageReturn( ab.data(), nSize, p ) ) list << QByteArray( ab.constData() );
   std::fclose( p );
   return list;
}

}   // namespace

class TextLineTest : public QObject {
   Q_OBJECT
private slots:
   void lines_data()
   {
      QTest::addColumn<QByteArray>( "abFile" );
      QTest::addColumn<QList<QByteArray>>( "expected" );
      QTest::newRow( "LF" ) << QByteArray( "AC\nGT\n" ) << QList<QByteArray>{ "AC\n", "GT\n" };
      QTest::newRow( "CRLF" ) << QByteArray( "AC\r\nGT\r\n" ) << QList<QByteArray>{ "AC\n", "GT\n" };
      QTest::newRow( "empty lines" ) << QByteArray( "\r\n\n\r\nA\r\n" ) << QList<QByteArray>{ "\n", "\n", "\n", "A\n" };
      QTest::newRow( "last line without end" ) << QByteArray( "AC\r\nGT" ) << QList<QByteArray>{ "AC\n", "GT" };
      QTest::newRow( "last line ends in CR" ) << QByteArray( "AC\r\nGT\r" ) << QList<QByteArray>{ "AC\n", "GT" };
      QTest::newRow( "CR inside" ) << QByteArray( "A\rC\r\n" ) << QList<QByteArray>{ "A\rC\n" };
      QTest::newRow( "CR CR LF" ) << QByteArray( "A\r\r\n" ) << QList<QByteArray>{ "A\r\n" };
      QTest::newRow( "nothing" ) << QByteArray() << QList<QByteArray>{};
   }
   void lines()
   {
      QFETCH( QByteArray, abFile );
      QFETCH( QList<QByteArray>, expected );
      QCOMPARE( ::lines( abFile, 200 ), expected );
   }
   // a line longer than the buffer comes in pieces, as with fgets; a piece ending in "\r" (the
   // "\n" still to come) loses it -- as Consed's: its parsers read whole lines
   void shortBuffer()
   {
      QCOMPARE( ::lines( QByteArray( "ABCDEFG\r\n" ), 4 ), ( QList<QByteArray>{ "ABC", "DEF", "G\n" } ) );
      QCOMPARE( ::lines( QByteArray( "ABC\r\n" ), 6 ), ( QList<QByteArray>{ "ABC\n" } ) );
      QCOMPARE( ::lines( QByteArray( "ABC\r\n" ), 5 ), ( QList<QByteArray>{ "ABC", "\n" } ) );
      QCOMPARE( ::lines( QByteArray( "AB\r\n" ), 4 ), ( QList<QByteArray>{ "AB", "\n" } ) );
   }
};

int runTextLineTest( int argc, char** argv )
{
   TextLineTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "text_line_test.moc"
