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
// gc_test.cpp -- CowKit 0.16.4: XSetFunction (Xlib's GXcopy / GXxor on a QPainter)

#include <cowkit_motif/Xlib/GC_qt.h>

#include <QImage>
#include <QObject>
#include <QPainter>
#include <QTest>

using namespace cowkit::motif;

class GCTest : public QObject {
   Q_OBJECT
   static QImage start()
   {
      QImage image( 40, 30, QImage::Format_RGB32 );
      image.fill( QColor( 0x12, 0x34, 0x56 ) );
      QPainter painter( &image );
      painter.fillRect( 10, 0, 10, 30, QColor( 0xF0, 0x0F, 0xAA ) );
      return image;
   }
private slots:
   void values()
   {
      QCOMPARE( int( GXcopy ), 3 );   // X.h
      QCOMPARE( int( GXxor ), 6 );
   }
   // GXxor: each pixel XOR the colour; drawn twice, the picture is back
   void xorTwice()
   {
      const QImage image0 = start();
      QImage image = image0;
      for ( int nTime = 0; nTime < 2; ++nTime ) {
         QPainter painter( &image );
         QVERIFY( XSetFunction( painter, GXxor ) );
         QCOMPARE( painter.compositionMode(), QPainter::RasterOp_SourceXorDestination );
         painter.fillRect( 5, 5, 20, 10, QColor( 0x0F, 0xF0, 0x01 ) );
         painter.end();
         if ( nTime == 0 ) {
            QCOMPARE( image.pixel( 6, 6 ) & 0xFFFFFF, ( 0x123456u ^ 0x0FF001u ) );
            QCOMPARE( image.pixel( 12, 6 ) & 0xFFFFFF, ( 0xF00FAAu ^ 0x0FF001u ) );
            QCOMPARE( image.pixel( 30, 20 ), image0.pixel( 30, 20 ) );   // outside
         }
      }
      QCOMPARE( image, image0 );
   }
   void copy()
   {
      QImage image = start();
      QPainter painter( &image );
      painter.setCompositionMode( QPainter::RasterOp_SourceXorDestination );
      QVERIFY( XSetFunction( painter, GXcopy ) );
      QCOMPARE( painter.compositionMode(), QPainter::CompositionMode_SourceOver );
      painter.fillRect( 5, 5, 20, 10, QColor( 0x0F, 0xF0, 0x01 ) );
      painter.end();
      QCOMPARE( image.pixel( 12, 6 ) & 0xFFFFFF, 0x0FF001u );
   }
   // any other function: false, nothing changed
   void others()
   {
      QImage image = start();
      QPainter painter( &image );
      painter.setCompositionMode( QPainter::CompositionMode_Multiply );
      for ( int n : { 0, 1, 2, 4, 5, 7, 15, -1, 100 } ) {
         QVERIFY( !XSetFunction( painter, n ) );
         QCOMPARE( painter.compositionMode(), QPainter::CompositionMode_Multiply );
      }
   }
};

int runGCTest( int argc, char** argv )
{
   GCTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "gc_test.moc"
