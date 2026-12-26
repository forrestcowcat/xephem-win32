/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif: things Motif, Xt and Xlib give a program and Qt does not, written from scratch
 * (first for Forrest Cowcat's Qt port of Consed, where they were the port's own code; no Consed,
 * Motif or X code is used). Names are Motif's / X's own (XmDrawingArea, XSetFunction ...),
 * in namespace cowkit::motif, so that ported code keeps its call sites. Needs Qt (Widgets).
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
// fixed_fonts_test.cpp -- CowKit 0.16.4 (0.16.5: also a program's own font): XLoadQueryFont,
// and tools/bdf2ttf.py's fonts drawn as the bitmap.
//  - the built-in 9x15 and 7x13B: every letter compared pixel by pixel with X's own bitmaps
//    (fixed_fonts_bitmaps.h, from misc-fixed's BDFs, public domain);
//  - a test font made for CowKit (tests/data/cowkit_test_5x7.bdf, made into .ttf by
//    tools/make_test_font.py), added as a program adds its own: letters that start at the cell's
//    first column and letters that do not (i, ., |), and a height (7) that 1000 is not a multiple
//    of, so a wrong left side bearing or a width that is not whole pixels shows.

#include <cowkit_motif/Xlib/fixedFonts_qt.h>
#include "fixed_fonts_bitmaps.h"

#include <QFile>
#include <QFont>
#include <QFontDatabase>
#include <QFontInfo>
#include <QFontMetrics>
#include <QGlyphRun>
#include <QImage>
#include <QMap>
#include <QObject>
#include <QPainter>
#include <QRawFont>
#include <QTest>

using namespace cowkit::motif;

namespace {

const QString soFamily = QStringLiteral( "CowKit Test 5x7" );

QStringList rowsOf( const QImage& image )
{
   QStringList rows;
   for ( int y = 0; y < image.height(); ++y ) {
      QString so;
      for ( int x = 0; x < image.width(); ++x ) so += ( image.pixel( x, y ) & 0xFFFFFF ) == 0 ? '#' : '.';
      rows << so;
   }
   return rows;
}

// a letter drawn black on white in its cell, baseline at the ascent
QStringList drawn( const QFont& font, QChar c, int nWidth, int nHeight, int nAscent )
{
   QImage image( nWidth, nHeight, QImage::Format_RGB32 );
   image.fill( Qt::white );
   QPainter painter( &image );
   painter.setFont( font );
   painter.setPen( Qt::black );
   painter.drawText( 0, nAscent, QString( c ) );
   painter.end();
   return rowsOf( image );
}

// the same, the glyph drawn as it is (no text shaping)
QStringList drawnGlyph( const QFont& font, QChar c, int nWidth, int nHeight, int nAscent )
{
   const QRawFont raw = QRawFont::fromFont( font );
   QGlyphRun run;
   run.setRawFont( raw );
   run.setGlyphIndexes( raw.glyphIndexesForString( QString( c ) ) );
   run.setPositions( { QPointF( 0, 0 ) } );
   QImage image( nWidth, nHeight, QImage::Format_RGB32 );
   image.fill( Qt::white );
   QPainter painter( &image );
   painter.setPen( Qt::black );
   painter.drawGlyphRun( QPointF( 0, nAscent ), run );
   painter.end();
   return rowsOf( image );
}

// the BDF: cell size, ascent, and each letter's cell as '#' / '.' rows
struct Bdf { int nWidth = 0, nHeight = 0, nAscent = 0; QMap<int, QStringList> cells; };
Bdf readBdf( const QString& soPath )
{
   Bdf bdf;
   QFile file( soPath );
   if ( !file.open( QIODevice::ReadOnly ) ) return bdf;
   const QList<QByteArray> lines = file.readAll().split( '\n' );
   int nYOff = 0, nCode = -1, nBw = 0, nBh = 0, nBx = 0, nBy = 0, nRow = -1;
   QStringList cell;
   for ( const QByteArray& abLine : lines ) {
      const QList<QByteArray> w = abLine.trimmed().split( ' ' );
      if ( w[ 0 ] == "FONTBOUNDINGBOX" ) { bdf.nWidth = w[ 1 ].toInt(); bdf.nHeight = w[ 2 ].toInt(); nYOff = w[ 4 ].toInt(); bdf.nAscent = bdf.nHeight + nYOff; }
      else if ( w[ 0 ] == "ENCODING" ) nCode = w[ 1 ].toInt();
      else if ( w[ 0 ] == "BBX" ) { nBw = w[ 1 ].toInt(); nBh = w[ 2 ].toInt(); nBx = w[ 3 ].toInt(); nBy = w[ 4 ].toInt(); }
      else if ( w[ 0 ] == "BITMAP" ) { nRow = 0; cell = QStringList( QString( bdf.nWidth, '.' ) ); while ( cell.size() < bdf.nHeight ) cell << QString( bdf.nWidth, '.' ); }
      else if ( w[ 0 ] == "ENDCHAR" ) { bdf.cells[ nCode ] = cell; nRow = -1; }
      else if ( nRow >= 0 ) {
         const unsigned n = w[ 0 ].toUInt( nullptr, 16 );
         const int nBits = w[ 0 ].size() * 4;
         const int y = bdf.nAscent - ( nBy + nBh ) + nRow;
         for ( int b = 0; b < nBw; ++b )
            if ( ( n >> ( nBits - 1 - b ) ) & 1 ) cell[ y ][ nBx + b ] = '#';
         ++nRow;
      }
   }
   return bdf;
}

// a cell from fixed_fonts_bitmaps.h (first column in bit 0)
template<int N> QStringList cellOf( const unsigned short ( &ausRows )[ N ], int nWidth )
{
   QStringList list;
   for ( unsigned short us : ausRows ) {
      QString so;
      for ( int x = 0; x < nWidth; ++x ) so += ( us >> x ) & 1 ? '#' : '.';
      list << so;
   }
   return list;
}

}   // namespace

class FixedFontsTest : public QObject {
   Q_OBJECT
   Bdf bdf_;
private slots:
   void initTestCase()
   {
      bdf_ = readBdf( QStringLiteral( ":/cowkit/motif/tests/cowkit_test_5x7.bdf" ) );
      QCOMPARE( bdf_.nWidth, 5 ); QCOMPARE( bdf_.nHeight, 7 ); QCOMPARE( bdf_.nAscent, 6 );
      QCOMPARE( bdf_.cells.size(), 8 );
      // before the font is added: no such family.  (0.16.15: asked at 8 pixels, a size the tests
      // below do not use -- Qt 5 keeps its answer for a family and size in its font cache, and would
      // go on saying "no such family" at 7 pixels after the font is added; Qt 6 forgets it)
      QFont font( QStringLiteral( "unchanged" ) );
      QVERIFY( !XLoadQueryFont( soFamily, 8, font ) );
      QCOMPARE( font.family(), QStringLiteral( "unchanged" ) );
      const int nId = QFontDatabase::addApplicationFont( QStringLiteral( ":/cowkit/motif/tests/cowkit_test_5x7.ttf" ) );
      QVERIFY( nId >= 0 );
      QCOMPARE( QFontDatabase::applicationFontFamilies( nId ), QStringList( soFamily ) );
   }
   // ---- the built-in fonts
   void builtin9x15()
   {
      QFont font( QStringLiteral( "unchanged" ) );
      QVERIFY( XLoadQueryFont( "9x15", font ) );
      QCOMPARE( font.family(), QStringLiteral( "CowKit 9x15" ) );
      QCOMPARE( QFontInfo( font ).family(), QStringLiteral( "CowKit 9x15" ) );
      QCOMPARE( font.pixelSize(), 15 );
      QVERIFY( font.fixedPitch() );
      QVERIFY( !font.kerning() );
      QCOMPARE( int( font.styleStrategy() ), int( QFont::NoAntialias | QFont::NoFontMerging ) );
      const QFontMetrics fm( font );
      QCOMPARE( fm.ascent(), 12 );
      QCOMPARE( fm.descent(), 3 );
      for ( QChar c : QStringLiteral( "MiW.é " ) ) QCOMPARE( fm.horizontalAdvance( c ), 9 );
   }
   void builtin7x13B()
   {
      QFont font;
      QVERIFY( XLoadQueryFont( "7x13B", font ) );
      QCOMPARE( QFontInfo( font ).family(), QStringLiteral( "CowKit 7x13B" ) );
      QCOMPARE( font.pixelSize(), 13 );
      const QFontMetrics fm( font );
      QCOMPARE( fm.ascent(), 11 );
      QCOMPARE( fm.descent(), 2 );
      for ( QChar c : QStringLiteral( "MiW.é " ) ) QCOMPARE( fm.horizontalAdvance( c ), 7 );
   }
   // X's font names are not case sensitive; anything else: false, font unchanged
   void builtinNames()
   {
      QFont font;
      QVERIFY( XLoadQueryFont( "9X15", font ) );
      QCOMPARE( font.pixelSize(), 15 );
      QVERIFY( XLoadQueryFont( "7x13b", font ) );
      QCOMPARE( font.pixelSize(), 13 );
      const QFont fontBefore( QStringLiteral( "Before" ), 11 );
      for ( const char* sz : { "fixed", "9x15B", "6x13", "", " 9x15", "9x15 ", "-misc-fixed-medium-r-normal--15-*" } ) {
         font = fontBefore;
         QVERIFY2( !XLoadQueryFont( sz, font ), sz );
         QCOMPARE( font, fontBefore );
      }
      font = fontBefore;
      QVERIFY( !XLoadQueryFont( static_cast<const char*>( nullptr ), font ) );
      QCOMPARE( font, fontBefore );
   }
   // every letter (Latin-1: 32-126, 160-255) as X draws it
   void builtinLetters_data()
   {
      QTest::addColumn<int>( "nFont" );
      for ( int n = 0; n < nFixedFontBitmapsx9x15; ++n ) QTest::addRow( "9x15 %d", aFixedFontBitmapsx9x15[ n ].usCode ) << n;
      for ( int n = 0; n < nFixedFontBitmapsx7x13B; ++n ) QTest::addRow( "7x13B %d", aFixedFontBitmapsx7x13B[ n ].usCode ) << 1000 + n;
   }
   void builtinLetters()
   {
      QFETCH( int, nFont );
      QFont font;
      const bool b9 = nFont < 1000;
      QVERIFY( XLoadQueryFont( b9 ? "9x15" : "7x13B", font ) );
      const int* anCell = b9 ? nFixedFontCellx9x15 : nFixedFontCellx7x13B;
      const unsigned short usCode = b9 ? aFixedFontBitmapsx9x15[ nFont ].usCode : aFixedFontBitmapsx7x13B[ nFont - 1000 ].usCode;
      const QStringList expected = b9 ? cellOf( aFixedFontBitmapsx9x15[ nFont ].ausRows, anCell[ 0 ] )
                                      : cellOf( aFixedFontBitmapsx7x13B[ nFont - 1000 ].ausRows, anCell[ 0 ] );
      const QChar c( usCode );
      QCOMPARE( QFontMetrics( font ).horizontalAdvance( c ), anCell[ 0 ] );
      QCOMPARE( drawnGlyph( font, c, anCell[ 0 ], anCell[ 1 ], anCell[ 2 ] ), expected );
      if ( usCode != 0xAD )   // drawText leaves out a soft hyphen (shown only where a line breaks)
         QCOMPARE( drawn( font, c, anCell[ 0 ], anCell[ 1 ], anCell[ 2 ] ), expected );
   }
   // a line of text in each built-in font: each letter in its own cell, side by side
   void builtinLine_data()
   {
      QTest::addColumn<QByteArray>( "abName" );
      QTest::newRow( "9x15" ) << QByteArray( "9x15" );
      QTest::newRow( "7x13B" ) << QByteArray( "7x13B" );
   }
   void builtinLine()
   {
      QFETCH( QByteArray, abName );
      QFont font;
      QVERIFY( XLoadQueryFont( abName.constData(), font ) );
      const bool b9 = abName == "9x15";
      const int* anCell = b9 ? nFixedFontCellx9x15 : nFixedFontCellx7x13B;
      const QString so = QStringLiteral( "gg**aaccttAGAACATGCTCC iI.|Mé" );
      QImage image( anCell[ 0 ] * so.size(), anCell[ 1 ], QImage::Format_RGB32 );
      image.fill( Qt::white );
      QPainter painter( &image );
      painter.setFont( font );
      painter.setPen( Qt::black );
      painter.drawText( 0, anCell[ 2 ], so );
      painter.end();
      for ( int n = 0; n < so.size(); ++n )
         QCOMPARE( rowsOf( image.copy( anCell[ 0 ] * n, 0, anCell[ 0 ], anCell[ 1 ] ) ),
                   drawnGlyph( font, so[ n ], anCell[ 0 ], anCell[ 1 ], anCell[ 2 ] ) );
   }
   // ---- a program's own font (the test font)
   void font()
   {
      QFont font;
      QVERIFY( XLoadQueryFont( soFamily, 7, font ) );
      QCOMPARE( font.family(), soFamily );
      QCOMPARE( QFontInfo( font ).family(), soFamily );
      QCOMPARE( font.pixelSize(), 7 );
      QVERIFY( font.fixedPitch() );
      QVERIFY( !font.kerning() );
      QCOMPARE( int( font.styleStrategy() ), int( QFont::NoAntialias | QFont::NoFontMerging ) );
      QCOMPARE( font.styleHint(), QFont::TypeWriter );
      const QFontMetrics fm( font );
      QCOMPARE( fm.ascent(), 6 );
      QCOMPARE( fm.descent(), 1 );
      for ( QChar c : QStringLiteral( "AiM.|" ) ) QCOMPARE( fm.horizontalAdvance( c ), 5 );
      // the family's name is not case sensitive (as Consed's check)
      QVERIFY( XLoadQueryFont( soFamily.toLower(), 7, font ) );
   }
   void unknownFamily()
   {
      const QFont fontBefore( QStringLiteral( "Before" ), 11 );
      for ( const QString& so : { QStringLiteral( "No Such Font 9x15" ), QStringLiteral( "" ), QStringLiteral( "CowKit Test" ) } ) {
         QFont font = fontBefore;
         QVERIFY2( !XLoadQueryFont( so, 15, font ), qPrintable( so ) );
         QCOMPARE( font, fontBefore );
      }
   }
   // every letter as the bitmap, also those that do not start at the cell's first column
   void allLetters_data()
   {
      QTest::addColumn<int>( "nCode" );
      for ( auto it = bdf_.cells.cbegin(); it != bdf_.cells.cend(); ++it ) QTest::addRow( "%d", it.key() ) << it.key();
   }
   void allLetters()
   {
      QFETCH( int, nCode );
      QFont font;
      QVERIFY( XLoadQueryFont( soFamily, 7, font ) );
      const QChar c( nCode );
      QCOMPARE( drawnGlyph( font, c, 5, 7, 6 ), bdf_.cells[ nCode ] );
      QCOMPARE( drawn( font, c, 5, 7, 6 ), bdf_.cells[ nCode ] );
   }
   // a line of text: each letter in its own cell, side by side
   void line()
   {
      QFont font;
      QVERIFY( XLoadQueryFont( soFamily, 7, font ) );
      const QString so = QStringLiteral( "AiMg.|# A" );
      QImage image( 5 * so.size(), 7, QImage::Format_RGB32 );
      image.fill( Qt::white );
      QPainter painter( &image );
      painter.setFont( font );
      painter.setPen( Qt::black );
      painter.drawText( 0, 6, so );
      painter.end();
      for ( int n = 0; n < so.size(); ++n )
         QCOMPARE( rowsOf( image.copy( 5 * n, 0, 5, 7 ) ), bdf_.cells[ so[ n ].unicode() ] );
   }
};

int runFixedFontsTest( int argc, char** argv )
{
   FixedFontsTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "fixed_fonts_test.moc"
