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
// from Consed's Qt 6 GUI (gui/qt6/androidInput_qt.cpp, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidInput_qt.cpp -- Qt port only (29.3.0.05), requested by Forrest
// Cowcat: the touchpad pointer and the keyboard (see androidInput_qt.h).
//
// How the touchpad works: an event filter on the application takes every
// touch event (TouchBegin / TouchUpdate / TouchEnd, which Qt would
// otherwise turn into a left-button mouse at the finger) and accepts it,
// so nothing else sees it.  From the fingers it works out the gesture and
// sends mouse events at the drawn pointer's place through Qt's own input
// path (QWindowSystemInterface, as the platform does for a real mouse), to
// the window under the pointer -- the desktop, a menu, a message box --
// so menus, double clicks, drags, enter / leave and grabs all work as with
// a mouse.  During a drag the events go to the window the button was
// pressed in, as a real mouse's do.
// The pointer is a small window of its own (above the menus and message
// boxes, which are windows of their own on Android), drawn one pixel down
// and right of the point it clicks, so it is never the window under it.

#include "androidInput_qt.h"
#include "androidInputAndroidZoom3dr_qt.h"          // CowKit 0.37.41.00: androidZoom_qt through the two files' 3dr
#include "androidInputAndroidMiddleButton3dr_qt.h"  // CowKit 0.37.41.00: androidMiddleButton_qt likewise
// was: androidZoom_qt.h   // [patched] Qt port (29.3.0.08): pinch, joystick
// was: androidMiddleButton_qt.h   // [patched] Qt port (29.3.0.20): the middle button's sector
#ifdef __ANDROID__
#include <QJniObject>                 // [patched] Qt port (29.3.0.20): the vibration motor
#include <QJniEnvironment>
#endif

#include <QApplication>
#include <QGuiApplication>
#include <QInputMethod>
#include <QWidget>
#include <QWindow>
#include <QScreen>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QActionGroup>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QSettings>
#include <QTimer>
#include <QTouchEvent>
#include <QMouseEvent>
#include <QEventPoint>
#include <QtMath>
#include <cstdio>
#include <algorithm>   // (29.3.0.27) std::sort
#include <qpa/qwindowsysteminterface.h>
#include <QtGui/private/qhighdpiscaling_p.h>   // [patched] Qt port (29.3.0.09): QHighDpi::toNative...
#include "androidConfig_qt.h"
#include "../settings/UiSettings_qt.h"

namespace cowkit::originals {

namespace {

// CowKit 0.37.41.00: the settings are the program's (UiSettings::settings())
const char* szTouchModeKey_qt = "androidTouchMode";       // "touchpad" / "direct"
const char* szPointerSpeedKey_qt = "androidPointerSpeed"; // "slow" / "normal" / "fast"

const qreal dTapMove_qt = 10.0;       // a tap moves less than this (screen pixels, 29.3.0.08)
const qreal dPinchPixels_qt = 24.0;   // (29.3.0.08) two fingers this much nearer / farther: a pinch
const int nTapMs_qt = 300;            // and is shorter than this
const int nDragAfterTapMs_qt = 250;   // a touch this soon after a tap can start a drag
const qreal dWheelPerPixel_qt = 3.0;  // 40 pixels of two fingers: one wheel step (120)
const int nLongPressMs_qt = 500;      // [patched] Qt port (29.3.0.20): Direct Touch: held this long, still: a right click
// [patched] Qt port (29.3.0.24), requested by Forrest Cowcat: touchpad, a
// firm press: the finger's pressure (or, if the screen reports none that
// changes, its contact area) this much above how it settled
const int nFirmSettleMs_qt = 120;     // the first this many ms: how the finger rests (its baseline)
const qreal dFirmPressureRatio_qt = 1.35;
const qreal dFirmPressureMore_qt = 0.10;
const qreal dFirmAreaRatio_qt = 1.6;
const char* szFirmPressKey_qt = "androidFirmPressClick";   // "on" / "off"
// [patched] Qt port (29.3.0.27), requested by Forrest Cowcat ("使劲按 有时候
// 跟没按一样"): his log (Log Touch Pressure, 35 touches on the S23+): the
// pressure is always 1.000 -- the screen reports none -- so only the
// contact area tells; light touches ended at 19-46, firm ones at 46-100;
// the misses were firm from the start (settled at 46-61, then 61-71: less
// than 1.6 times what the first 120 ms saw).  Now also: his light touch
// remembered (the median largest area of his last nFirmLightTouches_qt
// touches that were not firm, kept for the next start), and a touch whose
// area reaches dFirmLightRatio_qt times that is firm, from its first
// moment.  The old rule (1.6 times how it settled) also needs the area
// above dFirmLightFloor_qt times the light touch (a finger landing slowly,
// 18.8 -> 31.4, is no firm press when 31 is how he touches lightly).
// Replayed on his 35 touches: all 8 misses found, the light ones stay
// light (the largest, 46.4, under 1.6 x 31.4 = 50.2).
const qreal dFirmLightRatio_qt = 1.6;
const qreal dFirmLightFloor_qt = 1.25;
const int nFirmLightTouches_qt = 15;
const int nFirmLightMinTouches_qt = 3;   // fewer remembered: only the old rule
const char* szFirmLightAreasKey_qt = "androidFirmLightAreas";   // the last ones, "31.4,24.4,..."
const char* szLogPressureKey_qt = "androidLogTouchPressure";


// the drawn pointer: an arrow, white with a black edge
class PointerQt : public QWidget {
public:
   PointerQt()
      : QWidget( nullptr, Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowTransparentForInput |
                 Qt::WindowDoesNotAcceptFocus | Qt::NoDropShadowWindowHint )
   {
      setObjectName( QStringLiteral( "cowkitAndroidPointer_qt" ) );
      setAttribute( Qt::WA_TranslucentBackground );
      setAttribute( Qt::WA_ShowWithoutActivating );
      setAttribute( Qt::WA_TransparentForMouseEvents );
      setFocusPolicy( Qt::NoFocus );
      resize( 18, 26 );
   }
protected:
   void paintEvent( QPaintEvent* ) override
   {
      QPainter painter( this );
      painter.setRenderHint( QPainter::Antialiasing );
      QPainterPath path;
      path.moveTo( 1, 1 );
      path.lineTo( 1, 21 );
      path.lineTo( 6, 16 );
      path.lineTo( 10, 24 );
      path.lineTo( 13, 23 );
      path.lineTo( 9, 15 );
      path.lineTo( 16, 15 );
      path.closeSubpath();
      painter.setPen( QPen( Qt::black, 1.5 ) );
      painter.setBrush( Qt::white );
      painter.drawPath( path );
   }
};


class AndroidInputQt : public QObject {
public:
   bool bTouchpad_ = true;
   qreal dSpeed_ = 1.0;
   QPointF posPointer_;
   PointerQt* pPointer_ = nullptr;
   int nInjecting_ = 0;                  // > 0 while this file sends a mouse event
   QPointer<QWindow> pPressWindow_;      // the window a held button was pressed in
   Qt::MouseButtons buttonsHeld_ = Qt::NoButton;

   // the gesture of the touch going on
   bool bTouching_ = false;
   int nMaxFingers_ = 0;
   int nFingers_ = 0;
   QPointF posStart_, posLast_;
   ulong ulStart_ = 0;
   bool bMoved_ = false;
   bool bMaybeDrag_ = false;             // began soon after a tap
   bool bDragging_ = false;
   // a one-finger tap's click waits nDragAfterTapMs_qt for a second touch
   // (as a laptop touchpad: libinput's tap-and-drag): a second touch that
   // moves is a drag with one press, a second tap two clicks (a double
   // click), nothing more: the click
   QTimer* pTapTimer_ = nullptr;
   bool bTapPending_ = false;
   // [patched] Qt port (29.3.0.08), requested by Forrest Cowcat: two fingers
   // either pinch (zoom, androidZoom_qt.h) or move together (the wheel),
   // decided by which they do first; a touch that begins on the joystick
   // is the joystick's.  The gesture is measured in screen pixels
   // (posStart_, posLast_), since the zoom changes the logical ones.
   bool bJoystick_ = false;
   bool bPinching_ = false;
   bool bTwoFingerScroll_ = false;
   qreal dPinchStartDistance_ = 0;
   // [patched] Qt port (29.3.0.20), requested by Forrest Cowcat: the middle
   // button's sector (androidMiddleButton_qt.h): a finger on it (its
   // touch point's id), another finger the mouse with the middle button
   bool bSector_ = false;
   bool bSectorOver_ = false;            // the sector's finger lifted first: the rest of the touch ignored
   int nSectorId_ = -1;
   int nOtherId_ = -1;
   QPointF posOtherLast_;                // logical, global
   // [patched] Qt port (29.3.0.20): Direct Touch done here (was Qt's own
   // touch-to-mouse): the left button pressed when the finger moves,
   // a long press a right click
   bool bDirectDown_ = false;
   bool bDirectPressed_ = false;         // the left button down (the finger moved)
   bool bDirectLongDone_ = false;        // the long press's right click was sent
   int nDirectId_ = -1;
   QPointF posDirectStart_;              // logical, global
   QTimer* pLongPressTimer_ = nullptr;
   // [patched] Qt port (29.3.0.24), requested by Forrest Cowcat ("触控版模式
   // 我想要 使点劲按就是鼠标左键 点选", "点选以后 要震动反馈 之后再移动手指就是
   // 按住左键拖动"): touchpad mode, one finger pressed firmly: the motor's
   // click and the left button down at the pointer; moving the finger then
   // drags; lifting it releases (pressed and lifted without moving: a click)
   bool bFirmPress_ = true;              // Touch > Firm Press = Left Click
   bool bLogPressure_ = false;           // Touch > Log Touch Pressure (the console)
   bool bFirmDown_ = false;              // this touch pressed the left button firmly
   bool bFirmMoved_ = false;             // and has moved since (dTapMove_qt): a drag, not a click
   QPointF posFirm_;                     // where (screen pixels) it was pressed firmly
   qreal dPressureBase_ = 0, dAreaBase_ = 0, dPressureMax_ = 0, dAreaMax_ = 0;
   void firmPress( const QTouchEvent* pTouch, ulong ulNow );
   // (29.3.0.27) his light touches: the largest area of each of the last
   // ones that were not firm; their median is "a light touch"
   QList<qreal> aLightAreas_;
   qreal dLightArea() const;     // 0: too few remembered yet
   void rememberLightTouch();    // at a touch's end

   bool eventFilter( QObject* pObject, QEvent* pEvent ) override;
   void touch( QTouchEvent* pTouch );
   bool bSectorTouch( QTouchEvent* pTouch );   // (29.3.0.20) true: the sector's gesture took it
   void touchDirect( QTouchEvent* pTouch );    // (29.3.0.20)
   void movePointerBy( const QPointF& delta );
   void showPointer();
   void mouse( QEvent::Type type, Qt::MouseButton button );
   void click( Qt::MouseButton button );
   void wheel( const QPointF& delta );
   QWindow* windowAtPointer() const;
};

AndroidInputQt* s_pInput_qt = nullptr;


QWindow* AndroidInputQt :: windowAtPointer() const
{
   const QPoint pos = posPointer_.toPoint();
   QWindow* pWindow = QGuiApplication::topLevelAt( pos );
   if ( pWindow && pPointer_ && pWindow == pPointer_->windowHandle() ) pWindow = nullptr;
   if ( !pWindow ) pWindow = QGuiApplication::focusWindow();
   return pWindow;
}


void AndroidInputQt :: showPointer()
{
   if ( !pPointer_ ) return;
   pPointer_->move( posPointer_.toPoint() + QPoint( 1, 1 ) );
   if ( !pPointer_->isVisible() ) pPointer_->show();
   pPointer_->raise();
}


void AndroidInputQt :: movePointerBy( const QPointF& delta )
{
   // faster when the finger moves faster, as a touchpad
   const qreal dLength = qSqrt( delta.x() * delta.x() + delta.y() * delta.y() );
   const qreal dGain = dSpeed_ * ( 1.0 + qMin( dLength / 8.0, 1.5 ) );
   QPointF pos = posPointer_ + delta * dGain;
   const QScreen* pScreen = QGuiApplication::primaryScreen();
   if ( pScreen ) {
      const QRect rect = pScreen->geometry();
      pos.setX( qBound( qreal( rect.left() ), pos.x(), qreal( rect.right() ) ) );
      pos.setY( qBound( qreal( rect.top() ), pos.y(), qreal( rect.bottom() ) ) );
   }
   posPointer_ = pos;
   showPointer();
   mouse( QEvent::MouseMove, Qt::NoButton );
}


void AndroidInputQt :: mouse( QEvent::Type type, Qt::MouseButton button )
{
   QWindow* pWindow = ( buttonsHeld_ != Qt::NoButton && pPressWindow_ ) ? pPressWindow_.data()
                                                                        : windowAtPointer();
   if ( !pWindow ) return;
   if ( type == QEvent::MouseButtonPress ) {
      buttonsHeld_ |= button;
      pPressWindow_ = pWindow;
   } else if ( type == QEvent::MouseButtonRelease ) {
      buttonsHeld_ &= ~button;
   }
   const QPointF posGlobal = posPointer_;
   const QPointF posLocal = posGlobal - QPointF( pWindow->mapToGlobal( QPoint( 0, 0 ) ) );
   ++nInjecting_;
   // [patched] Qt port (29.3.0.09), requested by Forrest Cowcat: with UI Size
   // (or zoom) above 100% the click landed at half the pointer's place (at
   // 200%): QWindowSystemInterface takes screen pixels and divides them by
   // the scale itself; the pointer is in Qt's own (logical) pixels
   QWindowSystemInterface::handleMouseEvent<QWindowSystemInterface::SynchronousDelivery>(
      pWindow, QHighDpi::toNativeLocalPosition( posLocal, pWindow ),
      QHighDpi::toNativeGlobalPosition( posGlobal, pWindow ), buttonsHeld_, button, type );
   --nInjecting_;
   if ( buttonsHeld_ == Qt::NoButton ) pPressWindow_ = nullptr;
}


void AndroidInputQt :: click( Qt::MouseButton button )
{
   mouse( QEvent::MouseButtonPress, button );
   mouse( QEvent::MouseButtonRelease, button );
}


void AndroidInputQt :: wheel( const QPointF& delta )
{
   QWindow* pWindow = windowAtPointer();
   if ( !pWindow ) return;
   const QPointF posGlobal = posPointer_;
   const QPointF posLocal = posGlobal - QPointF( pWindow->mapToGlobal( QPoint( 0, 0 ) ) );
   // the content follows the fingers (as Android's own scrolling)
   const QPoint pixelDelta = delta.toPoint();
   const QPoint angleDelta = ( delta * dWheelPerPixel_qt ).toPoint();
   if ( angleDelta.isNull() ) return;
   ++nInjecting_;
   // [patched] Qt port (29.3.0.09): screen pixels, as in mouse() above
   QWindowSystemInterface::handleWheelEvent( pWindow, QHighDpi::toNativeLocalPosition( posLocal, pWindow ),
      QHighDpi::toNativeGlobalPosition( posGlobal, pWindow ), pixelDelta, angleDelta );
   QWindowSystemInterface::flushWindowSystemEvents();
   --nInjecting_;
}


// (29.3.0.08: in screen pixels, the logical position times the pixel ratio)
static QPointF posCentroid_qt( const QTouchEvent* pTouch, int& nDown )
{
   QPointF sum;
   nDown = 0;
   for( const QEventPoint& point : pTouch->points() ) {
      if ( point.state() == QEventPoint::Released ) continue;
      sum += point.globalPosition();
      ++nDown;
   }
   return nDown ? sum / nDown * AndroidInputAndroidZoom3dr::dPixelRatio() : QPointF();
}


// (29.3.0.08) the distance of the first two fingers down, in screen pixels
static qreal dTwoFingerDistance_qt( const QTouchEvent* pTouch )
{
   QPointF a[ 2 ];
   int n = 0;
   for( const QEventPoint& point : pTouch->points() ) {
      if ( point.state() == QEventPoint::Released ) continue;
      a[ n++ ] = point.globalPosition();
      if ( n == 2 ) break;
   }
   if ( n < 2 ) return 0;
   const QPointF d = ( a[ 1 ] - a[ 0 ] ) * AndroidInputAndroidZoom3dr::dPixelRatio();
   return qSqrt( d.x() * d.x() + d.y() * d.y() );
}


// (29.3.0.08) the first finger down's place (logical, global), for the joystick
static QPointF posFirstFinger_qt( const QTouchEvent* pTouch )
{
   for( const QEventPoint& point : pTouch->points() )
      if ( point.state() != QEventPoint::Released ) return point.globalPosition();
   return pTouch->points().isEmpty() ? QPointF() : pTouch->points().first().globalPosition();
}


// [patched] Qt port (29.3.0.24), requested by Forrest Cowcat: touchpad, one
// finger: how firmly it presses.  For its first nFirmSettleMs_qt the
// highest pressure and contact area (Android: getPressure, getTouchMajor /
// Minor) are its baseline (a finger flattens as it lands); after that,
// pressure dFirmPressureRatio_qt times the baseline and dFirmPressureMore_qt
// above it, or the area dFirmAreaRatio_qt times its baseline: the motor's
// click and the left button down at the pointer; the touch then moves the
// pointer with it held (a drag), and its end releases it (a click if it
// did not move).  A screen that reports neither (pressure fixed, no area):
// never firm.
void AndroidInputQt :: firmPress( const QTouchEvent* pTouch, ulong ulNow )
{
   if ( !bFirmPress_ && !bLogPressure_ ) return;
   const QEventPoint* pPoint = nullptr;
   for( const QEventPoint& point : pTouch->points() )
      if ( point.state() != QEventPoint::Released ) { pPoint = &point; break; }
   if ( !pPoint ) return;
   const qreal dPressure = pPoint->pressure();
   const QSizeF sizeContact = pPoint->ellipseDiameters();
   // (29.3.0.27) in screen pixels: the same finger, the same number at any
   // UI Size / zoom (Qt gives the diameters in logical pixels), so his
   // remembered light touch holds when the zoom changes
   const qreal dRatio = AndroidInputAndroidZoom3dr::dPixelRatio();
   const qreal dArea = sizeContact.width() * sizeContact.height() * dRatio * dRatio;
   dPressureMax_ = qMax( dPressureMax_, dPressure );
   dAreaMax_ = qMax( dAreaMax_, dArea );
   // (29.3.0.27) against his light touch: from the first moment
   const qreal dLight = dLightArea();
   const bool bAreaLight = dLight > 0 && dArea >= dLight * dFirmLightRatio_qt;
   const bool bSettling = ulNow - ulStart_ < (ulong) nFirmSettleMs_qt;
   if ( bSettling ) {
      dPressureBase_ = qMax( dPressureBase_, dPressure );
      dAreaBase_ = qMax( dAreaBase_, dArea );
   }
   if ( bFirmDown_ || bDragging_ || !bFirmPress_ ) return;
   bool bPressure = false, bArea = false;
   if ( !bSettling ) {
      bPressure = dPressureBase_ > 0 && dPressure >= dPressureBase_ * dFirmPressureRatio_qt &&
                  dPressure >= dPressureBase_ + dFirmPressureMore_qt;
      bArea = dAreaBase_ > 0 && dArea >= dAreaBase_ * dFirmAreaRatio_qt &&
              ( dLight <= 0 || dArea >= dLight * dFirmLightFloor_qt );   // (29.3.0.27)
   }
   if ( !bPressure && !bArea && !bAreaLight ) return;
   bFirmDown_ = true;
   bFirmMoved_ = false;
   int nDownNow = 0;
   posFirm_ = posCentroid_qt( pTouch, nDownNow );
   bDragging_ = true;   // (moving now drags; the end releases)
   bMoved_ = true;      // (the end is not a tap)
   androidHapticClick_qt();
   mouse( QEvent::MouseButtonPress, Qt::LeftButton );
}


// [patched] Qt port (29.3.0.27), requested by Forrest Cowcat: his light
// touch (see dFirmLightRatio_qt)
qreal AndroidInputQt :: dLightArea() const
{
   if ( aLightAreas_.size() < nFirmLightMinTouches_qt ) return 0;
   QList<qreal> a = aLightAreas_;
   std::sort( a.begin(), a.end() );
   const int n = a.size();
   return n % 2 ? a[ n / 2 ] : ( a[ n / 2 - 1 ] + a[ n / 2 ] ) / 2;
}

void AndroidInputQt :: rememberLightTouch()
{
   if ( bFirmDown_ || dAreaMax_ <= 0 ) return;
   aLightAreas_.append( dAreaMax_ );
   while( aLightAreas_.size() > nFirmLightTouches_qt ) aLightAreas_.removeFirst();
   QStringList a;
   for( qreal d : aLightAreas_ ) a << QString::number( d, 'f', 1 );
   UiSettings::settings().setValue( szFirmLightAreasKey_qt, a.join( QLatin1Char( ',' ) ) );
}


// [patched] Qt port (29.3.0.20), requested by Forrest Cowcat: the middle
// button's sector, in both modes.  A touch that begins with one finger on
// the sector: it is held (lighter, a click of the motor); another finger
// down presses the middle button (Direct Touch: where that finger is;
// touchpad: at the pointer), moving it moves the mouse (Direct Touch: to
// the finger; touchpad: the pointer, as one finger moves it), lifting it
// releases the button (so a tap is a middle click; again with another
// finger while the sector is held).  The sector's finger lifted: the
// button released if down, the sector let go; the rest of that touch
// ignored.
bool AndroidInputQt :: bSectorTouch( QTouchEvent* pTouch )
{
   const QEvent::Type type = pTouch->type();
   if ( type == QEvent::TouchBegin ) {
      bSector_ = false;
      bSectorOver_ = false;
      int nDown = 0;
      const QEventPoint* pFirst = nullptr;
      for( const QEventPoint& point : pTouch->points() )
         if ( point.state() != QEventPoint::Released ) { ++nDown; if ( !pFirst ) pFirst = &point; }
      if ( nDown != 1 || !pFirst || !AndroidInputAndroidMiddleButton3dr::bMiddleSectorAt( pFirst->globalPosition() ) ) return false;
      if ( bTapPending_ ) {   // a touchpad tap still waiting: its click first
         pTapTimer_->stop();
         bTapPending_ = false;
         click( Qt::LeftButton );
      }
      bSector_ = true;
      nSectorId_ = pFirst->id();
      nOtherId_ = -1;
      bTouching_ = false;
      bDirectDown_ = false;
      AndroidInputAndroidMiddleButton3dr::setMiddleSectorHeld( true );
      return true;
   }
   if ( bSectorOver_ ) {
      if ( type == QEvent::TouchEnd || type == QEvent::TouchCancel ) bSectorOver_ = false;
      return true;
   }
   if ( !bSector_ ) return false;

   const bool bEnd = type == QEvent::TouchEnd || type == QEvent::TouchCancel;
   bool bSectorLifted = bEnd;
   for( const QEventPoint& point : pTouch->points() ) {
      if ( point.id() == nSectorId_ ) {
         if ( point.state() == QEventPoint::Released ) bSectorLifted = true;
         continue;
      }
      if ( nOtherId_ < 0 && point.state() == QEventPoint::Pressed && !bEnd ) {
         // another finger: the middle button down
         nOtherId_ = point.id();
         posOtherLast_ = point.globalPosition();
         if ( !bTouchpad_ ) {
            posPointer_ = point.globalPosition();
            mouse( QEvent::MouseMove, Qt::NoButton );
         }
         mouse( QEvent::MouseButtonPress, Qt::MiddleButton );
         continue;
      }
      if ( point.id() != nOtherId_ ) continue;
      if ( point.state() != QEventPoint::Released ) {
         const QPointF pos = point.globalPosition();
         if ( pos != posOtherLast_ ) {
            if ( bTouchpad_ ) movePointerBy( pos - posOtherLast_ );
            else {
               posPointer_ = pos;
               mouse( QEvent::MouseMove, Qt::NoButton );
            }
            posOtherLast_ = pos;
         }
      } else {
         mouse( QEvent::MouseButtonRelease, Qt::MiddleButton );
         nOtherId_ = -1;
      }
   }
   if ( bSectorLifted ) {
      if ( buttonsHeld_ & Qt::MiddleButton ) mouse( QEvent::MouseButtonRelease, Qt::MiddleButton );
      nOtherId_ = -1;
      bSector_ = false;
      AndroidInputAndroidMiddleButton3dr::setMiddleSectorHeld( false );
      bSectorOver_ = !bEnd;   // other fingers still down: ignored until they are lifted
   }
   return true;
}


// [patched] Qt port (29.3.0.20), requested by Forrest Cowcat: Direct Touch
// (was left to Qt, whose touch-to-mouse presses the left button at once):
// the first finger is the mouse where it touches.  Still: nothing yet; it
// moves (dTapMove_qt): the left button down where it began, then the
// mouse follows it (a drag); lifted without moving: a left click there
// (two quick taps: a double click, which Qt itself makes of two clicks);
// held still for nLongPressMs_qt: a right click there and a click of the
// motor, and nothing more for this touch.  Other fingers: ignored.
void AndroidInputQt :: touchDirect( QTouchEvent* pTouch )
{
   const QEvent::Type type = pTouch->type();
   if ( type == QEvent::TouchBegin ) {
      const QEventPoint* pFirst = nullptr;
      for( const QEventPoint& point : pTouch->points() )
         if ( point.state() != QEventPoint::Released ) { pFirst = &point; break; }
      if ( !pFirst ) return;
      bDirectDown_ = true;
      bDirectPressed_ = false;
      bDirectLongDone_ = false;
      nDirectId_ = pFirst->id();
      posDirectStart_ = pFirst->globalPosition();
      posPointer_ = posDirectStart_;
      mouse( QEvent::MouseMove, Qt::NoButton );   // (enter / hover where the finger is)
      pLongPressTimer_->start( nLongPressMs_qt );
      return;
   }
   if ( !bDirectDown_ ) return;
   const QEventPoint* pPoint = nullptr;
   for( const QEventPoint& point : pTouch->points() )
      if ( point.id() == nDirectId_ ) { pPoint = &point; break; }
   const bool bEnd = type == QEvent::TouchEnd || type == QEvent::TouchCancel ||
                     ( pPoint && pPoint->state() == QEventPoint::Released );
   if ( pPoint && !bDirectLongDone_ ) {
      const QPointF pos = pPoint->globalPosition();
      if ( !bDirectPressed_ ) {
         const QPointF fromStart = ( pos - posDirectStart_ ) * AndroidInputAndroidZoom3dr::dPixelRatio();   // screen pixels
         if ( qAbs( fromStart.x() ) > dTapMove_qt || qAbs( fromStart.y() ) > dTapMove_qt ) {
            pLongPressTimer_->stop();
            posPointer_ = posDirectStart_;
            mouse( QEvent::MouseButtonPress, Qt::LeftButton );
            bDirectPressed_ = true;
         }
      }
      if ( bDirectPressed_ && pos != posPointer_ ) {
         posPointer_ = pos;
         mouse( QEvent::MouseMove, Qt::NoButton );
      }
   }
   if ( !bEnd ) return;
   pLongPressTimer_->stop();
   bDirectDown_ = false;
   if ( bDirectPressed_ ) {
      bDirectPressed_ = false;
      mouse( QEvent::MouseButtonRelease, Qt::LeftButton );
   } else if ( !bDirectLongDone_ && type != QEvent::TouchCancel ) {
      posPointer_ = posDirectStart_;
      click( Qt::LeftButton );
   }
   bDirectLongDone_ = false;
}


void AndroidInputQt :: touch( QTouchEvent* pTouch )
{
   const ulong ulNow = pTouch->timestamp();
   int nDown = 0;
   const QPointF posCentroid = posCentroid_qt( pTouch, nDown );

   // [patched] Qt port (29.3.0.08): a touch on the joystick is the joystick's
   if ( pTouch->type() == QEvent::TouchBegin && nDown == 1 &&
        AndroidInputAndroidZoom3dr::bJoystickAt( posFirstFinger_qt( pTouch ) ) ) {
      bJoystick_ = true;
      bTouching_ = false;
      AndroidInputAndroidZoom3dr::joystickTouch( 0, posFirstFinger_qt( pTouch ) );
      return;
   }
   if ( bJoystick_ ) {
      const bool bEnd = pTouch->type() == QEvent::TouchEnd || pTouch->type() == QEvent::TouchCancel;
      AndroidInputAndroidZoom3dr::joystickTouch( bEnd ? 2 : 1, posFirstFinger_qt( pTouch ) );
      if ( bEnd ) bJoystick_ = false;
      return;
   }

   if ( pTouch->type() == QEvent::TouchBegin ) {
      bTouching_ = true;
      bFirmDown_ = false;   // (29.3.0.24)
      dPressureBase_ = dAreaBase_ = dPressureMax_ = dAreaMax_ = 0;
      bPinching_ = false;
      bTwoFingerScroll_ = false;
      dPinchStartDistance_ = nDown >= 2 ? dTwoFingerDistance_qt( pTouch ) : 0;
      nMaxFingers_ = nDown;
      nFingers_ = nDown;
      posStart_ = posLast_ = posCentroid;
      ulStart_ = ulNow;
      bMoved_ = false;
      bDragging_ = false;
      bMaybeDrag_ = bTapPending_ && nDown == 1;
      if ( bTapPending_ ) {
         pTapTimer_->stop();
         bTapPending_ = false;
         if ( !bMaybeDrag_ ) click( Qt::LeftButton );   // more fingers: the waiting tap was a click
      }
      showPointer();
      return;
   }
   if ( !bTouching_ ) return;

   if ( pTouch->type() == QEvent::TouchUpdate && nDown > 0 ) {
      if ( nDown != nFingers_ ) {
         // a finger more or less: start again from here (no jump)
         nFingers_ = nDown;
         nMaxFingers_ = qMax( nMaxFingers_, nDown );
         posLast_ = posCentroid;
         if ( nDown == 2 && !bPinching_ && !bTwoFingerScroll_ ) {
            dPinchStartDistance_ = dTwoFingerDistance_qt( pTouch );   // (29.3.0.08)
            posStart_ = posCentroid;
         }
         return;
      }
      // [patched] Qt port (29.3.0.08): two fingers: pinch or move together,
      // whichever they do first
      if ( nDown == 2 && nMaxFingers_ == 2 && !bTwoFingerScroll_ && dPinchStartDistance_ > 0 ) {
         const qreal dDistance = dTwoFingerDistance_qt( pTouch );
         if ( !bPinching_ && qAbs( dDistance - dPinchStartDistance_ ) > dPinchPixels_qt ) {
            bPinching_ = true;
            bMoved_ = true;
            AndroidInputAndroidZoom3dr::zoomPinchBegin();
         }
         if ( bPinching_ ) {
            AndroidInputAndroidZoom3dr::zoomPinch( dDistance / dPinchStartDistance_, posCentroid );
            posLast_ = posCentroid;
            return;
         }
      }
      // [patched] Qt port (29.3.0.24): a firm press (one finger)
      if ( nMaxFingers_ == 1 && !bMaybeDrag_ ) firmPress( pTouch, ulNow );
      // (29.3.0.24) after a firm press the pointer stays put until the
      // finger really moves (a firm press wobbles it: that is a click)
      if ( bFirmDown_ && !bFirmMoved_ ) {
         const QPointF fromFirm = posCentroid - posFirm_;
         if ( qAbs( fromFirm.x() ) <= dTapMove_qt && qAbs( fromFirm.y() ) <= dTapMove_qt ) {
            posLast_ = posCentroid;
            return;
         }
         bFirmMoved_ = true;
      }
      const QPointF delta = ( posCentroid - posLast_ ) / AndroidInputAndroidZoom3dr::dPixelRatio();   // logical
      posLast_ = posCentroid;
      const QPointF fromStart = posCentroid - posStart_;
      if ( qAbs( fromStart.x() ) > dTapMove_qt || qAbs( fromStart.y() ) > dTapMove_qt )
         bMoved_ = true;
      if ( !bMoved_ ) return;

      if ( nMaxFingers_ == 1 ) {
         if ( bMaybeDrag_ && !bDragging_ ) {
            bDragging_ = true;
            mouse( QEvent::MouseButtonPress, Qt::LeftButton );
         }
         movePointerBy( delta );
      } else if ( nDown == 2 ) {
         bTwoFingerScroll_ = true;   // (29.3.0.08) no pinch in this gesture
         wheel( delta );
      }
      return;
   }

   // TouchEnd (or TouchCancel): the gesture is over
   bTouching_ = false;
   if ( bLogPressure_ && nMaxFingers_ == 1 )   // [patched] Qt port (29.3.0.24; 29.3.0.27: the light touch)
      fprintf( stderr, "touch: pressure settled %.3f max %.3f, area settled %.1f max %.1f, light touch %.1f (firm from %.1f)%s\n",
               dPressureBase_, dPressureMax_, dAreaBase_, dAreaMax_,
               dLightArea(), dLightArea() * dFirmLightRatio_qt, bFirmDown_ ? " (firm press)" : "" );
   // (29.3.0.27) a light one-finger touch (not a drag after a tap, not the
   // joystick or the sector: those return before here) is remembered
   if ( nMaxFingers_ == 1 && !bMaybeDrag_ ) rememberLightTouch();
   if ( bFirmDown_ ) {   // (29.3.0.24) the firm press's button up (moved or not: a drag or a click)
      bFirmDown_ = false;
      bDragging_ = false;
      mouse( QEvent::MouseButtonRelease, Qt::LeftButton );
      return;
   }
   if ( bPinching_ ) {   // (29.3.0.08) the zoom exactly as the fingers left it
      bPinching_ = false;
      AndroidInputAndroidZoom3dr::zoomPinchEnd();
      return;
   }
   if ( bDragging_ ) {
      bDragging_ = false;
      mouse( QEvent::MouseButtonRelease, Qt::LeftButton );
      return;
   }
   if ( pTouch->type() == QEvent::TouchCancel ) {
      if ( bMaybeDrag_ ) click( Qt::LeftButton );   // the waiting tap's click
      return;
   }
   const bool bTap = !bMoved_ && ulNow - ulStart_ < (ulong) nTapMs_qt;
   if ( bMaybeDrag_ ) {
      // the touch after a tap: tapped again -> two clicks (double click);
      // moved without a drag, or held -> the first tap's click
      click( Qt::LeftButton );
      if ( bTap && nMaxFingers_ == 1 ) click( Qt::LeftButton );
      return;
   }
   if ( !bTap ) return;
   if ( nMaxFingers_ == 1 ) {
      bTapPending_ = true;
      pTapTimer_->start( nDragAfterTapMs_qt );
   } else if ( nMaxFingers_ == 2 ) {
      click( Qt::RightButton );
   } else if ( nMaxFingers_ == 3 ) {
      click( Qt::MiddleButton );
   }
}


bool AndroidInputQt :: eventFilter( QObject* pObject, QEvent* pEvent )
{
   const QEvent::Type type = pEvent->type();
   switch( type ) {
   case QEvent::TouchBegin:
   case QEvent::TouchUpdate:
   case QEvent::TouchEnd:
   case QEvent::TouchCancel: {
      // a window gets the touch first, then its widget: take it at the
      // first, and only once
      if ( !pObject->isWindowType() ) return false;
      // [patched] Qt port (29.3.0.20), requested by Forrest Cowcat: Direct
      // Touch here too (was left to Qt); the middle button's sector first,
      // in both modes
      QTouchEvent* pTouch = static_cast<QTouchEvent*>( pEvent );
      if ( !bJoystick_ && !bTouching_ && !bDirectDown_ && bSectorTouch( pTouch ) ) {
         pEvent->accept();
         return true;
      }
      if ( bTouchpad_ ) touch( pTouch );
      else touchDirect( pTouch );
      pEvent->accept();
      return true;
   }

   case QEvent::MouseMove:
      // a real mouse: the drawn pointer goes, the mouse's place is the
      // pointer's from now on
      if ( nInjecting_ == 0 && pObject->isWindowType() ) {
         QMouseEvent* pMouse = static_cast<QMouseEvent*>( pEvent );
         if ( pMouse->source() == Qt::MouseEventNotSynthesized && pEvent->spontaneous() ) {
            posPointer_ = pMouse->globalPosition();
            if ( pPointer_ && pPointer_->isVisible() ) pPointer_->hide();
         }
      }
      return false;

   case QEvent::MouseButtonRelease:
      // a click in a text field: Android's keyboard
      if ( pObject->isWidgetType() ) {
         QWidget* pWidget = static_cast<QWidget*>( pObject );
         if ( static_cast<QMouseEvent*>( pEvent )->button() == Qt::LeftButton &&
              bAndroidWantsKeyboard_qt( pWidget ) ) {
            QTimer::singleShot( 0, qApp, []() { QGuiApplication::inputMethod()->show(); } );
         }
      }
      return false;

   case QEvent::Show:
      // a menu or message box shown: the pointer stays above it
      if ( pPointer_ && pPointer_->isVisible() && pObject->isWidgetType() &&
           pObject != pPointer_ && static_cast<QWidget*>( pObject )->isWindow() ) {
         QPointer<PointerQt> pLater( pPointer_ );
         QTimer::singleShot( 0, qApp, [pLater]() { if ( pLater && pLater->isVisible() ) pLater->raise(); } );
      }
      return false;

   default:
      return false;
   }
}

}   // namespace


bool bAndroidWantsKeyboard_qt( QWidget* pWidget )
{
   if ( !pWidget || !pWidget->isEnabled() ) return false;
   if ( !pWidget->testAttribute( Qt::WA_InputMethodEnabled ) ) return false;
   if ( pWidget->inputMethodQuery( Qt::ImReadOnly ).toBool() ) return false;
   return true;
}


QPoint posAndroidPointer_qt()
{
   return s_pInput_qt ? s_pInput_qt->posPointer_.toPoint() : QPoint();
}


void setAndroidPointer_qt( const QPoint& posGlobal )
{
   if ( !s_pInput_qt ) return;
   s_pInput_qt->posPointer_ = posGlobal;
   s_pInput_qt->showPointer();
}


bool bAndroidTouchpadMode_qt()
{
   return s_pInput_qt && s_pInput_qt->bTouchpad_;
}


void setAndroidTouchpadMode_qt( bool bTouchpad )
{
   if ( !s_pInput_qt ) return;
   s_pInput_qt->bTouchpad_ = bTouchpad;
   s_pInput_qt->bTouching_ = false;
   s_pInput_qt->bDirectDown_ = false;   // [patched] Qt port (29.3.0.20)
   if ( s_pInput_qt->pLongPressTimer_ ) s_pInput_qt->pLongPressTimer_->stop();
   if ( s_pInput_qt->bTapPending_ ) {   // the waiting tap's click before the switch
      s_pInput_qt->pTapTimer_->stop();
      s_pInput_qt->bTapPending_ = false;
      s_pInput_qt->click( Qt::LeftButton );
   }
   if ( bTouchpad ) s_pInput_qt->showPointer();
   else if ( s_pInput_qt->pPointer_ ) s_pInput_qt->pPointer_->hide();
   UiSettings::settings().setValue( szTouchModeKey_qt,
      bTouchpad ? QStringLiteral( "touchpad" ) : QStringLiteral( "direct" ) );
}


void androidInputZoomChanged_qt( double dRatioOldOverNew )
{
   // the pointer stays on the same screen pixel: its logical place scales
   if ( !s_pInput_qt ) return;
   s_pInput_qt->posPointer_ *= dRatioOldOverNew;
   if ( s_pInput_qt->pPointer_ && s_pInput_qt->pPointer_->isVisible() ) s_pInput_qt->showPointer();
}


// [patched] Qt port (29.3.0.20), requested by Forrest Cowcat (androidInput_qt.h)
void androidHapticClick_qt()
{
#ifndef __ANDROID__
   fprintf( stderr, "(haptic click)\n" );   // (a Linux test build of this file)
   return;
#else
   QJniEnvironment env;
   QJniObject context = QNativeInterface::QAndroidApplication::context();
   if ( !context.isValid() ) return;
   QJniObject vibrator = context.callObjectMethod( "getSystemService",
      "(Ljava/lang/String;)Ljava/lang/Object;", QJniObject::fromString( QStringLiteral( "vibrator" ) ).object() );
   if ( env.checkAndClearExceptions() || !vibrator.isValid() ) return;
   // VibrationEffect.createPredefined( EFFECT_CLICK = 0 ) (API 29)
   QJniObject effect = QJniObject::callStaticObjectMethod( "android/os/VibrationEffect", "createPredefined",
      "(I)Landroid/os/VibrationEffect;", jint( 0 ) );
   if ( env.checkAndClearExceptions() || !effect.isValid() ) return;
   vibrator.callMethod<void>( "vibrate", "(Landroid/os/VibrationEffect;)V", effect.object() );
   env.checkAndClearExceptions();   // (no VIBRATE permission: a SecurityException, ignored)
#endif
}


QWidget* pAndroidPointerWidget_qt()
{
   return s_pInput_qt ? s_pInput_qt->pPointer_ : nullptr;
}


void androidInputStart_qt( QMenuBar* pMenuBar )
{
   if ( s_pInput_qt ) return;
   s_pInput_qt = new AndroidInputQt();
   AndroidInputQt* pI = s_pInput_qt;

   QSettings& settings = UiSettings::settings();
   pI->bTouchpad_ = settings.value( szTouchModeKey_qt, QStringLiteral( "touchpad" ) ).toString()
                    != QLatin1String( "direct" );
   const QString soSpeed = settings.value( szPointerSpeedKey_qt, QStringLiteral( "normal" ) ).toString();
   pI->dSpeed_ = soSpeed == QLatin1String( "slow" ) ? 0.6 : soSpeed == QLatin1String( "fast" ) ? 1.6 : 1.0;

   pI->bFirmPress_ = settings.value( szFirmPressKey_qt, QStringLiteral( "on" ) ).toString() != QLatin1String( "off" );   // (29.3.0.24)
   pI->bLogPressure_ = settings.value( szLogPressureKey_qt, QStringLiteral( "off" ) ).toString() == QLatin1String( "on" );
   // (29.3.0.27) his light touches, from the last start
   for( const QString& so : settings.value( szFirmLightAreasKey_qt ).toString().split( QLatin1Char( ',' ), Qt::SkipEmptyParts ) ) {
      bool bOK = false;
      const qreal d = so.toDouble( &bOK );
      if ( bOK && d > 0 ) pI->aLightAreas_.append( d );
   }
   while( pI->aLightAreas_.size() > nFirmLightTouches_qt ) pI->aLightAreas_.removeFirst();
   pI->pTapTimer_ = new QTimer( pI );
   pI->pTapTimer_->setSingleShot( true );
   QObject::connect( pI->pTapTimer_, &QTimer::timeout, pI, [pI]() {
      if ( !pI->bTapPending_ ) return;
      pI->bTapPending_ = false;
      pI->click( Qt::LeftButton );
   } );

   // [patched] Qt port (29.3.0.20): Direct Touch's long press: a right
   // click where the finger is, and a click of the motor
   pI->pLongPressTimer_ = new QTimer( pI );
   pI->pLongPressTimer_->setSingleShot( true );
   QObject::connect( pI->pLongPressTimer_, &QTimer::timeout, pI, [pI]() {
      if ( !pI->bDirectDown_ || pI->bDirectPressed_ || pI->bTouchpad_ ) return;
      pI->bDirectLongDone_ = true;
      androidHapticClick_qt();
      pI->posPointer_ = pI->posDirectStart_;
      pI->click( Qt::RightButton );
   } );

   pI->pPointer_ = new PointerQt();
   const QScreen* pScreen = QGuiApplication::primaryScreen();
   pI->posPointer_ = pScreen ? QPointF( pScreen->geometry().center() ) : QPointF( 100, 100 );
   if ( pI->bTouchpad_ ) pI->showPointer();

   qApp->installEventFilter( pI );

   if ( !pMenuBar ) return;

   // Touch: touchpad or direct touch, the pointer's speed
   QMenu* pTouch = pMenuBar->addMenu( QStringLiteral( "Touch" ) );
   QActionGroup* pModes = new QActionGroup( pTouch );
   QAction* pTouchpad = pTouch->addAction( QStringLiteral( "Touchpad (Mouse Pointer)" ) );
   QAction* pDirect = pTouch->addAction( QStringLiteral( "Direct Touch" ) );
   for( QAction* pAction : { pTouchpad, pDirect } ) {
      pAction->setCheckable( true );
      pAction->setActionGroup( pModes );
   }
   pTouchpad->setChecked( pI->bTouchpad_ );
   pDirect->setChecked( !pI->bTouchpad_ );
   QObject::connect( pTouchpad, &QAction::triggered, pTouch, []() { setAndroidTouchpadMode_qt( true ); } );
   QObject::connect( pDirect, &QAction::triggered, pTouch, []() { setAndroidTouchpadMode_qt( false ); } );
   pTouch->addSeparator();
   QMenu* pSpeed = pTouch->addMenu( QStringLiteral( "Pointer Speed" ) );
   QActionGroup* pSpeeds = new QActionGroup( pSpeed );
   struct SpeedQt { const char* szKey; const char* szName; qreal d; };
   const SpeedQt aSpeeds[] = { { "slow", "Slow", 0.6 }, { "normal", "Normal", 1.0 }, { "fast", "Fast", 1.6 } };
   for( const SpeedQt& speed : aSpeeds ) {
      QAction* pAction = pSpeed->addAction( QString::fromLatin1( speed.szName ) );
      pAction->setCheckable( true );
      pAction->setActionGroup( pSpeeds );
      pAction->setChecked( soSpeed == QLatin1String( speed.szKey ) );
      const QString soKey = QString::fromLatin1( speed.szKey );
      const qreal d = speed.d;
      QObject::connect( pAction, &QAction::triggered, pSpeed, [pI, soKey, d]() {
         pI->dSpeed_ = d;
         UiSettings::settings().setValue( szPointerSpeedKey_qt, soKey );
      } );
   }
   // [patched] Qt port (29.3.0.24), requested by Forrest Cowcat: the firm
   // press, and its numbers on the console (to tune it)
   pTouch->addSeparator();
   QAction* pFirm = pTouch->addAction( QStringLiteral( "Firm Press = Left Click (Touchpad)" ) );
   pFirm->setCheckable( true );
   pFirm->setChecked( pI->bFirmPress_ );
   QObject::connect( pFirm, &QAction::toggled, pTouch, [pI]( bool b ) {
      pI->bFirmPress_ = b;
      UiSettings::settings().setValue( szFirmPressKey_qt, b ? "on" : "off" );
   } );
   QAction* pLog = pTouch->addAction( QStringLiteral( "Log Touch Pressure (Console)" ) );
   pLog->setCheckable( true );
   pLog->setChecked( pI->bLogPressure_ );
   QObject::connect( pLog, &QAction::toggled, pTouch, [pI]( bool b ) {
      pI->bLogPressure_ = b;
      UiSettings::settings().setValue( szLogPressureKey_qt, b ? "on" : "off" );
   } );
   pTouch->addSeparator();
   QAction* pHelp = pTouch->addAction( QStringLiteral(
      "Touchpad: 1 finger moves, tap = click, tap + touch again and move = drag, "
      "2-finger tap = right click, 3-finger tap = middle click, 2 fingers = wheel, "
      "press firmly = left button down (move: drag)" ) );
   pHelp->setEnabled( false );
   // [patched] Qt port (29.3.0.20)
   QAction* pHelpDirect = pTouch->addAction( QStringLiteral(
      "Direct Touch: tap = click, move = drag, hold still = right click" ) );
   pHelpDirect->setEnabled( false );
   QAction* pHelpMiddle = pTouch->addAction( QStringLiteral(
      "Both: hold the bottom-left corner (M) + another finger = middle button" ) );
   pHelpMiddle->setEnabled( false );

   // Keyboard: Android's keyboard by hand
   QMenu* pKeyboard = pMenuBar->addMenu( QStringLiteral( "Keyboard" ) );
   pKeyboard->addAction( QStringLiteral( "Show Keyboard" ), qApp, []() {
      QGuiApplication::inputMethod()->show();
   } );
   pKeyboard->addAction( QStringLiteral( "Hide Keyboard" ), qApp, []() {
      QGuiApplication::inputMethod()->hide();
   } );
}

}   // namespace cowkit::originals
