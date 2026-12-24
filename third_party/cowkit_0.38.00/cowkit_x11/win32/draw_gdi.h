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
// draw_gdi.h -- [patched] CowKit 0.37.12 (tier 3a-M2), requested by Forrest Cowcat.
// ([patched] 0.37.17 (tier 3a-M6): every piece is here -- win32/draw_gdi_only.cpp draws with this file alone, no Qt;
// the comments below are how it grew)
// cowkit_x11's GDI drawing (tier 3a): X drawing straight into DIB sections with GDI -- X's 16 raster
// ops are GDI's ternary raster ops (BitBlt), with no painting library between.  It grows piece by
// piece (claude/consed29_motif_tier3a_plan.md); a call it cannot do yet returns false and the caller
// draws it another way (today: QPainter on the same pixels, qt/draw_bridge_qt.cpp).  When every piece
// is here, tier 3a draws with this file alone and needs no Qt.
// Only Windows headers and backend.h here (no Qt, no X).
#ifndef COWKIT_X11_WIN32_DRAW_GDI_H
#define COWKIT_X11_WIN32_DRAW_GDI_H

#include "../core/backend.h"

#include <cstdint>

namespace cowx11 {
namespace be {
namespace gdi {

// a surface: a 32-bit top-down DIB section, selected into its own memory DC.  A pixel is the X pixel
// value 0x00RRGGBB in its low 24 bits (depth 1: 0 or 1), as everywhere in cowkit_x11.
struct Surface {
    void* dc = nullptr;        // HDC
    void* bitmap = nullptr;    // HBITMAP
    void* oldBitmap = nullptr; // what the DC had before
    uint32_t* bits = nullptr;
    int width = 0, height = 0, depth = 24;
};

Surface* create(int w, int h, int depth, uint32_t fillPixel);
void destroy(Surface*);
// a new size; the old pixels kept where both sizes have them, the rest fillPixel.  false: out of memory
// (the surface is unchanged)
bool resize(Surface*, int w, int h, uint32_t fillPixel);

// the owner of the surfaces says which gdi::Surface a backend Surface (a PaintState's tile, stipple,
// clip mask, or a copy's source) is
Surface* of(be::Surface);

// The pieces.  true: drawn (GdiFlush done: the pixels are in memory); false: not a case this file can
// draw yet -- nothing was touched.
bool fillRects(const PaintState&, const Rect*, int n);
bool copyArea(const PaintState& dst, be::Surface src, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy);
bool putPixels(const PaintState&, int dx, int dy, int w, int h, const uint32_t* in);
// [patched] 0.37.14 (tier 3a-M3), requested by Forrest Cowcat
bool copyPlane(const PaintState& dst, be::Surface src, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy, uint32_t plane);
void getPixels(be::Surface, int x, int y, int w, int h, uint32_t* out);

// 3a-M2 while QPainter still draws the rest on the same pixels: GDI leaves the top byte of what it
// draws 0, QImage::Format_RGB32 wants it 0xff; the pieces above set it back where they drew.
// (Gone with the last QPainter call.)
extern bool keepTopByte;

}  // namespace gdi
}  // namespace be
}  // namespace cowx11

#endif
