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
// CowKit 0.16.3: moved from the Consed Qt port (29.2.5.63, scrollBar_qt.h), where it was
// the port's own code (Consed's original code has nothing of it).  The comments still tell
// of Consed, where it was first used.
// scrollBar_qt.h -- Qt port only (29).  What an XmScrollBar is in the
// original.  A Motif scroll bar's slider covers [value, value + sliderSize]
// within [minimum, maximum], so the value goes up to maximum - sliderSize;
// it moves by XmNincrement and XmNpageIncrement, and setting its values
// calls no callback.  Qt's range is where the slider starts, and Qt pages
// by the slider size.  XmScrollBar keeps Motif's numbers and sets the
// QScrollBar from them (as 26's xlibOnQt did, v442-v482); the [patched]
// code calls these instead of XtSetValues / XtGetValues on the scroll bar.
#ifndef COWKIT_MOTIF_XM_SCROLLBAR_QT_H
#define COWKIT_MOTIF_XM_SCROLLBAR_QT_H

#include <QScrollBar>


namespace cowkit::motif {

class XmScrollBar : public QScrollBar {
public:
   XmScrollBar( Qt::Orientation orientation, QWidget* pParent = nullptr );

   // XmNminimum, XmNmaximum, XmNsliderSize, XmNincrement,
   // XmNpageIncrement, XmNvalue: set (no callback is called) and get
   void setXmMinimum( const int n );
   void setXmMaximum( const int n );
   void setXmSliderSize( const int n );
   void setXmIncrement( const int n );
   void setXmPageIncrement( const int n );
   void setXmValue( const int n );
   int nXmMinimum() const { return nXmMinimum_; }
   int nXmMaximum() const { return nXmMaximum_; }
   int nXmSliderSize() const { return nXmSliderSize_; }
   int nXmIncrement() const { return nXmIncrement_; }
   int nXmPageIncrement() const { return nXmPageIncrement_; }
   int nXmValue() const { return value(); }

private:
   int nXmMinimum_;
   int nXmMaximum_;
   int nXmSliderSize_;
   int nXmIncrement_;
   int nXmPageIncrement_;
   void setRangeFromXm();
};

}   // namespace cowkit::motif

#endif
