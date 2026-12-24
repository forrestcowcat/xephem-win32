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
// GC_qt.h -- CowKit 0.16.4 (requested by Forrest Cowcat): Xlib's GC function (XSetFunction) on a
// QPainter, for the two a program ported from X draws with: GXcopy (the default) and GXxor (XOR
// cursors and rubber bands: drawing the same thing twice puts back what was there).  GXxor needs
// a painter on a raster paint device (a QImage, or a QPixmap with the raster engine), as Qt's
// raster operations do.  Written anew; first done inline in the Consed Qt port (29), at each
// GXxor drawing.
#ifndef COWKIT_MOTIF_XLIB_GC_QT_H
#define COWKIT_MOTIF_XLIB_GC_QT_H

#include <QtGlobal>   // QT_FORWARD_DECLARE_CLASS

QT_FORWARD_DECLARE_CLASS(QPainter)

namespace cowkit::motif {

// X's values (X.h)
enum { GXcopy = 0x3, GXxor = 0x6 };

// GXcopy: the painter's default composition (source over); GXxor: source XOR destination.  Any
// other function: false, the painter unchanged.
bool XSetFunction( QPainter& painter, int nFunction );

}   // namespace cowkit::motif

#endif
