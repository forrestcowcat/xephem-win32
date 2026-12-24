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

#include <cowkit_originals/settings/UiSettings_qt.h>
#include <cowkit_originals/rhi/rhiPerfOverlay_qt.h>

#include <QApplication>
#include <QElapsedTimer>
#include <QFont>
#include <QFontMetrics>
#include <QObject>
#include <QTest>
#include <climits>

using cowkit::originals::PerfOverlayQt;

class PerfOverlayTest : public QObject {
   Q_OBJECT
private slots:
   void areaHeight()
   {
      const QFont font = QApplication::font();
      const int nLine = QFontMetrics( font ).height();
      QCOMPARE( PerfOverlayQt::nCornerAreaHeight( font, 1 ), nLine + 16 );
      QCOMPARE( PerfOverlayQt::nCornerAreaHeight( font, 4 ), 4 * nLine + 16 );
   }
   // a corner display drawn for a second: an image, remade twice a second
   void cornerFrames()
   {
      PerfOverlayQt overlay;
      overlay.setApiName( QStringLiteral( "OpenGL" ) );
      overlay.setHdr( false );
      overlay.setAreaSize( QSize( 800, 600 ) );
      bool bChanged = false;
      const QImage& image0 = overlay.image( bChanged );
      QVERIFY( !image0.isNull() );
      QElapsedTimer timer;
      timer.start();
      int nChanged = 0;
      while ( timer.elapsed() < 1200 ) {
         overlay.frame();
         overlay.image( bChanged );
         if ( bChanged ) ++nChanged;
         QTest::qWait( 16 );
      }
      QVERIFY2( nChanged >= 2, qPrintable( QString::number( nChanged ) ) );
      QVERIFY( !overlay.image( bChanged ).isNull() );
   }
   void lowAreaFewerLines()
   {
      PerfOverlayQt overlayTall, overlayLow;
      overlayTall.setApiName( QStringLiteral( "OpenGL" ) );
      overlayLow.setApiName( QStringLiteral( "OpenGL" ) );
      overlayTall.setAreaSize( QSize( 800, 600 ) );
      const QFont font = QApplication::font();
      overlayLow.setAreaSize( QSize( 800, PerfOverlayQt::nCornerAreaHeight( font, 2 ) ) );
      bool b;
      QVERIFY( overlayLow.image( b ).height() < overlayTall.image( b ).height() );
   }
   void modes()
   {
      PerfOverlayQt overlay;
      overlay.setApiName( QStringLiteral( "Direct3D 12" ) );
      overlay.setAreaSize( QSize( 800, 600 ) );
      bool b;
      overlay.image( b );
      QCOMPARE( overlay.mode(), PerfOverlayQt::modeShown_qt );
      overlay.setMode( PerfOverlayQt::modeHidden_qt, QPoint( INT_MIN, 0 ) );
      QCOMPARE( overlay.mode(), PerfOverlayQt::modeHidden_qt );
      QVERIFY( overlay.bAnimatingMode() );
      overlay.setMode( PerfOverlayQt::modeFloating_qt, QPoint( INT_MIN, 0 ) );
      QCOMPARE( overlay.mode(), PerfOverlayQt::modeFloating_qt );
      QVERIFY( !overlay.imageFloat().isNull() );
   }
   void gpuLoad()
   {
      const int n = cowkit::originals::GpuLoadQt::nPercent();
      QVERIFY( n == -1 || ( n >= 0 && n <= 100 ) );
   }
};

int runPerfOverlayTest( int argc, char** argv )
{
   PerfOverlayTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "perf_overlay_test.moc"
