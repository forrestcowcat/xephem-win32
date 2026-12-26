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
// CowKit 0.16.3: moved from the Consed Qt port (29.2.5.63, scrollBar_qt.cpp), where it was
// the port's own code (Consed's original code has nothing of it).  The comments still tell
// of Consed, where it was first used.
// scrollBar_qt.cpp -- Qt port only (29).  See scrollBar_qt.h.
#include <cowkit_motif/Xm/ScrollBar_qt.h>

namespace cowkit::motif {


XmScrollBar :: XmScrollBar( Qt::Orientation orientation, QWidget* pParent )
   : QScrollBar( orientation, pParent ),
     nXmMinimum_( 0 ), nXmMaximum_( 100 ), nXmSliderSize_( 10 ),
     nXmIncrement_( 1 ), nXmPageIncrement_( 10 )
{
   setRangeFromXm();
   // a page moves by XmNpageIncrement (Qt would move by the slider size):
   // actionTriggered comes before the slider moves, so the position can
   // still be changed here
   QObject::connect( this, &QAbstractSlider::actionTriggered, this, [this]( int nAction ) {
      if ( nAction == QAbstractSlider::SliderPageStepAdd )
         setSliderPosition( qMin( maximum(), value() + nXmPageIncrement_ ) );
      else if ( nAction == QAbstractSlider::SliderPageStepSub )
         setSliderPosition( qMax( minimum(), value() - nXmPageIncrement_ ) );
   } );
}


void XmScrollBar :: setRangeFromXm()
{
   const bool bOldBlock = blockSignals( true );
   setPageStep( qMax( 1, nXmSliderSize_ ) );
   setSingleStep( qMax( 1, nXmIncrement_ ) );
   setRange( nXmMinimum_, qMax( nXmMinimum_, nXmMaximum_ - nXmSliderSize_ ) );
   blockSignals( bOldBlock );
}


void XmScrollBar :: setXmMinimum( const int n ) { nXmMinimum_ = n; setRangeFromXm(); }
void XmScrollBar :: setXmMaximum( const int n ) { nXmMaximum_ = n; setRangeFromXm(); }
void XmScrollBar :: setXmSliderSize( const int n ) { nXmSliderSize_ = n; setRangeFromXm(); }
void XmScrollBar :: setXmIncrement( const int n ) { nXmIncrement_ = n; setRangeFromXm(); }
void XmScrollBar :: setXmPageIncrement( const int n ) { nXmPageIncrement_ = n; }


void XmScrollBar :: setXmValue( const int n )
{
   const bool bOldBlock = blockSignals( true );
   setValue( n );
   blockSignals( bOldBlock );
}

}   // namespace cowkit::motif
