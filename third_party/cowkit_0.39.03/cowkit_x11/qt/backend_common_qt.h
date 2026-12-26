/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; a Win32 GDI one is planned). Written from
 * scratch; the libX11 source files that do not talk to an X server are compiled as they are, and
 * these files take the place of the ones that do, one file each, under the same names.
 * Its first use: porting Consed to Windows with its own Motif code unchanged (the Consed 29 Motif
 * line, tier 3b). Consed was written by David Gordon in Phil Green's group at the University of
 * Washington (Department of Genome Sciences). With thanks to the University of Washington, and
 * to Phil Green, David Gordon and Brent Ewing, whose permission to port Consed made all of this
 * possible. Consed first came to its author in Gerard McNeil's bioinformatics course at York
 * College, City University of New York -- a course its author then dropped.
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
// backend_common_qt.h -- [patched] CowKit 0.37.42.00, requested by Forrest Cowcat: what the two Qt window halves share
// (backend_common_qt.cpp): backend_qt.cpp (QWindow) and backend_widget_qt.cpp (QWidget).
#ifndef COWKIT_X11_QT_BACKEND_COMMON_QT_H
#define COWKIT_X11_QT_BACKEND_COMMON_QT_H

#include "../core/backend.h"
#include "surf_qt.h"

#include <Qt>

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QKeyEvent;
QT_END_NAMESPACE

namespace cowx11 {
namespace be {

unsigned long keysymOf(const QKeyEvent* e);                 // the key as an X keysym (X11/keysymdef.h); 0: none here
unsigned int modState(Qt::KeyboardModifiers m);             // as X's modifier bits
unsigned int buttonState(Qt::MouseButtons b);               // as X's button bits
Qt::CursorShape cursorShapeOf(int glyph);                   // an X cursor-font glyph as a Qt cursor
bool platformGrabs();                                       // false on the offscreen and minimal platforms

}  // namespace be
}  // namespace cowx11

#endif
