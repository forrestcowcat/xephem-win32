/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals/rhi_qt5: GPU drawing in widgets with Qt 5.15's QRhi, first written for Forrest
 * Cowcat's Qt port of Consed, where it was the port's own code; no Consed code and no Qt code is
 * in it.  It needs Qt 5.15.2 patched with not_cowkit's not_cowkit_qtbase/5.15.2 (public QRhi).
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
// rhiWidget_qt5_test.cpp -- a RhiWidgetQt5 per backend shows a picture made of
// colored bars (uploaded as a texture by the widget's own render()); what is on
// the screen is compared with it: after start, after a resize, with MSAA, and
// with HDR on a simulated display (white = peak = 80 nits: the same picture).
//   rhiWidget_qt5_test            "RHI_QT5 RESULT: PASS" or FAIL, exit code 0 / 1
// Direct3D 9 needs the bytecode in shaders/*.qsb: run dxbcForQsb_qt5 first.
#include "windowPixels_win.h"
#include <cowkit_originals/rhi_qt5/rhiWidget_qt5.h>
#ifdef COWKIT_RHI_QT5_HDR
#include <cowkit_originals/rhi_qt5/rhiHdr_qt5.h>
#endif
#include <QtGui/qrhi.h>
#include <QApplication>
#include <QElapsedTimer>
#include <QThread>
#include <cstdio>
#include <cmath>

using namespace cowkit::originals;

static QImage bars( const QSize& size )
{
   QImage image( size, QImage::Format_RGBA8888 );
   for( int y = 0; y < size.height(); ++y )
      for( int x = 0; x < size.width(); ++x )
         image.setPixel( x, y, qRgb( ( x / 7 * 37 ) & 255, ( y / 5 * 29 ) & 255, ( ( x + y ) / 11 * 53 ) & 255 ) );
   return image;
}

class BarsWidget : public RhiWidgetQt5 {
public:
   int nInitialized = 0;
   int nReleased = 0;
protected:
   void initialize( QRhiCommandBuffer* ) override { ++nInitialized; }
   void render( QRhiCommandBuffer* pCommandBuffer ) override
   {
      // cleared (so that MSAA resolves something), then the picture over it
      pCommandBuffer->beginPass( renderTarget(), QColor( 255, 0, 255 ), { 1.0f, 0 } );
      pCommandBuffer->endPass();
      QRhiResourceUpdateBatch* pUpdates = rhi()->nextResourceUpdateBatch();
      QImage image = bars( colorTexture()->pixelSize() );
      // an OpenGL framebuffer's rows go up
      if ( rhi()->isYUpInFramebuffer() ) image = image.mirrored();
      pUpdates->uploadTexture( colorTexture(), image );
      pCommandBuffer->resourceUpdate( pUpdates );
   }
   void releaseResources() override { ++nReleased; }
};

static int s_nBad = 0;
static int s_nLeftOut = 0;

static void wait( int nMs )
{
   QElapsedTimer timer;
   timer.start();
   while( timer.elapsed() < nMs ) { QApplication::processEvents(); QThread::msleep( 5 ); }
}

static bool bWine()
{
   return GetProcAddress( GetModuleHandleW( L"ntdll.dll" ), "wine_get_version" ) != nullptr;
}

static void check( const char* szWhat, BarsWidget& widget, bool bHdr )
{
   const QImage shown = windowPicture( reinterpret_cast<HWND>( widget.winId() ) );
   QImage wanted = bars( shown.size() ).convertToFormat( QImage::Format_ARGB32 );
   if ( bHdr && bWine() )   // Wine shows the linear values as they are
      for( int y = 0; y < wanted.height(); ++y )
         for( int x = 0; x < wanted.width(); ++x ) {
            const auto linear = []( int n ) {
               const double d = n / 255.0;
               return int( std::lround( 255.0 * ( d <= 0.04045 ? d / 12.92 : std::pow( ( d + 0.055 ) / 1.055, 2.4 ) ) ) );
            };
            const QRgb c = wanted.pixel( x, y );
            wanted.setPixel( x, y, qRgb( linear( qRed( c ) ), linear( qGreen( c ) ), linear( qBlue( c ) ) ) );
         }
   const int nDifferent = shown.isNull() ? -1 : nPixelsDifferent( wanted, shown, nullptr, bHdr ? 2 : 0 );
   const bool bGood = nDifferent == 0;
   if ( !bGood ) ++s_nBad;
   std::printf( "  %s  %s: %d x %d, %d pixels differ\n", bGood ? "ok  " : "FAIL", szWhat, shown.width(),
                shown.height(), nDifferent );
}

static void run( const char* szName, RhiWidgetQt5::Api api, int nSamples, bool bHdr )
{
   std::printf( "== %s\n", szName );
   BarsWidget widget;
   widget.setApi( api );
   widget.setSampleCount( nSamples );
   widget.setWindowFlag( Qt::WindowStaysOnTopHint );
#ifdef COWKIT_RHI_QT5_HDR
   RhiHdrSwitchQt5* pSwitch = nullptr;
   if ( bHdr ) {
      RhiHdrQt5::decide( true, false );
      pSwitch = new RhiHdrSwitchQt5( &widget );
      pSwitch->setUserOn( true );
   }
#endif
   widget.resize( 403, 257 );
   widget.move( 60, 60 );
   widget.show();
   wait( 900 );
   if ( widget.bFailed() ) {
      std::printf( "  --    not here: %s\n", qPrintable( widget.soFailure() ) );
      if ( api == RhiWidgetQt5::Api::Direct3D11 ) ++s_nBad;
      else ++s_nLeftOut;
      return;
   }
   check( "start", widget, bHdr );
   widget.resize( 531, 340 );
   widget.update();
   wait( 700 );
   check( "resized", widget, bHdr );
#ifdef COWKIT_RHI_QT5_HDR
   if ( bHdr ) {
      if ( !pSwitch->bHdrShown() ) { ++s_nBad; std::printf( "  FAIL  HDR is not on\n" ); }
      pSwitch->setUserOn( false );
      wait( 500 );
      check( "HDR off again", widget, false );
   }
#endif
   if ( !widget.nInitialized ) { ++s_nBad; std::printf( "  FAIL  initialize() was not called\n" ); }
}

int main( int argc, char** argv )
{
   qputenv( "QT_D3D11_SIMULATE_HDR", "80,80" );
   qputenv( "QT_FORCE_STDERR_LOGGING", "1" );
   QApplication app( argc, argv );
   run( "Direct3D 11", RhiWidgetQt5::Api::Direct3D11, 1, false );
   run( "Direct3D 11, 4 samples", RhiWidgetQt5::Api::Direct3D11, 4, false );
#ifdef COWKIT_RHI_QT5_D3D9
   run( "Direct3D 9", RhiWidgetQt5::Api::Direct3D9, 1, false );
#endif
   run( "OpenGL", RhiWidgetQt5::Api::OpenGL, 1, false );
#ifdef COWKIT_RHI_QT5_HDR
   run( "Direct3D 11, HDR (simulated display)", RhiWidgetQt5::Api::Direct3D11, 1, true );
#endif
   std::printf( "RHI_QT5 RESULT: %s, %d backend(s) left out\n", s_nBad ? "FAIL" : "PASS", s_nLeftOut );
   return s_nBad ? 1 : 0;
}
