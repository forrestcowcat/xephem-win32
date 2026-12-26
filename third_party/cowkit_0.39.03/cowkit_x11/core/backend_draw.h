/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; Win32 in cowkit_x11/win32). Written from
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
// backend_draw.h -- [patched] CowKit 0.37.11 (tier 3a-M1), requested by Forrest Cowcat.
// cowkit_x11's backend is two halves (the split the 3b plan foresaw: window system / drawing):
//   the window half: application, top-level windows, input, focus, cursors, clipboard, presenting
//                    (qt/backend_qt.cpp: Qt; win32/backend_win32.cpp: Win32, tier 3a)
//   the drawing half: surfaces, X drawing (fills, copies), getPixels / putPixels
//                    (qt/draw_qt.cpp: QPainter into QImages; win32/draw_gdi_only.cpp: GDI into DIB sections,
//                    tier 3a, 0.37.17; qt/draw_bridge_qt.cpp: both, compared).  ([patched] 0.37.17: no fonts --
//                    core/fonts.cpp and core/text.cpp)
// backend.h is what the X side asks of both; this file is the little the window half asks of the
// drawing half on top of that.  Plain C++ only, as backend.h: no X and no Qt headers.
// Qt window half + QPainter = tier 3b (as before).  Win32 window half + QPainter = 3a's stepping
// stone (claude/consed_big_merge_layout.md, Forrest 2026-12-17 23:00 "ok 就这样定"): Motif runs in
// plain Win32 windows at once, then the drawing moves to GDI piece by piece, each piece checked
// against QPainter with xdifftest; finished 3a needs no Qt.
#ifndef COWKIT_X11_CORE_BACKEND_DRAW_H
#define COWKIT_X11_CORE_BACKEND_DRAW_H

#include "backend.h"

#include <cstdint>

namespace cowx11 {
namespace be {

// what a window half needs to show a surface: its pixels, 32 bits each, 0x00RRGGBB in the low 24
// bits (the top byte is not looked at), rows top to bottom, `stride` pixels from one row to the next.
// Valid until the surface is drawn on, resized or freed.  On little-endian machines this is
// Windows' 32-bit BI_RGB DIB layout (B, G, R, x), and QImage::Format_RGB32's.
struct SurfaceBits {
    const uint32_t* pixels = nullptr;
    int width = 0, height = 0;
    int stride = 0;
};
SurfaceBits surfaceBits(Surface);

void drawInit();       // once, from the window half's init(), before any surface or font
void drawShutdown();   // from the window half's shutdown()
void drawIdle();       // from the window half's pump(): the drawing half's own housekeeping (may do nothing)
// [patched] CowKit 0.37.12 (tier 3a-M2), requested by Forrest Cowcat: one line saying how it draws ("QPainter",
// "GDI + QPainter (...)"), for the window half's presentInfo()
const char* drawInfo();

}  // namespace be
}  // namespace cowx11

#endif
