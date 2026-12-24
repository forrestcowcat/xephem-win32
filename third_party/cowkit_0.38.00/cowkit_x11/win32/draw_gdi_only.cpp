/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt, Win32 + GDI in cowkit_x11/win32). Written from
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
// draw_gdi_only.cpp -- [patched] CowKit 0.37.17 (tier 3a-M6), requested by Forrest Cowcat.
// The drawing half (core/backend_draw.h) of tier 3a itself: COWKIT_X11_WIN32_DRAW=GDI.  Every surface is a
// DIB section (win32/draw_gdi.cpp) and everything a backend draws -- fills (with text through
// PaintState::textMask), copies, CopyPlane, images -- is GDI's.  No Qt: with win32/backend_win32.cpp this
// is cowkit_x11 on Windows' own GDI alone (MINE).  Lines, arcs, polygons and text never reach a backend
// (core/: xraster.cpp, core/mi, text.cpp), so there is nothing else to draw.
// Only Windows headers and backend.h here (no Qt, no X).
#include "../core/scenetap.h"
#include "../core/backend_draw.h"
#include "draw_gdi.h"

#include <cstdio>
#include <cstdlib>

namespace cowx11 {
namespace be {

namespace gdi {
Surface* of(be::Surface s) { return static_cast<Surface*>(s); }
}

static gdi::Surface* gs(Surface s) { return static_cast<gdi::Surface*>(s); }

void drawInit() { gdi::keepTopByte = false; }   // nothing else looks at the pixels: the top byte may stay 0
void drawShutdown() {}
void drawIdle() {}
const char* drawInfo() { return "GDI"; }

// ---- surfaces

Surface newSurface(int w, int h, int depth)
{
    gdi::Surface* s = gdi::create(w, h, depth, 0);
    if (!s) {
        fprintf(stderr, "cowkit_x11: no memory for a %dx%d surface\n", w, h);
        std::abort();
    }
    if (depth == 1)
        scene::plain(s);   // [patched] 0.37.35.10
    return s;
}

void freeSurface(Surface s)
{
    scene::gone(s);   // [patched] 0.37.35.10
    gdi::destroy(gs(s));
}

void resizeSurface(Surface s, int w, int h, uint32_t fillPixel)
{
    scene::resized(s);
    if (!gdi::resize(gs(s), w, h, fillPixel))
        fprintf(stderr, "cowkit_x11: no memory to make a surface %dx%d\n", w, h);
}

int surfaceWidth(Surface s) { return gs(s)->width; }
int surfaceHeight(Surface s) { return gs(s)->height; }

SurfaceBits surfaceBits(Surface sp)
{
    const gdi::Surface* s = gs(sp);
    SurfaceBits b;
    b.pixels = s->bits;
    b.width = s->width;
    b.height = s->height;
    b.stride = s->width;
    return b;
}

// ---- drawing.  draw_gdi.cpp returns false only for what X does not draw either: a GC function out of
// range, or a tile / stipple pixmap that is not there (X: BadPixmap when it was set); nothing is drawn.

// [patched] 0.37.35.10: and into the surface's Scene (core/scenetap.h)
void fillRects(const PaintState& st, const Rect* r, int n)
{
    scene::Tap tap(st);
    tap.rects(r, n);
    (void)gdi::fillRects(st, r, n);
}

void copyArea(const PaintState& st, Surface src, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy)
{
    scene::Tap tap(st);
    tap.copy(src, srcOx + sx, srcOy + sy, w, h, dx, dy);
    (void)gdi::copyArea(st, src, srcOx, srcOy, sx, sy, w, h, dx, dy);
}

void copyPlane(const PaintState& st, Surface src, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy, uint32_t plane)
{
    scene::Tap tap(st);
    tap.pixels(dx, dy, w, h);
    (void)gdi::copyPlane(st, src, srcOx, srcOy, sx, sy, w, h, dx, dy, plane);
}

void putPixels(const PaintState& st, int dx, int dy, int w, int h, const uint32_t* in)
{
    scene::Tap tap(st);
    tap.picture(dx, dy, w, h, in);
    (void)gdi::putPixels(st, dx, dy, w, h, in);
}

void getPixels(Surface s, int x, int y, int w, int h, uint32_t* out) { gdi::getPixels(s, x, y, w, h, out); }

}  // namespace be
}  // namespace cowx11
