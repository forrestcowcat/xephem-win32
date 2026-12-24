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
// CowKit 0.16.3: moved from the Consed Qt port (29.2.5.63, form_qt.h), where it was
// the port's own code (Consed's original code has nothing of it).  The comments still tell
// of Consed, where it was first used.
// form_qt.h -- Qt port only (29).  What GuiTeditor's XmForm of trace panels
// is in the original: each panel (a GuiTedWin's frame) is attached at the
// top and bottom by position (XmATTACH_POSITION), XmNtopPosition and
// XmNbottomPosition out of the form's XmNfractionBase, and to the form's
// left and right edges.  XmForm keeps those numbers and places the
// children from them when it is resized and when they change, as the Motif
// form does (as 26's xlibOnQt did, v442-v482).  A hidden child is left out
// (an unmanaged one in Motif).  Children without positions (the scrolled
// window of the "show all traces" window) are left to the form's layout.
// The [patched] code calls these instead of XtSetValues / XtGetValues.
#ifndef COWKIT_MOTIF_XM_FORM_QT_H
#define COWKIT_MOTIF_XM_FORM_QT_H

#include <QWidget>

QT_FORWARD_DECLARE_CLASS(QChildEvent)
QT_FORWARD_DECLARE_CLASS(QResizeEvent)

namespace cowkit::motif {

class XmForm : public QWidget {
public:
   explicit XmForm( QWidget* pParent = nullptr );

   // XmNfractionBase
   void setXmFractionBase( const int n );
   int nXmFractionBase() const { return nFractionBase_; }

   // a child's XmNtopPosition / XmNbottomPosition (XmATTACH_POSITION)
   void setXmTopPosition( QWidget* pChild, const int n );
   void setXmBottomPosition( QWidget* pChild, const int n );
   int nXmTopPosition( QWidget* pChild ) const;
   int nXmBottomPosition( QWidget* pChild ) const;

   // place the children that have positions
   void layoutChildren();

   // the smallest size at which every positioned child gets at least its own
   // minimum size (Qt's widgets are larger than Motif's, for which the
   // original's sizes were chosen; the window is never made smaller than this)
   QSize minimumSizeHint() const override;
   QSize sizeHint() const override;

   // Motif works out a window's geometry at once when a form's children
   // change; Qt passes a size change up one layout at a time, from the event
   // loop.  This passes the form's size up to its window's layout now, so
   // that the window's minimum size is right before the window is resized.
   void updateWindowLayout();

protected:
   void resizeEvent( QResizeEvent* pEvent ) override;
   void childEvent( QChildEvent* pEvent ) override;
   // a child hidden or shown (unmanaged / managed): the form's size and the
   // places change
   bool eventFilter( QObject* pWatched, class QEvent* pEvent ) override;

private:
   int nFractionBase_;
};

}   // namespace cowkit::motif

#endif
