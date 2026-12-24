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
// windowPixels_win.cpp -- see windowPixels_win.h.
#include "windowPixels_win.h"
#include <algorithm>
#include <cstdlib>

namespace cowkit::originals {

QImage windowPicture( HWND hwnd )
{
   RECT rect = {};
   POINT point = { 0, 0 };
   GetClientRect( hwnd, &rect );
   ClientToScreen( hwnd, &point );
   const int nWidth = rect.right;
   const int nHeight = rect.bottom;
   if ( nWidth <= 0 || nHeight <= 0 ) return QImage();
   QImage image( nWidth, nHeight, QImage::Format_RGB32 );
   HDC hdcScreen = GetDC( nullptr );
   HDC hdc = CreateCompatibleDC( hdcScreen );
   HBITMAP hBitmap = CreateCompatibleBitmap( hdcScreen, nWidth, nHeight );
   HGDIOBJ hOld = SelectObject( hdc, hBitmap );
   BitBlt( hdc, 0, 0, nWidth, nHeight, hdcScreen, point.x, point.y, SRCCOPY | CAPTUREBLT );
   SelectObject( hdc, hOld );
   BITMAPINFO info = {};
   info.bmiHeader.biSize = sizeof( BITMAPINFOHEADER );
   info.bmiHeader.biWidth = nWidth;
   info.bmiHeader.biHeight = -nHeight;
   info.bmiHeader.biPlanes = 1;
   info.bmiHeader.biBitCount = 32;
   info.bmiHeader.biCompression = BI_RGB;
   GetDIBits( hdc, hBitmap, 0, UINT( nHeight ), image.bits(), &info, DIB_RGB_COLORS );
   DeleteObject( hBitmap );
   DeleteDC( hdc );
   ReleaseDC( nullptr, hdcScreen );
   // alpha 0: not this window's own pixels, so not compared:
   // the program's other windows in front of it, with Windows' shadow around them;
   // a menu's own right and bottom edge (its shadow lies in its window)
   QImage marked = image.convertToFormat( QImage::Format_ARGB32 );
   for( int y = 0; y < nHeight; ++y ) {
      QRgb* pLine = reinterpret_cast<QRgb*>( marked.scanLine( y ) );
      for( int x = 0; x < nWidth; ++x ) pLine[ x ] |= 0xff000000u;
   }
   const auto notCompared = [&]( int nLeft, int nTop, int nRight, int nBottom ) {
      for( int y = std::max( nTop, 0 ); y < std::min( nBottom, nHeight ); ++y ) {
         QRgb* pLine = reinterpret_cast<QRgb*>( marked.scanLine( y ) );
         for( int x = std::max( nLeft, 0 ); x < std::min( nRight, nWidth ); ++x ) pLine[ x ] &= 0x00ffffffu;
      }
   };
   DWORD nProcess = 0;
   GetWindowThreadProcessId( hwnd, &nProcess );
   for( HWND h = GetWindow( hwnd, GW_HWNDPREV ); h; h = GetWindow( h, GW_HWNDPREV ) ) {
      DWORD nOther = 0;
      GetWindowThreadProcessId( h, &nOther );
      if ( nOther != nProcess || !IsWindowVisible( h ) ) continue;
      RECT other = {};
      GetWindowRect( h, &other );
      const int nShadow = 24;
      notCompared( int( other.left - point.x ) - nShadow, int( other.top - point.y ) - nShadow,
                   int( other.right - point.x ) + nShadow, int( other.bottom - point.y ) + nShadow );
   }
   if ( ( GetWindowLongW( hwnd, GWL_STYLE ) & WS_CAPTION ) != WS_CAPTION ) {
      notCompared( nWidth - 6, 0, nWidth, nHeight );
      notCompared( 0, nHeight - 6, nWidth, nHeight );
   }
   return marked;
}

int nPixelsDifferent( const QImage& imageA, const QImage& imageB, QImage* pDifference, int nTolerance )
{
   if ( imageA.size() != imageB.size() ) return -1;
   if ( pDifference ) *pDifference = QImage( imageA.size(), QImage::Format_RGB32 );
   int nCount = 0;
   for( int y = 0; y < imageA.height(); ++y ) {
      const QRgb* pA = reinterpret_cast<const QRgb*>( imageA.constScanLine( y ) );
      const QRgb* pB = reinterpret_cast<const QRgb*>( imageB.constScanLine( y ) );
      QRgb* pD = pDifference ? reinterpret_cast<QRgb*>( pDifference->scanLine( y ) ) : nullptr;
      for( int x = 0; x < imageA.width(); ++x ) {
         const bool bSame = !qAlpha( pA[ x ] ) || !qAlpha( pB[ x ] ) ||   // (not compared)
                            ( std::abs( qRed( pA[ x ] ) - qRed( pB[ x ] ) ) <= nTolerance &&
                              std::abs( qGreen( pA[ x ] ) - qGreen( pB[ x ] ) ) <= nTolerance &&
                              std::abs( qBlue( pA[ x ] ) - qBlue( pB[ x ] ) ) <= nTolerance );
         if ( !bSame ) ++nCount;
         if ( pD ) pD[ x ] = bSame ? qRgb( 0, 0, 0 ) : qRgb( 255, 255, 255 );
      }
   }
   return nCount;
}

}   // namespace cowkit::originals
