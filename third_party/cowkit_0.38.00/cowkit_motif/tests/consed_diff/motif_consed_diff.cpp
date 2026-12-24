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
// motif_consed_diff.cpp -- CowKit 0.16.3: Consed's own drawingArea_qt, form_qt, scrollBar_qt,
// scrolledWindow_qt and x11ColorNames_qt (copied from the Consed tree given to CMake as
// COWKIT_CONSED_DIR; global namespace, built without CONSED_RHI_QT) and CowKit's cowkit_motif
// (namespace cowkit::motif) in one program, given the same random inputs: everything they do
// must be the same.  0.16.4: also Consed's sameWidth_qt / fitToFontOnChange_qt, the foreground /
// background helpers, the WM_DELETE_WINDOW filter, the Help menu at the right and the GXxor lines
// (consed_helpers.h: taken out of Consed's files by extract_helpers.py) beside sameWidth,
// Resources_qt, Protocols_qt, MenuHelpWidget_qt and GC_qt.  0.16.5: Consed's two X fonts made
// into QFonts by Consed's code (guiapp.cpp, UiFontPreference_qt.cpp) and by XLoadQueryFont,
// with Consed's own font files (CowKit has no fonts): every letter drawn the same.
//   motif_consed_diff             : prints each kind of difference once; exit code = number
//   motif_consed_diff --negative  : CowKit given slightly different inputs; every part must
//                                   report differences (exit 0 if each does)

#include "drawingArea_qt.h"
#include "form_qt.h"
#include "scrollBar_qt.h"
#include "scrolledWindow_qt.h"
#include "x11ColorNames_qt.h"

#include <cowkit_motif/Xm/DrawingA_qt.h>
#include <cowkit_motif/Xm/Form_qt.h>
#include <cowkit_motif/Xm/ScrollBar_qt.h>
#include <cowkit_motif/Xm/ScrolledW_qt.h>
#include <cowkit_motif/Xlib/x11ColorNames_qt.h>
#include <cowkit_motif/Xlib/GC_qt.h>
#include <cowkit_motif/Xlib/fixedFonts_qt.h>
#include <cowkit_motif/Xm/MenuHelpWidget_qt.h>
#include <cowkit_motif/Xm/Protocols_qt.h>
#include <cowkit_motif/Xm/SameWidth_qt.h>
#include <cowkit_motif/Xt/Resources_qt.h>
#include "consed_helpers.h"   // (made in the build folder)

#include <QFontDatabase>
#include <QFontInfo>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPainter>
#include <QPushButton>
#include <QTest>

#include <QApplication>
#include <QKeyEvent>
#include <QMap>
#include <QMouseEvent>
#include <QRandomGenerator>
#include <QWheelEvent>
#include <cstdio>

namespace ck = cowkit::motif;

namespace {

bool s_bNegative = false;
long s_nChecks = 0;
QMap<QByteArray, int> s_mapDiffs;   // per part and kind: how many

void check( const char* szPart, const QByteArray& abWhat, const QByteArray& abConsed, const QByteArray& abCowKit )
{
   ++s_nChecks;
   if ( abConsed == abCowKit ) return;
   const QByteArray abKey = QByteArray( szPart ) + ": " + abWhat;
   if ( !s_mapDiffs.contains( abKey ) && !s_bNegative )
      std::printf( "DIFF %s\n  Consed: %s\n  CowKit: %s\n", abKey.constData(), abConsed.constData(), abCowKit.constData() );
   s_mapDiffs[ abKey ]++;
}

QRandomGenerator s_rng( 20261201 );
int rnd( int n ) { return (int) s_rng.bounded( (quint32) n ); }
// --negative: a size one pixel wider for CowKit
QSize s2( const QSize& s ) { return s_bNegative ? s + QSize( 1, 0 ) : s; }

// ---------------------------------------------------------------- colors
QByteArray colorText( bool b, const QColor& c ) { return QByteArray::number( b ) + " " + QByteArray::number( c.rgba(), 16 ); }

void colors()
{
   QList<QByteArray> names;
   for( int n = 0; ::ax11NamedColors[ n ].szName; ++n ) names << ::ax11NamedColors[ n ].szName;
   int nCowKit = 0;
   while( ck::ax11NamedColors[ nCowKit ].szName ) ++nCowKit;
   check( "colors", "table size", QByteArray::number( names.size() ), QByteArray::number( nCowKit ) );
   for( int n = 0; n < names.size() && n < nCowKit; ++n ) {
      const auto& a = ::ax11NamedColors[ n ]; const auto& b = ck::ax11NamedColors[ n ];
      check( "colors", "table entry", QByteArray( a.szName ) + QByteArray::number( a.ucRed ) + "," + QByteArray::number( a.ucGreen ) + "," + QByteArray::number( a.ucBlue ),
                                      QByteArray( b.szName ) + QByteArray::number( b.ucRed ) + "," + QByteArray::number( b.ucGreen ) + "," + QByteArray::number( b.ucBlue ) );
   }
   QList<QByteArray> inputs = names;
   const char* extra[] = { "rebeccapurple", "transparent", "#fff", "#12345", "#1234567", "#zzzzzz", "", " ", "grey 77",
                           "GREY77", "Navy Blue", "navy  blue", "no such colour", "#AbCdEf", "darkgrey", "lightgoldenrodyellow" };
   for( const char* sz : extra ) inputs << sz;
   for( int i = 0; i < 20000; ++i ) {
      QByteArray ab = names[ rnd( names.size() ) ];
      for( char& ch : ab ) if ( rnd( 3 ) == 0 ) ch = (char) toupper( (unsigned char) ch );
      if ( rnd( 2 ) ) ab.insert( rnd( ab.size() + 1 ), ' ' );
      if ( rnd( 10 ) == 0 ) ab.append( 'x' );
      inputs << ab;
      inputs << "#" + QByteArray::number( s_rng.bounded( 0x1000000u ) + 0x1000000u, 16 ).mid( 1 );
   }
   for( const QByteArray& ab : inputs ) {
      QColor c1, c2;
      const bool b1 = ::bLookUpX11ColorName( ab.constData(), c1 );
      QByteArray ab2 = ab;
      if ( s_bNegative && !ab2.isEmpty() && ab2[ 0 ] != '#' ) ab2.append( '1' );
      const bool b2 = ck::XParseColor( ab2.constData(), c2 );
      check( "colors", "lookup", ab + " -> " + colorText( b1, c1 ), ab + " -> " + colorText( b2, c2 ) );
   }
   QColor c1, c2;
   check( "colors", "null", QByteArray::number( ::bLookUpX11ColorName( nullptr, c1 ) ), QByteArray::number( ck::XParseColor( nullptr, c2 ) ) );
}

// ---------------------------------------------------------------- scroll bar
template<class Bar> QByteArray barState( Bar& bar, int nSignals )
{
   return QByteArray::number( bar.minimum() ) + " " + QByteArray::number( bar.maximum() ) + " " +
          QByteArray::number( bar.pageStep() ) + " " + QByteArray::number( bar.singleStep() ) + " " +
          QByteArray::number( bar.value() ) + " " + QByteArray::number( bar.nXmMinimum() ) + " " +
          QByteArray::number( bar.nXmMaximum() ) + " " + QByteArray::number( bar.nXmSliderSize() ) + " " +
          QByteArray::number( bar.nXmIncrement() ) + " " + QByteArray::number( bar.nXmPageIncrement() ) + " " +
          QByteArray::number( bar.nXmValue() ) + " signals " + QByteArray::number( nSignals );
}

void scrollBars()
{
   for( int nRun = 0; nRun < 300; ++nRun ) {
      const Qt::Orientation o = rnd( 2 ) ? Qt::Horizontal : Qt::Vertical;
      ::XmScrollBarQt a( o ); ck::XmScrollBar b( o );
      int nA = 0, nB = 0;
      QObject::connect( &a, &QAbstractSlider::valueChanged, [&]( int ) { ++nA; } );
      QObject::connect( &b, &QAbstractSlider::valueChanged, [&]( int ) { ++nB; } );
      for( int nOp = 0; nOp < 60; ++nOp ) {
         const int k = rnd( 9 ), v = rnd( 3000 ) - 500;
         const int v2 = s_bNegative ? v + 1 : v;
         switch( k ) {
         case 0: a.setXmMinimum( v ); b.setXmMinimum( v2 ); break;
         case 1: a.setXmMaximum( v ); b.setXmMaximum( v2 ); break;
         case 2: a.setXmSliderSize( v ); b.setXmSliderSize( v2 ); break;
         case 3: a.setXmIncrement( v ); b.setXmIncrement( v2 ); break;
         case 4: a.setXmPageIncrement( v ); b.setXmPageIncrement( v2 ); break;
         case 5: a.setXmValue( v ); b.setXmValue( v2 ); break;
         default: {
            const QAbstractSlider::SliderAction acts[] = { QAbstractSlider::SliderPageStepAdd, QAbstractSlider::SliderPageStepSub,
               QAbstractSlider::SliderSingleStepAdd, QAbstractSlider::SliderSingleStepSub, QAbstractSlider::SliderToMinimum,
               QAbstractSlider::SliderToMaximum };
            const auto act = acts[ rnd( 6 ) ];
            a.triggerAction( act ); b.triggerAction( act );
         } }
         check( "scroll bar", "state after an operation", barState( a, nA ), barState( b, nB ) );
      }
   }
}

// ---------------------------------------------------------------- form
template<class Form> QByteArray formState( Form& f, const QList<QWidget*>& children )
{
   QByteArray ab = "min " + QByteArray::number( f.minimumSizeHint().width() ) + "x" + QByteArray::number( f.minimumSizeHint().height() ) +
                   " hint " + QByteArray::number( f.sizeHint().width() ) + "x" + QByteArray::number( f.sizeHint().height() ) + ":";
   for( QWidget* p : children ) {
      const QRect r = p->geometry();
      ab += " " + QByteArray::number( r.x() ) + "," + QByteArray::number( r.y() ) + "," + QByteArray::number( r.width() ) + "," + QByteArray::number( r.height() );
   }
   return ab;
}

void forms()
{
   for( int nRun = 0; nRun < 200; ++nRun ) {
      ::XmFormQt fa; ck::XmForm fb;
      QList<QWidget*> ca, cb;
      const int nChildren = 1 + rnd( 6 );
      for( int i = 0; i < nChildren; ++i ) {
         ca << new QWidget( &fa ); cb << new QWidget( &fb );
         const QSize m( rnd( 80 ), rnd( 60 ) );
         ca.last()->setMinimumSize( m ); cb.last()->setMinimumSize( m );
      }
      QCoreApplication::processEvents();
      for( int nOp = 0; nOp < 30; ++nOp ) {
         const int k = rnd( 6 ), i = rnd( nChildren ), v = rnd( 120 );
         const int v2 = s_bNegative ? v + 1 : v;
         switch( k ) {
         case 0: fa.setXmFractionBase( v ); fb.setXmFractionBase( v2 ); break;
         case 1: fa.setXmTopPosition( ca[ i ], v ); fb.setXmTopPosition( cb[ i ], v2 ); break;
         case 2: fa.setXmBottomPosition( ca[ i ], v ); fb.setXmBottomPosition( cb[ i ], v2 ); break;
         case 3: { const QSize s( 1 + rnd( 400 ), 1 + rnd( 400 ) ); fa.resize( s ); fb.resize( s ); break; }
         case 4: ca[ i ]->hide(); cb[ i ]->hide(); break;
         case 5: ca[ i ]->show(); cb[ i ]->show(); break;
         }
         QCoreApplication::processEvents();
         check( "form", "geometry and sizes after an operation", formState( fa, ca ), formState( fb, cb ) );
      }
   }
}

// ---------------------------------------------------------------- drawing area
// what the callbacks of one area saw, as text (the window field as "self" / other)
template<class Area, class Ev, class Cbs> void hook( Area& area, QByteArray& log )
{
   auto ev = [&area]( const char* sz, Ev* p ) {
      QByteArray ab = QByteArray( sz ) + " type " + QByteArray::number( p->type );
      if ( p->type == 4 || p->type == 5 )   // ButtonPress / ButtonRelease
         ab += " " + QByteArray::number( p->xbutton.x ) + "," + QByteArray::number( p->xbutton.y ) + " root " +
               QByteArray::number( p->xbutton.x_root ) + "," + QByteArray::number( p->xbutton.y_root ) + " button " +
               QByteArray::number( p->xbutton.button ) + " state " + QByteArray::number( p->xbutton.state ) +
               " same " + QByteArray::number( p->xbutton.same_screen ) + ( p->xbutton.window == (decltype( p->xbutton.window )) &area ? " self" : " other" );
      else if ( p->type == 6 )
         ab += " " + QByteArray::number( p->xmotion.x ) + "," + QByteArray::number( p->xmotion.y ) + " root " +
               QByteArray::number( p->xmotion.x_root ) + "," + QByteArray::number( p->xmotion.y_root ) +
               " state " + QByteArray::number( p->xmotion.state ) + ( p->xmotion.window == (decltype( p->xmotion.window )) &area ? " self" : " other" );
      else if ( p->type == 2 )
         ab += " key " + QByteArray::number( p->xkey.keycode ) + " state " + QByteArray::number( p->xkey.state );
      return ab + "\n";
   };
   area.fnExposeCallback_ = [&log]() { log += "expose\n"; };
   area.fnResizeCallback_ = [&log, &area]() { log += "resize " + QByteArray::number( area.pixmap_.width() ) + "x" + QByteArray::number( area.pixmap_.height() ) + "\n"; };
   area.fnInputCallback_ = [&log, ev]( Cbs* p ) { log += "input reason " + QByteArray::number( p->reason ) + " " + ev( "", p->event ); };
   area.fnPointerMotionHandler_ = [&log, ev]( Ev* p ) { log += ev( "motion", p ); };
   area.fnButtonPressHandler_ = [&log, ev]( Ev* p ) { log += ev( "press", p ); };
   area.fnButtonReleaseHandler_ = [&log, ev]( Ev* p ) { log += ev( "release", p ); };
   area.fnButton1MotionHandler_ = [&log, ev]( Ev* p ) { log += ev( "b1motion", p ); };
   area.fnButton2MotionHandler_ = [&log, ev]( Ev* p ) { log += ev( "b2motion", p ); };
   area.fnLeaveHandler_ = [&log, ev]( Ev* p ) { log += ev( "leave", p ); };
}

void drawingAreas()
{
   const Qt::MouseButton buttons[] = { Qt::LeftButton, Qt::MiddleButton, Qt::RightButton, Qt::BackButton };
   const Qt::KeyboardModifiers mods[] = { Qt::NoModifier, Qt::ShiftModifier, Qt::ControlModifier, Qt::AltModifier,
      Qt::ShiftModifier | Qt::ControlModifier, Qt::ControlModifier | Qt::AltModifier, Qt::KeypadModifier };
   for( int nRun = 0; nRun < 100; ++nRun ) {
      ::XmDrawingAreaQt a; ck::XmDrawingArea b;
      QByteArray la, lb;
      hook< ::XmDrawingAreaQt, ::XEvent, ::XmDrawingAreaCallbackStruct >( a, la );
      hook< ck::XmDrawingArea, ck::XEvent, ck::XmDrawingAreaCallbackStruct >( b, lb );
      const bool bKeyHandler = rnd( 3 ) == 0;
      if ( bKeyHandler ) {
         a.fnKeyPressHandler_ = [&la]( ::XEvent* p ) { la += "keyhandler " + QByteArray::number( p->xkey.keycode ) + "\n"; };
         b.fnKeyPressHandler_ = [&lb]( ck::XEvent* p ) { lb += "keyhandler " + QByteArray::number( p->xkey.keycode ) + "\n"; };
      }
      if ( rnd( 4 ) == 0 ) { a.fnInputCallback_ = nullptr; b.fnInputCallback_ = nullptr; }
      for( int nOp = 0; nOp < 80; ++nOp ) {
         const int k = rnd( 8 );
         const QPointF pos( rnd( 300 ), rnd( 300 ) ), glob( rnd( 2000 ), rnd( 2000 ) );
         const QPointF pos2 = s_bNegative ? pos + QPointF( 1, 0 ) : pos;
         const Qt::MouseButton btn = buttons[ rnd( 4 ) ];
         Qt::MouseButtons held = Qt::MouseButtons::fromInt( rnd( 8 ) );
         const Qt::KeyboardModifiers m = mods[ rnd( 7 ) ];
         auto both = [&]( QEvent& ea, QEvent& eb ) { QApplication::sendEvent( &a, &ea ); QApplication::sendEvent( &b, &eb ); };
         switch( k ) {
         case 0: { QMouseEvent ea( QEvent::MouseButtonPress, pos, glob, btn, held | btn, m );
                   QMouseEvent eb( QEvent::MouseButtonPress, pos2, glob, btn, held | btn, m ); both( ea, eb ); break; }
         case 1: { QMouseEvent ea( QEvent::MouseButtonRelease, pos, glob, btn, held & ~btn, m );
                   QMouseEvent eb( QEvent::MouseButtonRelease, pos2, glob, btn, held & ~btn, m ); both( ea, eb ); break; }
         case 2: { QMouseEvent ea( QEvent::MouseMove, pos, glob, Qt::NoButton, held, m );
                   QMouseEvent eb( QEvent::MouseMove, pos2, glob, Qt::NoButton, held, m ); both( ea, eb ); break; }
         case 3: { const QPoint d( 0, ( rnd( 9 ) - 4 ) * 60 );
                   QWheelEvent ea( pos, glob, QPoint(), d, held, m, Qt::NoScrollPhase, false );
                   QWheelEvent eb( pos2, glob, QPoint(), d, held, m, Qt::NoScrollPhase, false ); both( ea, eb ); break; }
         case 4: { const int keys[] = { Qt::Key_Left, Qt::Key_Right, Qt::Key_Up, Qt::Key_Down, Qt::Key_Shift, Qt::Key_Control,
                     Qt::Key_Backspace, Qt::Key_Delete, Qt::Key_Tab, Qt::Key_Return, Qt::Key_Enter, Qt::Key_Escape, Qt::Key_Home,
                     Qt::Key_End, Qt::Key_PageUp, Qt::Key_PageDown, Qt::Key_F1, Qt::Key_Space, Qt::Key_A + rnd( 26 ), Qt::Key_0 + rnd( 10 ) };
                   const int key = keys[ rnd( 20 ) ];
                   QString t;
                   const int nText = rnd( 4 );
                   if ( nText == 1 ) t = QString( QChar( 0x20 + rnd( 95 ) ) );
                   else if ( nText == 2 ) t = QString( QChar( 0xa0 + rnd( 96 ) ) );
                   else if ( nText == 3 ) t = QString( QChar( 0x100 + rnd( 500 ) ) );
                   const int key2 = s_bNegative ? Qt::Key_F2 : key;
                   const QString t2 = s_bNegative ? QString() : t;
                   QKeyEvent ea( QEvent::KeyPress, key, m, t ), eb( QEvent::KeyPress, key2, m, t2 ); both( ea, eb ); break; }
         case 5: { QEvent ea( QEvent::Leave ), eb( QEvent::Leave ); both( ea, eb ); break; }
         case 6: { const QSize s( 1 + rnd( 300 ), 1 + rnd( 300 ) ); a.resize( s ); b.resize( s2( s ) ); break; }
         case 7: a.exposeLater(); b.exposeLater(); break;
         }
         if ( rnd( 3 ) == 0 ) QCoreApplication::processEvents();
      }
      QCoreApplication::processEvents();
      la += "pixmap " + QByteArray::number( a.pixmap_.width() ) + "x" + QByteArray::number( a.pixmap_.height() ) + "\n";
      lb += "pixmap " + QByteArray::number( b.pixmap_.width() ) + "x" + QByteArray::number( b.pixmap_.height() ) + "\n";
      // each event's line, so a difference names the first event that differs
      const QList<QByteArray> va = la.split( '\n' ), vb = lb.split( '\n' );
      for( int i = 0; i < qMax( va.size(), vb.size() ); ++i )
         check( "drawing area", "callbacks seen", va.value( i ), vb.value( i ) );
   }
   // background resources: every X11 name
   for( int n = 0; ::ax11NamedColors[ n ].szName; n += 7 ) {
      const QByteArray abArea = "cowkitDiffArea" + QByteArray::number( n );
      const char* szColor = ::ax11NamedColors[ n ].szName;
      ::XmDrawingAreaQt::putBackgroundResource( abArea.constData(), szColor );
      ck::XmDrawingArea::putBackgroundResource( abArea.constData(), s_bNegative ? "red" : szColor );
      ::XmDrawingAreaQt a; ck::XmDrawingArea b;
      a.setObjectName( QString::fromLatin1( abArea ) ); b.setObjectName( QString::fromLatin1( abArea ) );
      a.resize( 10, 10 ); b.resize( 10, 10 ); a.show(); b.show();
      QCoreApplication::processEvents();
      check( "drawing area", "background resource", QByteArray::number( a.colorBackground_.rgba(), 16 ),
             QByteArray::number( b.colorBackground_.rgba(), 16 ) );
   }
}

// ---------------------------------------------------------------- scrolled window
void scrolledWindows()
{
   for( int nRun = 0; nRun < 50; ++nRun ) {
      ::XmScrolledWindowQt a; ck::XmScrolledWindow b;
      QByteArray la, lb;
      a.fnClipWindowResizeCallback_ = [&]() { la += QByteArray::number( a.viewport()->width() ) + "x" + QByteArray::number( a.viewport()->height() ) + " "; };
      b.fnClipWindowResizeCallback_ = [&]() { lb += QByteArray::number( b.viewport()->width() ) + "x" + QByteArray::number( b.viewport()->height() ) + " "; };
      QWidget* wa = new QWidget; QWidget* wb = new QWidget;
      const QSize sc( rnd( 800 ), rnd( 800 ) );
      wa->resize( sc ); wb->resize( sc );
      a.setWidget( wa ); b.setWidget( wb );
      a.show(); b.show();
      for( int nOp = 0; nOp < 20; ++nOp ) {
         const QSize s( 50 + rnd( 500 ), 50 + rnd( 500 ) );
         a.resize( s ); b.resize( s2( s ) );
         if ( rnd( 2 ) ) QCoreApplication::processEvents();
      }
      QCoreApplication::processEvents();
      check( "scrolled window", "clip window resize callbacks", la, lb );
   }
}


// ---------------------------------------------------------------- 0.16.4: the helpers
QString randomLabel()
{
   static const QStringList words = { "OK", "Clear", "Show Contig", "Navigate", "牛猫", "W", "i", "", "Search for String" };
   QString so;
   for ( int n = rnd( 3 ); n >= 0; --n ) so += words[ rnd( words.size() ) ] + ( rnd( 2 ) ? " " : "" );
   return so;
}
QByteArray widths( std::initializer_list<QWidget*> list )
{
   QByteArray ab;
   for ( QWidget* p : list ) ab += QByteArray::number( p->minimumWidth() ) + "-" + QByteArray::number( p->maximumWidth() ) + " ";
   return ab;
}

void sameWidths()
{
   const char* P = "same width";
   for ( int nRound = 0; nRound < 300; ++nRound ) {
      QWidget fa, fb;
      QList<QWidget*> la, lb;
      const int nWidgets = 1 + rnd( 5 );
      for ( int n = 0; n < nWidgets; ++n ) {
         const QString so = randomLabel();
         const QString soB = s_bNegative && n == 0 ? so + "WW" : so;
         if ( rnd( 2 ) ) { la << new QPushButton( so, &fa ); lb << new QPushButton( soB, &fb ); }
         else { la << new QLabel( so, &fa ); lb << new QLabel( soB, &fb ); }
         if ( rnd( 4 ) == 0 ) { const int nFixed = rnd( 300 ); la.last()->setFixedWidth( nFixed ); lb.last()->setFixedWidth( nFixed ); }
      }
      auto runA = [&]() { switch ( la.size() ) {
         case 1: sameWidth_qt( { la[0] } ); break; case 2: sameWidth_qt( { la[0], la[1] } ); break;
         case 3: sameWidth_qt( { la[0], la[1], la[2] } ); break; case 4: sameWidth_qt( { la[0], la[1], la[2], la[3] } ); break;
         default: sameWidth_qt( { la[0], la[1], la[2], la[3], la[4] } ); } };
      auto runB = [&]() { switch ( lb.size() ) {
         case 1: ck::sameWidth( { lb[0] } ); break; case 2: ck::sameWidth( { lb[0], lb[1] } ); break;
         case 3: ck::sameWidth( { lb[0], lb[1], lb[2] } ); break; case 4: ck::sameWidth( { lb[0], lb[1], lb[2], lb[3] } ); break;
         default: ck::sameWidth( { lb[0], lb[1], lb[2], lb[3], lb[4] } ); } };
      int nCallsA = 0, nCallsB = 0;
      fa.installEventFilter( new fitToFontOnChange_qt( &fa, [&]() { ++nCallsA; runA(); } ) );
      fb.installEventFilter( new ck::FitToFontOnChange( &fb, [&]() { ++nCallsB; runB(); } ) );
      runA(); runB();
      auto all = []( const QList<QWidget*>& l ) { QByteArray ab; for ( QWidget* p : l ) ab += widths( { p } ); return ab; };
      check( P, "widths", all( la ), all( lb ) );
      for ( int nOp = 0; nOp < 4; ++nOp ) {
         QFont font = fa.font();
         font.setPixelSize( 6 + rnd( 30 ) );
         font.setBold( rnd( 2 ) );
         const int nTimes = 1 + rnd( 3 );
         for ( int n = 0; n < nTimes; ++n ) { fa.setFont( font ); fb.setFont( font ); }
         check( P, "calls before the event loop", QByteArray::number( nCallsA ), QByteArray::number( nCallsB ) );
         QCoreApplication::processEvents();
         check( P, "calls", QByteArray::number( nCallsA ), QByteArray::number( nCallsB ) );
         check( P, "widths after a font change", all( la ), all( lb ) );
      }
      if ( nRound % 50 == 0 ) {   // the application's font (posted to the widgets)
         QWidget ga, gb;
         QPushButton* pa = new QPushButton( randomLabel(), &ga );
         QPushButton* pb = new QPushButton( pa->text(), &gb );
         int nA = 0, nB = 0;
         ga.installEventFilter( new fitToFontOnChange_qt( &ga, [&]() { ++nA; sameWidth_qt( { pa } ); } ) );
         gb.installEventFilter( new ck::FitToFontOnChange( &gb, [&]() { ++nB; ck::sameWidth( { pb } ); } ) );
         const QFont fontApp = QApplication::font();
         QFont fontBig = fontApp; fontBig.setPixelSize( 10 + rnd( 30 ) );
         QApplication::setFont( fontBig );
         QTest::qWait( 20 );
         check( P, "application font calls", QByteArray::number( nA ), QByteArray::number( s_bNegative ? nB + 1 : nB ) );
         check( P, "application font widths", widths( { pa } ), widths( { pb } ) );
         QApplication::setFont( fontApp );
         QTest::qWait( 20 );
      }
   }
}

QByteArray paletteText( QWidget* p )
{
   QByteArray ab = "fill " + QByteArray::number( p->autoFillBackground() ) + " set " + QByteArray::number( p->testAttribute( Qt::WA_SetPalette ) );
   for ( int nRole = 0; nRole < QPalette::NColorRoles; ++nRole )
      for ( QPalette::ColorGroup group : { QPalette::Active, QPalette::Inactive, QPalette::Disabled } )
         ab += " " + QByteArray::number( p->palette().color( group, QPalette::ColorRole( nRole ) ).rgba(), 16 );
   return ab;
}

void resources()
{
   const char* P = "resources";
   QWidget fa, fb;
   QPalette palForm = fa.palette();
   palForm.setColor( QPalette::Window, QColor( 0x20, 0x30, 0x40 ) );
   fa.setPalette( palForm ); fb.setPalette( palForm );
   QList<QWidget*> la = { new QLineEdit( &fa ), new QLabel( "x", &fa ), new QWidget( &fa ) };
   QList<QWidget*> lb = { new QLineEdit( &fb ), new QLabel( "x", &fb ), new QWidget( &fb ) };
   const QPalette palApp = QApplication::palette();
   const Pixel pixText = palApp.color( QPalette::Text ).rgb() & 0xFFFFFF, pixBase = palApp.color( QPalette::Base ).rgb() & 0xFFFFFF;
   for ( int nOp = 0; nOp < 3000; ++nOp ) {
      const int n = rnd( la.size() );
      if ( rnd( 3 ) ) {
         Pixel pixF, pixB;
         switch ( rnd( 4 ) ) {
         case 0: pixF = pixText; pixB = pixBase; break;   // the widget's own colours back
         case 1: pixF = pixText; pixB = s_rng.generate() & 0xFFFFFF; break;
         case 2: pixF = s_rng.generate(); pixB = s_rng.generate(); break;   // with a top byte
         default: pixF = s_rng.generate() & 0xFFFFFF; pixB = s_rng.generate() & 0xFFFFFF; break;
         }
         setForegroundAndBackground_qt( la[ n ], pixF, pixB );
         ck::XtSetForegroundBackground( lb[ n ], s_bNegative ? pixF ^ 1 : pixF, pixB );
         check( P, "palette after set", paletteText( la[ n ] ), paletteText( lb[ n ] ) );
      }
      Pixel aF = 0, aB = 0, bF = 0, bB = 0;
      getForegroundAndBackground_qt( la[ n ], aF, aB );
      ck::XtGetForegroundBackground( lb[ n ], bF, bB );
      check( P, "get", QByteArray::number( qulonglong( aF ) ) + " " + QByteArray::number( qulonglong( aB ) ),
                       QByteArray::number( qulonglong( bF ) ) + " " + QByteArray::number( qulonglong( bB ) ) );
   }
}

struct CloseCalls { QByteArray ab; QWidget* pShell = nullptr; };
void cbCloseA( Widget wid, XtPointer closure, XtPointer callData )
{
   CloseCalls* p = static_cast<CloseCalls*>( closure );
   p->ab += QByteArray( wid == p->pShell ? "shell" : "other" ) + ( callData ? " data" : " null" ) + ";";
}

void protocols()
{
   const char* P = "protocols";
   for ( int nRound = 0; nRound < 100; ++nRound ) {
      QWidget sa, sb;
      QWidget* pChildA = new QWidget( &sa );
      QWidget* pChildB = new QWidget( &sb );
      CloseCalls ca, cb;
      ca.pShell = &sa; cb.pShell = &sb;
      const int nFilters = 1 + ( rnd( 5 ) == 0 );   // sometimes two, as nothing stops a program
      for ( int n = 0; n < nFilters; ++n ) {
         handleWindowManagerDelete2( &sa, cbCloseA, &ca );
         ck::XmAddWMProtocolCallback( &sb, cbCloseA, &cb );
      }
      if ( rnd( 2 ) ) { sa.show(); sb.show(); }
      for ( int nOp = 0; nOp < 6; ++nOp ) {
         QByteArray abA, abB;
         switch ( rnd( 4 ) ) {
         case 0: { QCloseEvent ea, eb; QCoreApplication::sendEvent( &sa, &ea ); QCoreApplication::sendEvent( &sb, &eb );
                   abA = "event accepted " + QByteArray::number( ea.isAccepted() ); abB = "event accepted " + QByteArray::number( eb.isAccepted() ); break; }
         case 1: abA = "close " + QByteArray::number( sa.close() ); abB = "close " + QByteArray::number( sb.close() ); break;
         case 2: abA = "child close " + QByteArray::number( pChildA->close() ); abB = "child close " + QByteArray::number( pChildB->close() ); break;
         case 3: pChildA->show(); pChildB->show(); sa.show(); sb.show(); break;
         }
         if ( s_bNegative && nOp == 5 ) { QCloseEvent e; QCoreApplication::sendEvent( &sb, &e ); }
         check( P, "the call", abA, abB );
         check( P, "callbacks", ca.ab, cb.ab );
         check( P, "visible", QByteArray::number( sa.isVisible() ) + QByteArray::number( pChildA->isVisible() ),
                              QByteArray::number( sb.isVisible() ) + QByteArray::number( pChildB->isVisible() ) );
      }
      check( P, "filters", QByteArray::number( sa.children().size() ), QByteArray::number( sb.children().size() ) );
   }
}

QByteArray menuBarText( QMenuBar* pBar )
{
   QByteArray ab;
   for ( QAction* p : pBar->actions() ) ab += "[" + p->text().toUtf8() + "]";
   for ( Qt::Corner corner : { Qt::TopLeftCorner, Qt::TopRightCorner } ) {
      QWidget* p = pBar->cornerWidget( corner );
      ab += " corner " + QByteArray::number( corner ) + ( p ? QByteArray( p->metaObject()->className() ) : QByteArray( "none" ) );
      if ( QMenuBar* pRight = qobject_cast<QMenuBar*>( p ) ) ab += " " + menuBarText( pRight ) + " parent " + QByteArray::number( pRight->parentWidget() == pBar );
   }
   return ab;
}

void helpMenus()
{
   const char* P = "help menu";
   for ( int nRound = 0; nRound < 30; ++nRound ) {
      QMainWindow wa, wb;
      const int nMenus = rnd( 6 );
      for ( int n = 0; n < nMenus; ++n ) {
         const QString so = randomLabel();
         wa.menuBar()->addMenu( so ); wb.menuBar()->addMenu( so );
      }
      QMenu* pa = consedHelpMenu( wa.menuBar() );
      QMenu* pb = ck::XmMenuHelpWidget( wb.menuBar(), s_bNegative ? QStringLiteral( "Help " ) : QStringLiteral( "Help" ) );
      check( P, "menu", pa->title().toUtf8() + " " + QByteArray::number( pa->actions().size() ), pb->title().toUtf8() + " " + QByteArray::number( pb->actions().size() ) );
      for ( int n = rnd( 4 ); n > 0; --n ) { const QString so = randomLabel(); pa->addAction( so ); pb->addAction( so ); }
      check( P, "menu bar", menuBarText( wa.menuBar() ), menuBarText( wb.menuBar() ) );
      const QSize size( 200 + rnd( 600 ), 100 + rnd( 300 ) );
      wa.resize( size ); wb.resize( size );
      wa.show(); wb.show();
      const bool bA = QTest::qWaitForWindowExposed( &wa ), bB = QTest::qWaitForWindowExposed( &wb );
      check( P, "shown", QByteArray::number( bA ) + QByteArray::number( bB ), "11" );
      const QImage ia = wa.menuBar()->grab().toImage(), ib = wb.menuBar()->grab().toImage();
      check( P, "menu bar picture", QByteArray::number( qHashBits( ia.constBits(), ia.sizeInBytes() ) ) + " " + QByteArray::number( ia.width() ),
                                    QByteArray::number( qHashBits( ib.constBits(), ib.sizeInBytes() ) ) + " " + QByteArray::number( ib.width() ) );
      QWidget* ra = wa.menuBar()->cornerWidget( Qt::TopRightCorner ), *rb = wb.menuBar()->cornerWidget( Qt::TopRightCorner );
      check( P, "corner geometry", QByteArray::number( ra->x() ) + "," + QByteArray::number( ra->width() ),
                                   QByteArray::number( rb->x() ) + "," + QByteArray::number( rb->width() ) );
   }
}

void gcs()
{
   const char* P = "gc";
   for ( int nRound = 0; nRound < 200; ++nRound ) {
      QImage ia( 1 + rnd( 120 ), 1 + rnd( 120 ), rnd( 2 ) ? QImage::Format_RGB32 : QImage::Format_ARGB32_Premultiplied );
      ia.fill( QColor::fromRgb( s_rng.generate() ) );
      QImage ib = ia;
      for ( int nOp = 0; nOp < 10; ++nOp ) {
         const bool bXor = rnd( 2 );
         const QRect rect( rnd( ia.width() ), rnd( ia.height() ), rnd( 80 ), rnd( 80 ) );
         const QColor color = QColor::fromRgb( s_rng.generate() );
         QPainter pa( &ia ), pb( &ib );
         consedSetXor( pa, bXor );
         const bool bDone = ck::XSetFunction( pb, bXor ? ck::GXxor : ck::GXcopy );
         check( P, "function", "1", QByteArray::number( bDone ) );
         if ( rnd( 2 ) ) { pa.fillRect( rect, color ); pb.fillRect( rect, s_bNegative ? color.lighter( 101 ) : color ); }
         else {
            const QPen pen( color, rnd( 4 ) );
            pa.setPen( pen ); pb.setPen( pen );
            pa.drawLine( rect.topLeft(), rect.bottomRight() ); pb.drawLine( rect.topLeft(), rect.bottomRight() );
            if ( s_bNegative ) pb.drawPoint( rect.topLeft() );
         }
      }
      check( P, "picture", QByteArray( (const char*) ia.constBits(), ia.sizeInBytes() ), QByteArray( (const char*) ib.constBits(), ib.sizeInBytes() ) );
   }
}

// 0.16.5: the X fonts (Consed's files, added from the Consed tree); before they are added Consed
// falls back to the system's fixed font (9x15) or a default font (7x13B), as the program does
QByteArray fontText( const QFont& f )
{
   return f.family().toUtf8() + " " + QByteArray::number( f.pixelSize() ) + " fixed " + QByteArray::number( f.fixedPitch() ) +
          " kerning " + QByteArray::number( f.kerning() ) + " strategy " + QByteArray::number( int( f.styleStrategy() ) ) +
          " hint " + QByteArray::number( int( f.styleHint() ) ) + " info " + QFontInfo( f ).family().toUtf8();
}
QByteArray letters( const QFont& font, int nCellWidth, int nHeight, int nAscent )
{
   QByteArray ab;
   for ( int nCode = 32; nCode < 256; ++nCode ) {
      QImage image( nCellWidth * 2, nHeight, QImage::Format_RGB32 );
      image.fill( Qt::white );
      QPainter painter( &image );
      painter.setFont( font );
      painter.setPen( Qt::black );
      painter.drawText( 0, nAscent, QString( QChar( nCode ) ) );
      painter.end();
      ab += QByteArray::number( qHashBits( image.constBits(), image.sizeInBytes() ) ) + ",";
   }
   return ab;
}
QFont cowkitDrawFont()   // as Consed's guiapp.cpp would be with XLoadQueryFont
{
   QFont font;
   if ( !ck::XLoadQueryFont( QStringLiteral( "Consed 9x15" ), s_bNegative ? 16 : 15, font ) ) {
      font = QFontDatabase::systemFont( QFontDatabase::FixedFont );
      font.setStyleHint( QFont::TypeWriter );
      font.setPixelSize( 15 );
   }
   return font;
}
QFont cowkitUiFont()
{
   QFont font;
   return ck::XLoadQueryFont( QStringLiteral( "Consed 7x13B" ), 13, font ) ? font : QFont();
}

void fonts()
{
   const char* P = "fonts";
   for ( int nTime = 0; nTime < 2; ++nTime ) {
      if ( nTime == 1 ) {
         const int n9 = QFontDatabase::addApplicationFont( QStringLiteral( COWKIT_CONSED_FONTS "/Consed9x15.ttf" ) );
         const int n7 = QFontDatabase::addApplicationFont( QStringLiteral( COWKIT_CONSED_FONTS "/Consed7x13B.ttf" ) );
         check( P, "fonts added", "1 1", QByteArray::number( n9 >= 0 ) + " " + QByteArray::number( n7 >= 0 ) );
      }
      const QFont a9 = consedDrawFont(), b9 = cowkitDrawFont();
      check( P, nTime ? "9x15 font" : "9x15 font, not added", fontText( a9 ), fontText( b9 ) );
      check( P, nTime ? "9x15 letters" : "9x15 letters, not added", letters( a9, 9, 15, 12 ), letters( b9, 9, 15, 12 ) );
      const QFont a7 = consedUiFont(), b7 = cowkitUiFont();
      check( P, nTime ? "7x13B font" : "7x13B font, not added", fontText( a7 ), fontText( b7 ) );
      check( P, nTime ? "7x13B letters" : "7x13B letters, not added", letters( a7, 7, 13, 11 ), letters( b7, 7, 13, 11 ) );
   }
}

}   // namespace

int main( int argc, char** argv )
{
   if ( !qEnvironmentVariableIsSet( "QT_QPA_PLATFORM" ) ) qputenv( "QT_QPA_PLATFORM", "offscreen" );
   QApplication app( argc, argv );
   s_bNegative = argc > 1 && qstrcmp( argv[ 1 ], "--negative" ) == 0;
   colors();
   scrollBars();
   forms();
   drawingAreas();
   scrolledWindows();
   sameWidths();
   resources();
   protocols();
   helpMenus();
   gcs();
   fonts();
   int nDiffs = 0;
   for( auto it = s_mapDiffs.cbegin(); it != s_mapDiffs.cend(); ++it ) nDiffs += it.value();
   std::printf( "%ld checks, %d differences\n", s_nChecks, nDiffs );
   if ( !s_bNegative ) return nDiffs;
   // every part must have reported something
   int nMissing = 0;
   for( const char* szPart : { "colors", "scroll bar", "form", "drawing area", "scrolled window",
                               "same width", "resources", "protocols", "help menu", "gc", "fonts" } ) {
      int n = 0;
      for( auto it = s_mapDiffs.cbegin(); it != s_mapDiffs.cend(); ++it )
         if ( it.key().startsWith( szPart ) ) n += it.value();
      std::printf( "negative: %-16s %d differences\n", szPart, n );
      if ( n == 0 ) ++nMissing;
   }
   return nMissing;
}
