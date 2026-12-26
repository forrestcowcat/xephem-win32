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
// motifutils.h -- CowKit 0.16.3, consed_diff stub: what Consed's drawingArea_qt.cpp takes from
// Consed's motifutils.h -- ulGetXColorForColorName, which in Consed (motifutils.cpp) is the
// color of the X11 name from Consed's own x11ColorNames_qt.h, as here.  Not CowKit code.
#ifndef MOTIFUTILS_STUB_FOR_CONSED_DIFF
#define MOTIFUTILS_STUB_FOR_CONSED_DIFF
#include "x11ColorNames_qt.h"
inline unsigned long ulGetXColorForColorName( const char* szColor )
{
   QColor color;
   bLookUpX11ColorName( szColor, color );
   return color.rgb() & 0xFFFFFF;
}
#endif
