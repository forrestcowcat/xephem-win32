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
// Resources_qt.h -- CowKit 0.16.4 (requested by Forrest Cowcat): Xt's XmNforeground /
// XmNbackground resources (XtVaSetValues / XtVaGetValues) on a Qt widget's palette.  A Pixel is
// 0xRRGGBB, as XParseColor's colours.  Written anew; first done in the Consed Qt port (29,
// its resource editor).
#ifndef COWKIT_MOTIF_XT_RESOURCES_QT_H
#define COWKIT_MOTIF_XT_RESOURCES_QT_H

#include <cowkit_motif/Xt/xtTypes_qt.h>

namespace cowkit::motif {

// XtVaSetValues( wid, XmNforeground, pixForeground, XmNbackground, pixBackground, NULL ): the text
// roles (WindowText, Text, ButtonText) get the foreground, the background roles (Window, Base,
// Button) the background, and the widget fills its background.  The application palette's own
// Text / Base pair (what XtGetForegroundBackground gives for a widget with no colours of its
// own) gives the widget back its own colours: the palette of its parent, no background of its own.
void XtSetForegroundBackground( Widget wid, Pixel pixForeground, Pixel pixBackground );

// XtVaGetValues( wid, XmNforeground, &pix, XmNbackground, &pix, NULL ): the palette's Text and Base
void XtGetForegroundBackground( Widget wid, Pixel& pixForeground, Pixel& pixBackground );

}   // namespace cowkit::motif

#endif
