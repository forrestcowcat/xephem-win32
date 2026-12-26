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
// CowKit 0.16.3: moved from the Consed Qt port (29.2.5.63, scrolledWindow_qt.h), where it was
// the port's own code (Consed's original code has nothing of it).  The comments still tell
// of Consed, where it was first used.
// scrolledWindow_qt.h -- Qt port only (29).  What GuiTeditor's
// XmScrolledWindow (XmAUTOMATIC scrolling) is in the original: a
// QScrollArea whose viewport is the clip window.  The original adds a
// resize callback to the clip window (XmNresizeCallback); XmScrolledWindow
// calls fnClipWindowResizeCallback_ when the viewport changes size, from the
// event loop, as X does (as XmDrawingArea does for its resize callback).
// The [patched] code sets it instead of XtAddCallback on the clip window.
#ifndef COWKIT_MOTIF_XM_SCROLLEDW_QT_H
#define COWKIT_MOTIF_XM_SCROLLEDW_QT_H

#include <QScrollArea>
#include <functional>

QT_FORWARD_DECLARE_CLASS(QEvent)

namespace cowkit::motif {

class XmScrolledWindow : public QScrollArea {
public:
   explicit XmScrolledWindow( QWidget* pParent = nullptr );

   // the clip window's XmNresizeCallback
   std::function<void()> fnClipWindowResizeCallback_;

protected:
   bool viewportEvent( QEvent* pEvent ) override;
};

}   // namespace cowkit::motif

#endif
