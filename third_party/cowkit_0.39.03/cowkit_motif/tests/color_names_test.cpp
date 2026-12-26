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
// color_names_test.cpp -- CowKit 0.16.3: x11ColorNames_qt (X11's color names as XAllocNamedColor
// looked them up)

#include <cowkit_motif/Xlib/x11ColorNames_qt.h>

#include <QObject>
#include <QTest>

using namespace cowkit::motif;

class ColorNamesTest : public QObject {
   Q_OBJECT
private slots:
   void table()
   {
      int n = 0;
      for( ; ax11NamedColors[ n ].szName; ++n ) {
         // lower case, no spaces, sorted, no name twice
         const QByteArray ab( ax11NamedColors[ n ].szName );
         QCOMPARE( ab.toLower(), ab );
         QVERIFY( !ab.contains( ' ' ) );
         if ( n > 0 ) QVERIFY( qstrcmp( ax11NamedColors[ n - 1 ].szName, ab.constData() ) < 0 );
      }
      QCOMPARE( n, 658 );   // X.Org rgb.txt, lower case, spaces removed, each name once
   }
   void knownNames()
   {
      QColor c;
      QVERIFY( XParseColor( "Grey77", c ) );        QCOMPARE( c, QColor( 196, 196, 196 ) );
      QVERIFY( XParseColor( "navy blue", c ) );     QCOMPARE( c, QColor( 0, 0, 128 ) );
      QVERIFY( XParseColor( "NavyBlue", c ) );      QCOMPARE( c, QColor( 0, 0, 128 ) );
      QVERIFY( XParseColor( "dark orange", c ) );   QCOMPARE( c, QColor( 255, 140, 0 ) );
      // X11's gray is 190 (CSS's is 128): the X11 table wins
      QVERIFY( XParseColor( "gray", c ) );          QCOMPARE( c, QColor( 190, 190, 190 ) );
      QVERIFY( XParseColor( "#12ab9F", c ) );       QCOMPARE( c, QColor( 0x12, 0xab, 0x9f ) );
   }
   void unknownNames()
   {
      QColor c;
      QVERIFY( !XParseColor( nullptr, c ) );
      QVERIFY( !XParseColor( "no such colour", c ) );
      QVERIFY( !XParseColor( "#12ab9", c ) );
   }
};

int runColorNamesTest( int argc, char** argv )
{
   ColorNamesTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "color_names_test.moc"
