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
// Protocols_qt.h -- CowKit 0.16.4 (requested by Forrest Cowcat): Motif's XmAddWMProtocolCallback
// for WM_DELETE_WINDOW, the window manager's close button: the window does not close by itself
// (as XmNdeleteResponse XmDO_NOTHING) and the callback is called instead, with the shell, the
// closure and no call data, as Motif calls it.  Qt has no protocols, only its close event, so
// WM_DELETE_WINDOW is the only one, and the callback is called for every close event the window
// gets (also for QWidget::close()).  Written anew; first done in the Consed Qt port (29), an
// event filter on the shell.
#ifndef COWKIT_MOTIF_XM_PROTOCOLS_QT_H
#define COWKIT_MOTIF_XM_PROTOCOLS_QT_H

#include <cowkit_motif/Xt/xtTypes_qt.h>

namespace cowkit::motif {

// widShell's close events go to cb( widShell, closure, nullptr ); the window stays open.  The
// filter belongs to widShell (deleted with it).
void XmAddWMProtocolCallback( Widget widShell, XtCallbackProc cb, XtPointer closure );

}   // namespace cowkit::motif

#endif
