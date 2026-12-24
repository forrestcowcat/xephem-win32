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
// CowKit 0.37.41.00, requested by Forrest Cowcat (2026-12-23 14:13: the Android line's own parts join CowKit):
// from Consed's Qt 6 GUI (gui/qt6/androidMiddleButton_qt.cpp, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidMiddleButton_qt.cpp -- Qt port only (29.3.0.20), requested by
// Forrest Cowcat: the middle button's sector (see androidMiddleButton_qt.h).

#include "androidMiddleButton_qt.h"
#include "androidDesktop_qt.h"
#include "androidInputAndroidMiddleButton3dr_qt.h"   // CowKit 0.37.41.00: androidInput_qt through the two files' 3dr; was: androidInput_qt.h   // androidHapticClick_qt

#include <QMainWindow>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QScrollArea>
#include <QScrollBar>
#include <QApplication>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QTimer>
#include <QEvent>
#include <QtMath>
#include <QScreen>
#include <algorithm>
#include "androidConfig_qt.h"
#include "../settings/UiSettings_qt.h"

namespace cowkit::originals {

namespace {

// [patched] Qt port (29.3.0.21), requested by Forrest Cowcat: smaller
// ("半圆的半径 跟画面的地板到cowcat那行字的底边就好 ... 或者到cowcat那行字的底边
// 的1/2 怎么搞有美感 你判断一下"; 29.3.0.20: 260 screen pixels): the radius
// is half the distance from the view's floor to the bottom of the
// wallpaper's COWCAT line (androidWallpaper_qt.h) at 100% zoom -- the
// whole distance would reach up to the letters; half leaves the logo its
// space and keeps the corner a thumb's size (about 210 screen pixels,
// 1.4 cm, on the S23+ in landscape).  In screen pixels, so the same size
// at any zoom, as before.
const qreal dWallpaperTextBottom_qt = 877.0 / 1440.0;   // the COWCAT line's lowest pixel row in the picture
const qreal dSectorShareOfGap_qt = 0.5;
const qreal dSectorMinPixels_qt = 120.0;

// the radius in screen pixels: the view's height at 100% zoom (the scroll
// area's whole height: it has no bars then) and the screen's short side
// (the picture's height), both in screen pixels
qreal dSectorPixels_qt( const QWidget* pView )
{
   const qreal dRatio = pView->devicePixelRatioF();
   const QScreen* pScreen = pView->screen();
   const qreal dViewPixels = pView->height() * dRatio;
   const qreal dScreenShort = pScreen ? qMin( pScreen->geometry().width(), pScreen->geometry().height() ) * dRatio
                                      : dViewPixels;
   // the picture is centred in the view: its top at ( view - picture ) / 2
   const qreal dTextBottom = ( dViewPixels - dScreenShort ) / 2.0 + dWallpaperTextBottom_qt * dScreenShort;
   return qMax( dSectorMinPixels_qt, ( dViewPixels - dTextBottom ) * dSectorShareOfGap_qt );
}
const int nIconGap_qt = 2;              // between minimized frames (logical pixels)

qreal dPixelRatio_qt()
{
   QMainWindow* pDesktop = pAndroidDesktop_qt();
   return pDesktop ? pDesktop->devicePixelRatioF() : 1.0;
}


// the quarter circle, its corner at the widget's bottom left
class SectorQt : public QWidget {
public:
   explicit SectorQt( QWidget* pParent ) : QWidget( pParent )
   {
      setObjectName( QStringLiteral( "cowkitAndroidMiddleSector_qt" ) );
      setAttribute( Qt::WA_NoSystemBackground );
      setAttribute( Qt::WA_TranslucentBackground );
      setAttribute( Qt::WA_TransparentForMouseEvents );   // (a real mouse has its own middle button)
   }
   bool bHeld_ = false;

   // a point (local) on the quarter circle?
   bool bContains( const QPointF& posLocal ) const
   {
      const QPointF fromCorner( posLocal.x(), height() - posLocal.y() );
      if ( fromCorner.x() < 0 || fromCorner.y() < 0 ) return false;
      return fromCorner.x() * fromCorner.x() + fromCorner.y() * fromCorner.y() <= qreal( width() ) * width();
   }

protected:
   void paintEvent( QPaintEvent* ) override
   {
      // [patched] Qt port (29.3.0.22), requested by Forrest Cowcat ("那个半圆
      // 在不按的时候 可以不显示"): drawn only while held; at rest the corner
      // shows the desktop under it, and a touch there still finds it (the
      // widget stays, empty and see-through)
      if ( !bHeld_ ) return;
      QPainter painter( this );
      painter.setRenderHint( QPainter::Antialiasing );
      const qreal dR = width();
      QPainterPath path;
      path.moveTo( 0, height() );
      path.lineTo( 0, height() - dR );
      path.arcTo( QRectF( -dR, height() - dR, 2 * dR, 2 * dR ), 90, -90 );
      path.closeSubpath();
      // faint at rest; lighter while held
      painter.setPen( QPen( QColor( 255, 255, 255, bHeld_ ? 200 : 90 ), qMax( 1.0, width() / 90.0 ) ) );
      painter.setBrush( QColor( 255, 255, 255, bHeld_ ? 120 : 28 ) );
      painter.drawPath( path );
      // an "M" for the middle button
      QFont font = painter.font();
      font.setPixelSize( qMax( 8, width() / 5 ) );
      font.setBold( true );
      painter.setFont( font );
      painter.setPen( QColor( 255, 255, 255, bHeld_ ? 230 : 110 ) );
      painter.drawText( QRectF( 0, height() - dR * 0.62, dR * 0.62, dR * 0.62 ), Qt::AlignCenter,
                        QStringLiteral( "M" ) );
   }
};


class MiddleButtonQt : public QObject {
public:
   QPointer<SectorQt> pSector_;
   bool bPlaceQueued_ = false;
   bool bFramesQueued_ = false;
   int nOwnMove_ = 0;

   bool eventFilter( QObject* pObject, QEvent* pEvent ) override;
   void place();
   void keepFramesOut();
   QRect rectSectorInArea() const;   // its square, in the area's (viewport's) coordinates
   void queuePlace() {
      if ( bPlaceQueued_ ) return;
      bPlaceQueued_ = true;
      QPointer<MiddleButtonQt> pThis( this );
      QTimer::singleShot( 0, this, [pThis]() { if ( pThis ) { pThis->bPlaceQueued_ = false; pThis->place(); } } );
   }
   void queueFrames() {
      if ( bFramesQueued_ ) return;
      bFramesQueued_ = true;
      QPointer<MiddleButtonQt> pThis( this );
      QTimer::singleShot( 0, this, [pThis]() { if ( pThis ) { pThis->bFramesQueued_ = false; pThis->keepFramesOut(); } } );
   }
};

MiddleButtonQt* s_pMiddle_qt = nullptr;


// bottom left of the view, the same size on the screen at any zoom, above
// the windows
void MiddleButtonQt :: place()
{
   QScrollArea* pScroll = pAndroidDesktopScroll_qt();
   QMainWindow* pDesktop = pAndroidDesktop_qt();
   if ( !pSector_ || !pScroll || !pDesktop ) return;
   const int nSize = qMax( 24, qRound( dSectorPixels_qt( pScroll ) / dPixelRatio_qt() ) );
   const QRect rectView( pScroll->viewport()->mapTo( pDesktop, QPoint( 0, 0 ) ), pScroll->viewport()->size() );
   pSector_->setGeometry( rectView.left(), rectView.bottom() - nSize + 1, nSize, nSize );
   pSector_->show();
   pSector_->raise();
   keepFramesOut();
}


QRect MiddleButtonQt :: rectSectorInArea() const
{
   QMdiArea* pArea = pAndroidDesktopArea_qt();
   if ( !pSector_ || !pArea ) return QRect();
   const QPoint posTopLeft = pArea->viewport()->mapFromGlobal( pSector_->mapToGlobal( QPoint( 0, 0 ) ) );
   return QRect( posTopLeft, pSector_->size() );
}


// minimized frames: none on the sector (to its right, in the first free
// place of their row)
void MiddleButtonQt :: keepFramesOut()
{
   QMdiArea* pArea = pAndroidDesktopArea_qt();
   if ( !pArea || !pSector_ ) return;
   const QRect rectSquare = rectSectorInArea();
   if ( rectSquare.isEmpty() ) return;
   const int nRadius = rectSquare.width();
   const QPoint posCorner( rectSquare.left(), rectSquare.bottom() + 1 );
   auto bOnSector = [&]( const QRect& rect ) {
      // the rectangle's point nearest the corner inside the quarter circle
      if ( !rect.intersects( rectSquare ) ) return false;
      const int nX = qMax( 0, rect.left() - posCorner.x() );
      const int nY = qMax( 0, posCorner.y() - ( rect.bottom() + 1 ) );
      return nX * nX + nY * nY < nRadius * nRadius;
   };
   const QList<QMdiSubWindow*> aFrames = pArea->subWindowList( QMdiArea::CreationOrder );
   QList<QRect> aTaken;
   for( QMdiSubWindow* pFrame : aFrames )
      if ( pFrame->isVisible() && pFrame->isMinimized() && !bOnSector( pFrame->geometry() ) )
         aTaken.append( pFrame->geometry() );
   ++nOwnMove_;
   for( QMdiSubWindow* pFrame : aFrames ) {
      if ( !pFrame->isVisible() || !pFrame->isMinimized() || !bOnSector( pFrame->geometry() ) ) continue;
      QRect rect = pFrame->geometry();
      rect.moveLeft( posCorner.x() + nRadius + nIconGap_qt );
      // past the minimized frames already in that row
      for( bool bMoved = true; bMoved; ) {
         bMoved = false;
         for( const QRect& rectTaken : aTaken )
            if ( rectTaken.intersects( rect ) ) {
               rect.moveLeft( rectTaken.right() + 1 + nIconGap_qt );
               bMoved = true;
            }
      }
      pFrame->move( rect.topLeft() );
      aTaken.append( rect );
   }
   --nOwnMove_;
}


bool MiddleButtonQt :: eventFilter( QObject* pObject, QEvent* pEvent )
{
   const QEvent::Type type = pEvent->type();
   QScrollArea* pScroll = pAndroidDesktopScroll_qt();
   if ( type == QEvent::Resize && pScroll &&
        ( pObject == pScroll || pObject == pScroll->viewport() || pObject == pAndroidDesktop_qt() ) ) {
      queuePlace();
      return false;
   }
   // a frame minimized, moved (QMdiArea's own placing of minimized frames,
   // or dragged), or shown: kept off the sector (after QMdiArea is done)
   if ( nOwnMove_ == 0 && ( type == QEvent::Move || type == QEvent::WindowStateChange || type == QEvent::Show ) ) {
      if ( QMdiSubWindow* pFrame = qobject_cast<QMdiSubWindow*>( pObject ) )
         if ( pFrame->mdiArea() == pAndroidDesktopArea_qt() ) queueFrames();
      return false;
   }
   // the zoom scrolled the view: the sector stays at the view's corner
   return false;
}

}   // namespace


void androidMiddleButtonStart_qt()
{
   QMainWindow* pDesktop = pAndroidDesktop_qt();
   if ( s_pMiddle_qt || !pDesktop ) return;
   s_pMiddle_qt = new MiddleButtonQt();
   s_pMiddle_qt->pSector_ = new SectorQt( pDesktop );
   qApp->installEventFilter( s_pMiddle_qt );
   if ( QScrollArea* pScroll = pAndroidDesktopScroll_qt() ) {
      // scrolled (zoomed in): the minimized frames' places in the view change
      QObject::connect( pScroll->horizontalScrollBar(), &QScrollBar::valueChanged, s_pMiddle_qt,
                        []() { s_pMiddle_qt->queuePlace(); } );
      QObject::connect( pScroll->verticalScrollBar(), &QScrollBar::valueChanged, s_pMiddle_qt,
                        []() { s_pMiddle_qt->queuePlace(); } );
   }
   s_pMiddle_qt->queuePlace();
}


bool bAndroidMiddleSectorAt_qt( const QPointF& posGlobal )
{
   if ( !s_pMiddle_qt || !s_pMiddle_qt->pSector_ || !s_pMiddle_qt->pSector_->isVisible() ) return false;
   SectorQt* pS = s_pMiddle_qt->pSector_;
   return pS->bContains( pS->mapFromGlobal( posGlobal ) );
}


void setAndroidMiddleSectorHeld_qt( bool bHeld )
{
   if ( !s_pMiddle_qt || !s_pMiddle_qt->pSector_ ) return;
   SectorQt* pS = s_pMiddle_qt->pSector_;
   if ( pS->bHeld_ == bHeld ) return;
   pS->bHeld_ = bHeld;
   pS->update();
   if ( bHeld ) AndroidInputAndroidMiddleButton3dr::hapticClick();
}


QWidget* pAndroidMiddleSectorWidget_qt()
{
   return s_pMiddle_qt ? s_pMiddle_qt->pSector_.data() : nullptr;
}

}   // namespace cowkit::originals
