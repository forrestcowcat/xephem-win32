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
// drawing_area_test.cpp -- CowKit 0.16.3: XmDrawingArea (an XmDrawingArea with a backing
// store: callbacks from the event loop, X events with Xlib's fields)

#include <cowkit_motif/Xm/DrawingA_qt.h>

#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QObject>
#include <QPainter>
#include <QTest>
#include <QWheelEvent>
#include <vector>

using namespace cowkit::motif;

class DrawingAreaTest : public QObject {
   Q_OBJECT
private slots:
   void callbacksFromEventLoop()
   {
      XmDrawingArea area;
      int nExpose = 0, nResize = 0;
      std::vector<char> order;
      area.fnExposeCallback_ = [&]() { ++nExpose; order.push_back( 'e' ); };
      area.fnResizeCallback_ = [&]() { ++nResize; order.push_back( 'r' ); };
      area.show();   // (Qt sends resize events to a widget once it has been shown)
      QCoreApplication::processEvents();
      nExpose = nResize = 0; order.clear();
      area.resize( 100, 50 );
      area.resize( 120, 60 );   // several resizes in a row: one resize, one expose
      QCOMPARE( nResize, 0 );   // not before the code that resized has returned
      QCoreApplication::processEvents();
      QCOMPARE( nResize, 1 );
      QCOMPARE( nExpose, 1 );
      QCOMPARE( order, std::vector<char>( { 'r', 'e' } ) );
      area.exposeLater(); area.exposeLater();
      QCoreApplication::processEvents();
      QCOMPARE( nExpose, 2 );
   }
   void resizeEmptiesThePixmap()
   {
      XmDrawingArea area;
      area.colorBackground_ = QColor( 10, 20, 30 );
      area.show();
      area.resize( 40, 30 );
      QCOMPARE( area.pixmap_.size(), QSize( 40, 30 ) );
      { QPainter p( &area.pixmap_ ); p.fillRect( 0, 0, 40, 30, Qt::red ); }
      area.resize( 50, 30 );
      QCOMPARE( area.pixmap_.size(), QSize( 50, 30 ) );
      QCOMPARE( area.pixmap_.toImage().pixelColor( 5, 5 ), QColor( 10, 20, 30 ) );
   }
   void buttonEvents()
   {
      XmDrawingArea area;
      area.resize( 100, 100 );
      std::vector<XEvent> events;
      std::vector<int> reasons;
      int nHandler = 0;
      area.fnButtonPressHandler_ = [&]( XEvent* ) { ++nHandler; QCOMPARE( (int) events.size(), 0 ); };
      area.fnInputCallback_ = [&]( XmDrawingAreaCallbackStruct* p ) {
         reasons.push_back( p->reason ); events.push_back( *p->event );
         QCOMPARE( p->window, (Window) &area ); };
      QMouseEvent press( QEvent::MouseButtonPress, QPointF( 7, 9 ), QPointF( 107, 209 ),
                         Qt::MiddleButton, Qt::MiddleButton, Qt::ShiftModifier | Qt::ControlModifier );
      QApplication::sendEvent( &area, &press );
      QMouseEvent release( QEvent::MouseButtonRelease, QPointF( 8, 10 ), QPointF( 108, 210 ),
                           Qt::MiddleButton, Qt::NoButton, Qt::NoModifier );
      QApplication::sendEvent( &area, &release );
      QCOMPARE( nHandler, 1 );
      QCOMPARE( (int) events.size(), 2 );
      QCOMPARE( reasons[ 0 ], (int) XmCR_INPUT );
      const XButtonEvent& b0 = events[ 0 ].xbutton;
      QCOMPARE( b0.type, (int) ButtonPress );
      QCOMPARE( b0.x, 7 ); QCOMPARE( b0.y, 9 ); QCOMPARE( b0.x_root, 107 ); QCOMPARE( b0.y_root, 209 );
      QCOMPARE( b0.button, (unsigned int) Button2 );
      // X: the state before the event -- the button pressed is not in it yet
      QCOMPARE( b0.state, (unsigned int) ( ShiftMask | ControlMask ) );
      const XButtonEvent& b1 = events[ 1 ].xbutton;
      QCOMPARE( b1.type, (int) ButtonRelease );
      // ... and the button released still is
      QCOMPARE( b1.state, (unsigned int) Button2Mask );
   }
   void motionAndLeave()
   {
      XmDrawingArea area;
      int nMotion = 0, nB1 = 0, nB2 = 0, nLeave = 0;
      unsigned int nState = 0;
      area.fnPointerMotionHandler_ = [&]( XEvent* p ) { ++nMotion; nState = p->xmotion.state;
                                                        QCOMPARE( p->type, (int) MotionNotify ); };
      area.fnButton1MotionHandler_ = [&]( XEvent* ) { ++nB1; };
      area.fnButton2MotionHandler_ = [&]( XEvent* ) { ++nB2; };
      area.fnLeaveHandler_ = [&]( XEvent* p ) { ++nLeave; QCOMPARE( p->type, (int) LeaveNotify ); };
      QMouseEvent move( QEvent::MouseMove, QPointF( 3, 4 ), QPointF( 3, 4 ), Qt::NoButton,
                        Qt::LeftButton, Qt::AltModifier );
      QApplication::sendEvent( &area, &move );
      QEvent leave( QEvent::Leave );
      QApplication::sendEvent( &area, &leave );
      QCOMPARE( nMotion, 1 ); QCOMPARE( nB1, 1 ); QCOMPARE( nB2, 0 ); QCOMPARE( nLeave, 1 );
      QCOMPARE( nState, (unsigned int) ( Mod1Mask | Button1Mask ) );
   }
   void wheelIsButtons4And5()
   {
      XmDrawingArea area;
      std::vector<std::pair<int, unsigned int>> v;
      area.fnInputCallback_ = [&]( XmDrawingAreaCallbackStruct* p ) {
         v.push_back( { p->event->xbutton.type, p->event->xbutton.button } ); };
      QWheelEvent up( QPointF( 1, 1 ), QPointF( 1, 1 ), QPoint(), QPoint( 0, 240 ), Qt::NoButton,
                      Qt::NoModifier, Qt::NoScrollPhase, false );
      QApplication::sendEvent( &area, &up );
      QWheelEvent down( QPointF( 1, 1 ), QPointF( 1, 1 ), QPoint(), QPoint( 0, -60 ), Qt::NoButton,
                        Qt::NoModifier, Qt::NoScrollPhase, false );
      QApplication::sendEvent( &area, &down );
      // two steps up (press + release each), at least one step down
      const std::vector<std::pair<int, unsigned int>> want = {
         { ButtonPress, Button4 }, { ButtonRelease, Button4 }, { ButtonPress, Button4 }, { ButtonRelease, Button4 },
         { ButtonPress, Button5 }, { ButtonRelease, Button5 } };
      QCOMPARE( v, want );
   }
   void keySyms()
   {
      XmDrawingArea area;
      std::vector<unsigned int> v;
      area.fnInputCallback_ = [&]( XmDrawingAreaCallbackStruct* p ) {
         QCOMPARE( p->event->type, (int) KeyPress ); v.push_back( p->event->xkey.keycode ); };
      auto key = [&]( int k, Qt::KeyboardModifiers m, const QString& t ) {
         QKeyEvent e( QEvent::KeyPress, k, m, t ); QApplication::sendEvent( &area, &e ); };
      key( Qt::Key_Left, Qt::NoModifier, QString() );
      key( Qt::Key_PageDown, Qt::NoModifier, QString() );
      key( Qt::Key_Enter, Qt::KeypadModifier, QStringLiteral( "\r" ) );
      key( Qt::Key_A, Qt::ControlModifier, QStringLiteral( "\x01" ) );   // Control: the letter
      key( Qt::Key_G, Qt::NoModifier, QStringLiteral( "g" ) );
      key( Qt::Key_Eacute, Qt::NoModifier, QString( QChar( 0xe9 ) ) );  // Latin-1: its own keysym
      key( Qt::Key_F5, Qt::NoModifier, QString() );                      // not one of them: 0
      const std::vector<unsigned int> want = { XK_Left, XK_Page_Down, XK_Return, 'a', 'g', 0xe9, 0 };
      QCOMPARE( v, want );
      // a key press handler takes the key instead of the input callback
      int nHandler = 0;
      area.fnKeyPressHandler_ = [&]( XEvent* ) { ++nHandler; };
      key( Qt::Key_Escape, Qt::NoModifier, QString() );
      QCOMPARE( nHandler, 1 );
      QCOMPARE( v.size(), want.size() );
   }
   void backgroundResource()
   {
      XmDrawingArea::putBackgroundResource( "cowkitTestArea", "light goldenrod yellow" );
      XmDrawingArea::putBackgroundResource( "cowkitTestArea2", "no such colour" );
      XmDrawingArea area, area2;
      area.setObjectName( QStringLiteral( "cowkitTestArea" ) );
      area2.setObjectName( QStringLiteral( "cowkitTestArea2" ) );
      area.resize( 20, 20 ); area2.resize( 20, 20 );
      area.show(); area2.show();
      QCoreApplication::processEvents();
      QCOMPARE( area.colorBackground_, QColor( 250, 250, 210 ) );
      QCOMPARE( area2.colorBackground_, QColor( Qt::black ) );   // unknown name: nothing put in
   }
};

int runDrawingAreaTest( int argc, char** argv )
{
   DrawingAreaTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "drawing_area_test.moc"
