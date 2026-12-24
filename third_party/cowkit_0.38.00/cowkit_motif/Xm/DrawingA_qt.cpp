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
// CowKit 0.16.3: moved from the Consed Qt port (29.2.5.63, drawingArea_qt.cpp), where it was
// the port's own code (Consed's original code has nothing of it).  The comments still tell
// of Consed, where it was first used.
// drawingArea_qt.cpp -- Qt port only (29).  See drawingArea_qt.h.  From
// 26's XmDrawingAreaQt (xlibOnQt.cpp, v437-v482), without the Xlib
// functions around it.
#include <cowkit_motif/Xm/DrawingA_qt.h>
#include <cowkit_motif/Xlib/x11ColorNames_qt.h>
#include <QPainter>
#include <QMoveEvent>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QTimer>
#include <QHash>
#include <QShowEvent>
#include <QCursor>
#include <QApplication>
#include <string.h>

namespace cowkit::motif {


XmDrawingArea :: XmDrawingArea( QWidget* pParent )
   : QWidget( pParent ), colorBackground_( Qt::black ),
     bExposePending_( false ), bResizePending_( false )
{
   // until it has a size, drawing goes into a 1 x 1 pixmap and is lost, as
   // drawing into an X window that is not mapped yet is (29.0.0.7: the
   // "show all traces" panels are drawn before the scrolled window has
   // placed them)
   pixmap_ = QPixmap( 1, 1 );
   pixmap_.fill( colorBackground_ );
   setMouseTracking( true );                 // PointerMotionMask
   setAttribute( Qt::WA_OpaquePaintEvent );
   setFocusPolicy( Qt::ClickFocus );
}


QSize XmDrawingArea :: sizeHint() const
{
   return sizePreferred_.isValid() ? sizePreferred_ : QWidget::sizeHint();
}


void XmDrawingArea :: damaged( const QRect& rect )
{
   update( rect.adjusted( -2, -2, 2, 2 ) );
}


void XmDrawingArea :: exposeLater()
{
   update();
   if ( bExposePending_ ) return;
   bExposePending_ = true;
   QTimer::singleShot( 0, this, [this]() {
      bExposePending_ = false;
      if ( fnExposeCallback_ ) fnExposeCallback_();
   } );
}




// the background resources put in by changeDefaultToLightBackground, by name
static QHash<QString, QColor>& hashBackgroundResources()
{
   static QHash<QString, QColor> hash;
   return hash;
}


void XmDrawingArea :: putBackgroundResource( const char* szName, const char* szColor )
{
   // CowKit 0.16.3: (Consed: ulGetXColorForColorName, motifutils.cpp, which asserts that the
   // name is known) the X11 color name's color; an unknown name puts in nothing
   QColor color;
   if ( !XParseColor( szColor, color ) ) return;
   hashBackgroundResources()[ QString::fromLatin1( szName ) ] = color;
}


void XmDrawingArea :: showEvent( QShowEvent* pEvent )
{
   QWidget::showEvent( pEvent );
   if ( bBackgroundResourceLookedUp_ ) return;
   bBackgroundResourceLookedUp_ = true;
   auto it = hashBackgroundResources().constFind( objectName() );
   if ( it == hashBackgroundResources().constEnd() ) return;
   colorBackground_ = it.value();
   pixmap_.fill( colorBackground_ );
   exposeLater();
}


void XmDrawingArea :: paintEvent( QPaintEvent* pEvent )
{
   QPainter painter( this );
   painter.fillRect( pEvent->rect(), colorBackground_ );
   if ( !pixmap_.isNull() )
      painter.drawPixmap( pEvent->rect(), pixmap_, pEvent->rect() );
}


void XmDrawingArea :: resizeEvent( QResizeEvent* pEvent )
{
   QWidget::resizeEvent( pEvent );
   // a resized X window has lost its contents: it starts empty, then Xt
   // calls the resize callback and the expose callback
   QPixmap pixmapNew( size().expandedTo( QSize( 1, 1 ) ) );
   pixmapNew.fill( colorBackground_ );
   pixmap_ = pixmapNew;
   update();
   // X delivers ConfigureNotify and Expose through the event queue, after
   // the code that showed or resized the window has returned (the
   // original relies on that, e.g. guiDisplayDigest::createWindow() shows
   // the window before it has made what the expose callback draws), so
   // the callbacks are called from the event loop, once for several
   // resizes in a row
   if ( bResizePending_ ) return;
   bResizePending_ = true;
   QTimer::singleShot( 0, this, [this]() {
      bResizePending_ = false;
      if ( fnResizeCallback_ ) fnResizeCallback_();
      if ( fnExposeCallback_ ) fnExposeCallback_();
   } );
}


static unsigned int nXButtonFromQt( Qt::MouseButton button )
{
   if ( button == Qt::LeftButton ) return Button1;
   if ( button == Qt::MiddleButton ) return Button2;
   if ( button == Qt::RightButton ) return Button3;
   return 0;
}


static unsigned int nXStateFromQt( Qt::KeyboardModifiers modifiers,
                                   Qt::MouseButtons buttons )
{
   unsigned int nState = 0;
   if ( modifiers & Qt::ShiftModifier ) nState |= ShiftMask;
   if ( modifiers & Qt::ControlModifier ) nState |= ControlMask;
   if ( modifiers & Qt::AltModifier ) nState |= Mod1Mask;
   if ( buttons & Qt::LeftButton ) nState |= Button1Mask;
   if ( buttons & Qt::MiddleButton ) nState |= Button2Mask;
   if ( buttons & Qt::RightButton ) nState |= Button3Mask;
   return nState;
}


void XmDrawingArea :: sendButtonEvent( QMouseEvent* pEvent, int nType )
{
   XEvent event;
   memset( &event, 0, sizeof( event ) );
   event.xbutton.type = nType;
   event.xbutton.window = (Window) this;
   event.xbutton.x = pEvent->pos().x();
   event.xbutton.y = pEvent->pos().y();
   // [patched] Qt port (29.2.5.42): Qt 6: globalPosition() (globalPos() is
   // deprecated there, MSVC C4996); Qt 5: globalPos() as before
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
   event.xbutton.x_root = pEvent->globalPosition().toPoint().x();
   event.xbutton.y_root = pEvent->globalPosition().toPoint().y();
#else
   event.xbutton.x_root = pEvent->globalPos().x();
   event.xbutton.y_root = pEvent->globalPos().y();
#endif
   event.xbutton.button = nXButtonFromQt( pEvent->button() );
   // X: the state before the event (the button itself is not in it on a
   // press, and still in it on a release)
   Qt::MouseButtons buttons = pEvent->buttons();
   if ( nType == ButtonPress ) buttons &= ~pEvent->button();
   else buttons |= pEvent->button();
   event.xbutton.state = nXStateFromQt( pEvent->modifiers(), buttons );
   event.xbutton.same_screen = 1;
   // an event handler is called before the input callback, as in Xt
   if ( nType == ButtonPress && fnButtonPressHandler_ )
      fnButtonPressHandler_( &event );
   if ( nType == ButtonRelease && fnButtonReleaseHandler_ )
      fnButtonReleaseHandler_( &event );
   if ( !fnInputCallback_ ) return;
   XmDrawingAreaCallbackStruct cbs;
   cbs.reason = XmCR_INPUT;
   cbs.event = &event;
   cbs.window = (Window) this;
   fnInputCallback_( &cbs );
}


void XmDrawingArea :: mousePressEvent( QMouseEvent* pEvent )
{
   sendButtonEvent( pEvent, ButtonPress );
}


void XmDrawingArea :: mouseReleaseEvent( QMouseEvent* pEvent )
{
   sendButtonEvent( pEvent, ButtonRelease );
}


void XmDrawingArea :: mouseMoveEvent( QMouseEvent* pEvent )
{
   XEvent event;
   memset( &event, 0, sizeof( event ) );
   event.xmotion.type = MotionNotify;
   event.xmotion.window = (Window) this;
   event.xmotion.x = pEvent->pos().x();
   event.xmotion.y = pEvent->pos().y();
   // [patched] Qt port (29.2.5.42): as in sendButtonEvent
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
   event.xmotion.x_root = pEvent->globalPosition().toPoint().x();
   event.xmotion.y_root = pEvent->globalPosition().toPoint().y();
#else
   event.xmotion.x_root = pEvent->globalPos().x();
   event.xmotion.y_root = pEvent->globalPos().y();
#endif
   event.xmotion.state = nXStateFromQt( pEvent->modifiers(), pEvent->buttons() );
   event.xmotion.same_screen = 1;
   if ( fnPointerMotionHandler_ )
      fnPointerMotionHandler_( &event );
   // X keeps sending ButtonNMotion events while the button is down, also
   // outside the window (Qt's implicit mouse grab does the same)
   if ( fnButton1MotionHandler_ && ( pEvent->buttons() & Qt::LeftButton ) )
      fnButton1MotionHandler_( &event );
   if ( fnButton2MotionHandler_ && ( pEvent->buttons() & Qt::MiddleButton ) )
      fnButton2MotionHandler_( &event );
}


// the mouse wheel is buttons 4 (up) and 5 (down) in X: a press and a
// release for each step, to the input callback
void XmDrawingArea :: wheelEvent( QWheelEvent* pEvent )
{
   if ( !fnInputCallback_ ) {
      QWidget::wheelEvent( pEvent );
      return;
   }
   const int nDelta = pEvent->angleDelta().y();
   if ( nDelta == 0 ) return;
   const int nSteps = qMax( 1, qAbs( nDelta ) / 120 );
   for( int nStep = 0; nStep < nSteps; ++nStep ) {
      for( int nType : { (int) ButtonPress, (int) ButtonRelease } ) {
         XEvent event;
         memset( &event, 0, sizeof( event ) );
         event.xbutton.type = nType;
         event.xbutton.window = (Window) this;
         event.xbutton.x = pEvent->position().toPoint().x();
         event.xbutton.y = pEvent->position().toPoint().y();
         event.xbutton.x_root = pEvent->globalPosition().toPoint().x();
         event.xbutton.y_root = pEvent->globalPosition().toPoint().y();
         event.xbutton.button = nDelta > 0 ? Button4 : Button5;
         event.xbutton.state = nXStateFromQt( pEvent->modifiers(), pEvent->buttons() );
         XmDrawingAreaCallbackStruct cbs;
         cbs.reason = XmCR_INPUT;
         cbs.event = &event;
         cbs.window = (Window) this;
         fnInputCallback_( &cbs );
      }
   }
   pEvent->accept();
}


void XmDrawingArea :: leaveEvent( QEvent* )
{
   if ( !fnLeaveHandler_ ) return;
   XEvent event;
   memset( &event, 0, sizeof( event ) );
   event.xany.type = LeaveNotify;
   event.xany.window = (Window) this;
   fnLeaveHandler_( &event );
}


// the X keysym of a key (keysymdef.h's values; Latin-1 characters are their
// own keysyms; with Control, a letter's keysym is the letter, as in X)
static KeySym keySymFromQt( QKeyEvent* pEvent )
{
   switch( pEvent->key() ) {
      case Qt::Key_Left: return XK_Left;
      case Qt::Key_Right: return XK_Right;
      case Qt::Key_Up: return XK_Up;
      case Qt::Key_Down: return XK_Down;
      case Qt::Key_Shift: return XK_Shift_L;
      case Qt::Key_Control: return XK_Control_L;
      case Qt::Key_Backspace: return XK_BackSpace;
      case Qt::Key_Delete: return XK_Delete;
      case Qt::Key_Tab: return XK_Tab;
      case Qt::Key_Return: case Qt::Key_Enter: return XK_Return;
      case Qt::Key_Escape: return XK_Escape;
      case Qt::Key_Home: return XK_Home;
      case Qt::Key_End: return XK_End;
      case Qt::Key_PageUp: return XK_Page_Up;
      case Qt::Key_PageDown: return XK_Page_Down;
      default: break;
   }
   if ( ( pEvent->modifiers() & Qt::ControlModifier ) &&
        pEvent->key() >= Qt::Key_A && pEvent->key() <= Qt::Key_Z )
      return (KeySym) ( 'a' + ( pEvent->key() - Qt::Key_A ) );
   const QString soText = pEvent->text();
   if ( !soText.isEmpty() && soText[0].unicode() >= 0x20 && soText[0].unicode() < 0x100 )
      return (KeySym) soText[0].unicode();
   return 0;
}


void XmDrawingArea :: keyPressEvent( QKeyEvent* pEvent )
{
   if ( !fnKeyPressHandler_ && !fnInputCallback_ ) {
      QWidget::keyPressEvent( pEvent );
      return;
   }
   XEvent event;
   memset( &event, 0, sizeof( event ) );
   event.xkey.type = KeyPress;
   event.xkey.window = (Window) this;
   const QPoint pos = mapFromGlobal( QCursor::pos() );
   event.xkey.x = pos.x();
   event.xkey.y = pos.y();
   event.xkey.state = nXStateFromQt( pEvent->modifiers(), QApplication::mouseButtons() );
   event.xkey.keycode = (unsigned int) keySymFromQt( pEvent );
   event.xkey.same_screen = 1;
   if ( fnKeyPressHandler_ ) {
      fnKeyPressHandler_( &event );
      return;
   }
   XmDrawingAreaCallbackStruct cbs;
   cbs.reason = XmCR_INPUT;
   cbs.event = &event;
   cbs.window = (Window) this;
   fnInputCallback_( &cbs );
}

}   // namespace cowkit::motif
