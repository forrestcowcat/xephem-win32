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
// from Consed's Qt 6 GUI (gui/qt6/androidZoom_qt.cpp, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidZoom_qt.cpp -- Qt port only (29.3.0.08), requested by Forrest
// Cowcat: the zoom, the scroll bars and the joystick (see androidZoom_qt.h).

#include "androidZoom_qt.h"
#include "androidDesktop_qt.h"
#include "androidInputAndroidZoom3dr_qt.h"   // CowKit 0.37.41.00: androidInput_qt through the two files' 3dr; was: androidInput_qt.h

#include <QApplication>
#include <QGuiApplication>
#include <QScreen>
#include <QMainWindow>
#include <QMdiArea>
#include <QScrollArea>
#include <QScrollBar>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QPainter>
#include <QMouseEvent>
#include <QTimer>
#include <QElapsedTimer>
#include <QPointer>
#include <QtMath>
#include <QtGui/private/qhighdpiscaling_p.h>
#include "androidConfig_qt.h"
#include "../settings/UiSettings_qt.h"

namespace cowkit::originals {

namespace {

const qreal dZoomMin_qt = 1.0;
const qreal dZoomMax_qt = 4.0;
const qreal dZoomStep_qt = 1.25;          // Zoom In / Zoom Out
const qreal dJoystickPixels_qt = 260.0;   // its diameter, in screen pixels
const qreal dJoystickMarginPixels_qt = 24.0;
const qreal dJoystickSpeedPixels_qt = 2400.0;   // screen pixels a second, the dot at the edge
const int nPinchMs_qt = 33;               // the pinch's zoom: at most 30 times a second


qreal dPixelRatio_qt()
{
   const QScreen* pScreen = QGuiApplication::primaryScreen();
   return pScreen ? pScreen->devicePixelRatio() : 1.0;
}


void scrollViewBy_qt( const QPointF& delta )
{
   QScrollArea* pScroll = pAndroidDesktopScroll_qt();
   if ( !pScroll ) return;
   QScrollBar* pH = pScroll->horizontalScrollBar();
   QScrollBar* pV = pScroll->verticalScrollBar();
   pH->setValue( pH->value() + qRound( delta.x() ) );
   pV->setValue( pV->value() + qRound( delta.y() ) );
}


// the joystick: a ring with a dot; the dot pushed away from the middle
// moves the view that way, faster the farther it is pushed
class JoystickQt : public QWidget {
public:
   explicit JoystickQt( QWidget* pParent ) : QWidget( pParent )
   {
      setObjectName( QStringLiteral( "cowkitAndroidJoystick_qt" ) );
      setAttribute( Qt::WA_NoSystemBackground );
      pTimer_ = new QTimer( this );
      pTimer_->setInterval( 16 );
      connect( pTimer_, &QTimer::timeout, this, [this]() { tick(); } );
   }

   void press( const QPointF& posLocal ) { bHeld_ = true; setKnob( posLocal ); clock_.start(); pTimer_->start(); }
   void moveTo( const QPointF& posLocal ) { if ( bHeld_ ) setKnob( posLocal ); }
   void release() { bHeld_ = false; knob_ = QPointF(); pTimer_->stop(); update(); }
   bool bHeld() const { return bHeld_; }

protected:
   void paintEvent( QPaintEvent* ) override
   {
      QPainter painter( this );
      painter.setRenderHint( QPainter::Antialiasing );
      const QPointF centre = rect().center() + QPointF( 0.5, 0.5 );
      const qreal dRadius = width() / 2.0 - 2.0;
      painter.setPen( QPen( QColor( 255, 255, 255, 170 ), qMax( 1.5, width() / 40.0 ) ) );
      painter.setBrush( QColor( 0, 0, 0, 70 ) );
      painter.drawEllipse( centre, dRadius, dRadius );
      painter.setPen( Qt::NoPen );
      painter.setBrush( QColor( 255, 255, 255, bHeld_ ? 230 : 170 ) );
      const qreal dDot = dRadius * 0.32;
      painter.drawEllipse( centre + knob_, dDot, dDot );
   }
   void mousePressEvent( QMouseEvent* pEvent ) override { press( pEvent->position() ); }
   void mouseMoveEvent( QMouseEvent* pEvent ) override { moveTo( pEvent->position() ); }
   void mouseReleaseEvent( QMouseEvent* ) override { release(); }

private:
   void setKnob( const QPointF& posLocal )
   {
      const QPointF centre = rect().center() + QPointF( 0.5, 0.5 );
      const qreal dMax = width() / 2.0 - width() * 0.16;
      QPointF offset = posLocal - centre;
      const qreal dLength = qSqrt( offset.x() * offset.x() + offset.y() * offset.y() );
      if ( dLength > dMax && dLength > 0 ) offset *= dMax / dLength;
      knob_ = offset;
      update();
   }
   void tick()
   {
      const qreal dSeconds = qMin( 0.1, clock_.restart() / 1000.0 );
      const qreal dMax = width() / 2.0 - width() * 0.16;
      if ( dMax <= 0 ) return;
      const QPointF v = knob_ / dMax;   // in the unit circle
      const qreal dLength = qSqrt( v.x() * v.x() + v.y() * v.y() );
      if ( dLength < 0.08 ) return;    // a dead zone in the middle
      const qreal dSpeed = dJoystickSpeedPixels_qt * qPow( dLength, 1.6 ) / dPixelRatio_qt();
      scrollViewBy_qt( v / dLength * dSpeed * dSeconds );
   }

   QPointF knob_;
   bool bHeld_ = false;
   QTimer* pTimer_ = nullptr;
   QElapsedTimer clock_;
};


class AndroidZoomQt : public QObject {
public:
   qreal dZoom_ = 1.0;
   QPointer<JoystickQt> pJoystick_;
   int nOwnChange_ = 0;
   QSize sizeScreenPixels_;   // the desktop window's size in screen pixels
   // the pinch
   qreal dPinchStart_ = 1.0;
   QElapsedTimer pinchClock_;
   bool bPinchPending_ = false;
   qreal dPinchPending_ = 1.0;
   QPointF posPinchPending_;
   QTimer* pPinchTimer_ = nullptr;

   bool eventFilter( QObject* pObject, QEvent* pEvent ) override;
   void placeJoystick();
};

AndroidZoomQt* s_pZoom_qt = nullptr;


// the joystick in the bottom right corner of the view, the same size on
// the screen at any zoom; shown only when zoomed in
void AndroidZoomQt :: placeJoystick()
{
   QScrollArea* pScroll = pAndroidDesktopScroll_qt();
   QMainWindow* pDesktop = pAndroidDesktop_qt();
   if ( !pJoystick_ || !pScroll || !pDesktop ) return;
   const qreal dRatio = dPixelRatio_qt();
   const int nSize = qMax( 24, qRound( dJoystickPixels_qt / dRatio ) );
   const int nMargin = qRound( dJoystickMarginPixels_qt / dRatio );
   const QRect rectView( pScroll->viewport()->mapTo( pDesktop, QPoint( 0, 0 ) ),
                         pScroll->viewport()->size() );
   pJoystick_->setGeometry( rectView.right() - nMargin - nSize + 1,
                            rectView.bottom() - nMargin - nSize + 1, nSize, nSize );
   const bool bShow = dZoom_ > 1.0001;
   if ( bShow ) {
      pJoystick_->show();
      pJoystick_->raise();
   } else {
      if ( pJoystick_->bHeld() ) pJoystick_->release();
      pJoystick_->hide();
   }
}


bool AndroidZoomQt :: eventFilter( QObject* pObject, QEvent* pEvent )
{
   if ( pEvent->type() != QEvent::Resize ) return false;
   QScrollArea* pScroll = pAndroidDesktopScroll_qt();
   if ( !pScroll ) return false;
   if ( pObject == pAndroidDesktop_qt() && nOwnChange_ == 0 ) {
      // (not during a zoom: its sizes in between mean nothing)
      // the desktop window changed size on the screen (the phone turned,
      // DeX's window; not a zoom, which changes only its logical size):
      // zoomed in, the desktop becomes the view's size at 100% -- the scroll
      // area's whole size (at 100% it has no scroll bars), not its
      // viewport's, which the scroll bars make smaller when zoomed
      const QSize sizePixels = pAndroidDesktop_qt()->size() * dPixelRatio_qt();
      const bool bScreenChange = !sizeScreenPixels_.isEmpty() &&
         ( qAbs( sizePixels.width() - sizeScreenPixels_.width() ) > 32 ||
           qAbs( sizePixels.height() - sizeScreenPixels_.height() ) > 32 );   // (a frame's few pixels, rounding: no)
      sizeScreenPixels_ = sizePixels;
      if ( bScreenChange && dZoom_ > 1.0001 ) {
         QPointer<AndroidZoomQt> pThis( this );
         QTimer::singleShot( 0, this, [pThis]() {
            QScrollArea* pS = pAndroidDesktopScroll_qt();
            QMdiArea* pArea = pAndroidDesktopArea_qt();
            if ( pThis && pS && pArea && pThis->dZoom_ > 1.0001 ) pArea->resize( pS->size() * pThis->dZoom_ );
         } );
      }
   }
   if ( pObject == pScroll || pObject == pScroll->viewport() || pObject == pAndroidDesktop_qt() ) {
      QPointer<AndroidZoomQt> pThis( this );
      QTimer::singleShot( 0, this, [pThis]() { if ( pThis ) pThis->placeJoystick(); } );
   }
   return false;
}

}   // namespace


qreal dAndroidPixelRatio_qt()
{
   return dPixelRatio_qt();
}


qreal dAndroidZoom_qt()
{
   return s_pZoom_qt ? s_pZoom_qt->dZoom_ : 1.0;
}


void setAndroidZoom_qt( qreal dZoom, QPointF posAnchorPhysical )
{
   AndroidZoomQt* pZ = s_pZoom_qt;
   QScrollArea* pScroll = pAndroidDesktopScroll_qt();
   QMdiArea* pArea = pAndroidDesktopArea_qt();
   QScreen* pScreen = QGuiApplication::primaryScreen();
   if ( !pZ || !pScroll || !pArea || !pScreen ) return;
   dZoom = qBound( dZoomMin_qt, dZoom, dZoomMax_qt );
   if ( qAbs( dZoom - 1.0 ) < 0.01 ) dZoom = 1.0;
   if ( qAbs( dZoom - pZ->dZoom_ ) < 0.001 ) return;

   QWidget* pView = pScroll->viewport();
   QScrollBar* pH = pScroll->horizontalScrollBar();
   QScrollBar* pV = pScroll->verticalScrollBar();
   const qreal dRatioOld = dPixelRatio_qt();
   if ( posAnchorPhysical.x() < 0 || posAnchorPhysical.y() < 0 )
      posAnchorPhysical = QPointF( pView->mapToGlobal( pView->rect().center() ) ) * dRatioOld;
   // the point of the desktop under the anchor (desktop coordinates)
   const QPointF posInViewOld = pView->mapFromGlobal( posAnchorPhysical / dRatioOld );
   const QPointF posOnDesktop = posInViewOld + QPointF( pH->value(), pV->value() );

   ++pZ->nOwnChange_;
   if ( pZ->dZoom_ <= 1.0001 && dZoom > 1.0001 ) {
      // from 100%: the desktop keeps the view's size from now on
      const QSize sizeDesktop = pScroll->size();   // (= the view's, no scroll bars at 100%)
      pScroll->setWidgetResizable( false );
      pArea->resize( sizeDesktop );
   }
   const qreal dZoomOld = pZ->dZoom_;
   pZ->dZoom_ = dZoom;
   QHighDpiScaling::setScreenFactor( pScreen, dZoom );
   // the desktop window: the screen's room in the new logical pixels (the
   // window itself does not change on the screen; Qt's sizes for it do)
   QMainWindow* pDesktop = pAndroidDesktop_qt();
   if ( pDesktop && ( pDesktop->isMaximized() || pDesktop->isFullScreen() ) ) {
      const Qt::WindowStates states = pDesktop->windowState();
      pDesktop->setGeometry( pScreen->availableGeometry() );
      if ( pDesktop->windowState() != states ) pDesktop->setWindowState( states );
   }
   QCoreApplication::sendPostedEvents( nullptr, QEvent::LayoutRequest );
   if ( dZoom <= 1.0001 ) pScroll->setWidgetResizable( true );   // 100%: the area fills the view again
   QCoreApplication::sendPostedEvents( nullptr, QEvent::LayoutRequest );

   // the same desktop point under the anchor again
   const qreal dRatioNew = dPixelRatio_qt();
   const QPointF posInViewNew = pView->mapFromGlobal( posAnchorPhysical / dRatioNew );
   pH->setValue( qRound( posOnDesktop.x() - posInViewNew.x() ) );
   pV->setValue( qRound( posOnDesktop.y() - posInViewNew.y() ) );
   --pZ->nOwnChange_;
   if ( pDesktop ) pZ->sizeScreenPixels_ = pDesktop->size() * dRatioNew;   // the same on the screen

   AndroidInputAndroidZoom3dr::inputZoomChanged( dZoomOld / dZoom );
   pZ->placeJoystick();
}


void androidZoomPinchBegin_qt()
{
   if ( !s_pZoom_qt ) return;
   s_pZoom_qt->dPinchStart_ = s_pZoom_qt->dZoom_;
   s_pZoom_qt->bPinchPending_ = false;
   s_pZoom_qt->pinchClock_.start();
}


void androidZoomPinch_qt( qreal dRatio, QPointF posCentrePhysical )
{
   AndroidZoomQt* pZ = s_pZoom_qt;
   if ( !pZ ) return;
   pZ->dPinchPending_ = pZ->dPinchStart_ * dRatio;
   pZ->posPinchPending_ = posCentrePhysical;
   pZ->bPinchPending_ = true;
   if ( pZ->pinchClock_.elapsed() >= nPinchMs_qt ) {
      pZ->pinchClock_.restart();
      pZ->bPinchPending_ = false;
      setAndroidZoom_qt( pZ->dPinchPending_, pZ->posPinchPending_ );
   } else if ( !pZ->pPinchTimer_->isActive() ) {
      pZ->pPinchTimer_->start( nPinchMs_qt - (int) pZ->pinchClock_.elapsed() );
   }
}


void androidZoomPinchEnd_qt()
{
   AndroidZoomQt* pZ = s_pZoom_qt;
   if ( !pZ ) return;
   pZ->pPinchTimer_->stop();
   if ( pZ->bPinchPending_ ) {
      pZ->bPinchPending_ = false;
      setAndroidZoom_qt( pZ->dPinchPending_, pZ->posPinchPending_ );
   }
}


bool bAndroidJoystickAt_qt( const QPointF& posGlobal )
{
   if ( !s_pZoom_qt || !s_pZoom_qt->pJoystick_ || !s_pZoom_qt->pJoystick_->isVisible() ) return false;
   JoystickQt* pJ = s_pZoom_qt->pJoystick_;
   return pJ->rect().contains( pJ->mapFromGlobal( posGlobal ).toPoint() );
}


void androidJoystickTouch_qt( int nPhase, const QPointF& posGlobal )
{
   if ( !s_pZoom_qt || !s_pZoom_qt->pJoystick_ ) return;
   JoystickQt* pJ = s_pZoom_qt->pJoystick_;
   const QPointF posLocal = pJ->mapFromGlobal( posGlobal );
   if ( nPhase == 0 ) pJ->press( posLocal );
   else if ( nPhase == 1 ) pJ->moveTo( posLocal );
   else pJ->release();
}


QWidget* pAndroidJoystickWidget_qt()
{
   return s_pZoom_qt ? s_pZoom_qt->pJoystick_.data() : nullptr;
}


void androidZoomStart_qt( QMenuBar* pMenuBar )
{
   if ( s_pZoom_qt || !pAndroidDesktop_qt() || !pAndroidDesktopScroll_qt() ) return;
   s_pZoom_qt = new AndroidZoomQt();
   AndroidZoomQt* pZ = s_pZoom_qt;
   pZ->pJoystick_ = new JoystickQt( pAndroidDesktop_qt() );
   pZ->pJoystick_->hide();
   pZ->pPinchTimer_ = new QTimer( pZ );
   pZ->pPinchTimer_->setSingleShot( true );
   QObject::connect( pZ->pPinchTimer_, &QTimer::timeout, pZ, [pZ]() {
      if ( !pZ->bPinchPending_ ) return;
      pZ->bPinchPending_ = false;
      pZ->pinchClock_.restart();
      setAndroidZoom_qt( pZ->dPinchPending_, pZ->posPinchPending_ );
   } );
   pAndroidDesktopScroll_qt()->installEventFilter( pZ );
   pAndroidDesktopScroll_qt()->viewport()->installEventFilter( pZ );
   pZ->sizeScreenPixels_ = pAndroidDesktop_qt()->size() * dPixelRatio_qt();
   pAndroidDesktop_qt()->installEventFilter( pZ );

   if ( !pMenuBar ) return;
   QMenu* pMenu = pMenuBar->addMenu( QStringLiteral( "Zoom" ) );
   QAction* pNow = pMenu->addAction( QString() );
   pNow->setEnabled( false );
   QObject::connect( pMenu, &QMenu::aboutToShow, pMenu, [pNow]() {
      pNow->setText( QStringLiteral( "Now: %1%" ).arg( qRound( dAndroidZoom_qt() * 100 ) ) );
   } );
   pMenu->addSeparator();
   pMenu->addAction( QStringLiteral( "Zoom In" ), pMenu, []() {
      setAndroidZoom_qt( dAndroidZoom_qt() * dZoomStep_qt );
   } );
   pMenu->addAction( QStringLiteral( "Zoom Out" ), pMenu, []() {
      setAndroidZoom_qt( dAndroidZoom_qt() / dZoomStep_qt );
   } );
   pMenu->addAction( QStringLiteral( "Actual Size (100%)" ), pMenu, []() {
      setAndroidZoom_qt( 1.0 );
   } );
   pMenu->addSeparator();
   QAction* pHelp = pMenu->addAction( QStringLiteral(
      "Pinch with two fingers; zoomed in, the joystick (bottom right) and the scroll bars move the view" ) );
   pHelp->setEnabled( false );
}

}   // namespace cowkit::originals
