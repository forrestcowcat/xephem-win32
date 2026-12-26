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
// draw_bridge_qt.cpp -- [patched] CowKit 0.37.12 (tier 3a-M2), requested by Forrest Cowcat.
// The drawing half (core/backend_draw.h) while tier 3a's GDI drawing grows (COWKIT_X11_WIN32_DRAW=GDI_QPAINTER; 0.37.13 name):
// every surface is a DIB section (win32/draw_gdi.cpp) that a QImage also looks at -- the same pixels,
// no copies -- so each call is drawn by GDI where draw_gdi.cpp can, and by QPainter (qt/draw_qt.cpp,
// built into be::qtdraw) where it cannot yet.  This file goes when the last call is GDI's.
// ([patched] 0.37.17: the last call is GDI's; this mix stays for COWKIT_X11_GDI_CHECK=1, the comparison with QPainter)
//
// COWKIT_X11_GDI_CHECK=1 (any program): every call GDI draws is drawn a second time by QPainter on a
// copy of the surface before it, and the two are compared pixel by pixel (the low 24 bits; depth 1:
// the low bit).  Differences are printed as they come (the first 20) and counted; the count is
// printed at exit:  "cowkit_x11 GDI check: N calls, M differed".  Slow; for tests.
#include "../core/backend_draw.h"
#include "../win32/draw_gdi.h"
#include "surf_qt.h"
#include "../core/scenetap.h"   // 0.37.35.17

#include <QByteArray>
#include <QImage>
#include <QtGlobal>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace cowx11 {
namespace be {

namespace qtdraw {
// draw_qt.cpp's drawing half, built into this namespace (COWKIT_X11_DRAW_QT_INNER)
void drawInit();
void drawShutdown();
void drawIdle();
void fillRects(const PaintState&, const Rect*, int n);
void copyArea(const PaintState& dst, Surface src, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy);
void copyPlane(const PaintState& dst, Surface src, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy, uint32_t plane);
void putPixels(const PaintState&, int dx, int dy, int w, int h, const uint32_t* in);
}  // namespace qtdraw

namespace {

// a surface: draw_qt.cpp's Surf (its QImage looks at the DIB section's pixels) + the DIB section.
// Surf comes first, so draw_qt.cpp's static_cast<Surf*> of a Surface is this object's Surf.
struct BSurf : Surf {
    gdi::Surface* g = nullptr;
};

BSurf* bs(Surface s) { return static_cast<BSurf*>(static_cast<Surf*>(s)); }

void wrap(BSurf* s)
{
    s->img = QImage(reinterpret_cast<uchar*>(s->g->bits), s->g->width, s->g->height, s->g->width * 4, QImage::Format_RGB32);
}

// after QPainter: if Qt made itself a copy of the pixels (a QImage shared with a brush and then painted
// on detaches), the drawing went there -- put it back into the DIB section and look at that again
void rejoin(Surface sp)
{
    BSurf* s = bs(sp);
    if (!s || s->img.constBits() == reinterpret_cast<const uchar*>(s->g->bits))
        return;
    for (int y = 0; y < s->g->height && y < s->img.height(); ++y)
        std::memcpy(s->g->bits + (size_t)y * (size_t)s->g->width, s->img.constScanLine(y),
                    (size_t)std::min(s->g->width, s->img.width()) * 4);
    wrap(s);
}

// ---- COWKIT_X11_GDI_CHECK
int checkMode = -1;
long checks = 0, differed = 0;

void printChecks()
{
    fprintf(stderr, "cowkit_x11 GDI check: %ld calls, %ld differed\n", checks, differed);
}

bool checking()
{
    if (checkMode < 0) {
        const QByteArray e = qgetenv("COWKIT_X11_GDI_CHECK");   // (getenv is C4996 on MSVC)
        checkMode = (!e.isEmpty() && e != "0") ? 1 : 0;
        if (checkMode)
            std::atexit(printChecks);
    }
    return checkMode == 1;
}

// gdiCall() drew on st.surface; qtCall() is the same call for QPainter
template <class G, class Q> bool checked(const char* what, const PaintState& st, G gdiCall, Q qtCall)
{
    if (!checking() || !st.surface)
        return gdiCall();
    BSurf* s = bs(st.surface);
    const size_t n = (size_t)s->g->width * (size_t)s->g->height;
    std::vector<uint32_t> before(s->g->bits, s->g->bits + n);
    if (!gdiCall())
        return false;
    std::vector<uint32_t> byGdi(s->g->bits, s->g->bits + n);
    std::memcpy(s->g->bits, before.data(), n * 4);
    qtCall();
    rejoin(st.surface);
    const uint32_t mask = s->depth == 1 ? 1u : 0xffffffu;
    long bad = 0;
    size_t first = 0;
    for (size_t i = 0; i < n; ++i)
        if ((byGdi[i] & mask) != (s->g->bits[i] & mask)) {
            if (!bad)
                first = i;
            ++bad;
        }
    ++checks;
    if (bad) {
        ++differed;
        if (differed <= 20) {
            const int x = (int)(first % (size_t)s->g->width), y = (int)(first / (size_t)s->g->width);
            fprintf(stderr, "cowkit_x11 GDI check: %s (function %d, %dx%d depth %d): %ld pixels differ, first at %d,%d: GDI %06x, QPainter %06x\n",
                    what, st.function, s->g->width, s->g->height, s->depth, bad, x, y,
                    byGdi[first] & 0xffffffu, s->g->bits[first] & 0xffffffu);
        }
    }
    std::memcpy(s->g->bits, byGdi.data(), n * 4);   // GDI's result stays
    return true;
}

}  // namespace

namespace gdi {
Surface* of(be::Surface s) { return s ? bs(s)->g : nullptr; }
}

void drawInit()
{
    qtdraw::drawInit();
    gdi::keepTopByte = true;   // QImage::Format_RGB32 looks at the same pixels
}
void drawShutdown() { qtdraw::drawShutdown(); }
void drawIdle() { qtdraw::drawIdle(); }

const char* drawInfo()
{
    // [patched] 0.37.16: wide arcs are GDI's too (miarc.c in core/mi); 0.37.17: and text (core/text.cpp) --
    // QPainter only where draw_gdi.cpp declines a call, and for the check
    return checking() ? "GDI + QPainter (GDI: everything; checked against QPainter)"
                      : "GDI + QPainter (GDI: everything; QPainter only where GDI declines)";
}

// ---- surfaces

Surface newSurface(int w, int h, int depth)
{
    gdi::Surface* g = gdi::create(w, h, depth, 0);
    if (!g) {
        fprintf(stderr, "cowkit_x11: no memory for a %dx%d surface\n", w, h);
        std::abort();
    }
    BSurf* s = new BSurf;
    s->g = g;
    s->depth = depth;
    wrap(s);
    if (depth == 1)
        scene::plain(static_cast<Surf*>(s));   // 0.37.35.17: as draw_gdi_only.cpp
    return static_cast<Surf*>(s);
}

void freeSurface(Surface sp)
{
    BSurf* s = bs(sp);
    if (!s)
        return;
    scene::gone(sp);
    s->img = QImage();
    gdi::destroy(s->g);
    delete s;
}

void resizeSurface(Surface sp, int w, int h, uint32_t fillPixel)
{
    BSurf* s = bs(sp);
    scene::resized(sp);
    s->img = QImage();
    if (!gdi::resize(s->g, w, h, fillPixel))
        fprintf(stderr, "cowkit_x11: no memory to make a surface %dx%d\n", w, h);
    wrap(s);
}

int surfaceWidth(Surface s) { return bs(s)->g->width; }
int surfaceHeight(Surface s) { return bs(s)->g->height; }

SurfaceBits surfaceBits(Surface sp)
{
    const gdi::Surface* g = bs(sp)->g;
    SurfaceBits b;
    b.pixels = g->bits;
    b.width = g->width;
    b.height = g->height;
    b.stride = g->width;
    return b;
}

// ---- drawing: GDI's pieces first

void fillRects(const PaintState& st, const Rect* r, int n)
{
    scene::Tap tap(st);
    tap.rects(r, n);
    if (checked("fillRects", st, [&] { return gdi::fillRects(st, r, n); }, [&] { qtdraw::fillRects(st, r, n); }))
        return;
    qtdraw::fillRects(st, r, n);
    rejoin(st.surface);
}

void copyArea(const PaintState& st, Surface src, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy)
{
    scene::Tap tap(st);
    tap.copy(src, srcOx + sx, srcOy + sy, w, h, dx, dy);
    if (checked("copyArea", st, [&] { return gdi::copyArea(st, src, srcOx, srcOy, sx, sy, w, h, dx, dy); },
                [&] { qtdraw::copyArea(st, src, srcOx, srcOy, sx, sy, w, h, dx, dy); }))
        return;
    qtdraw::copyArea(st, src, srcOx, srcOy, sx, sy, w, h, dx, dy);
    rejoin(st.surface);
}

void putPixels(const PaintState& st, int dx, int dy, int w, int h, const uint32_t* in)
{
    scene::Tap tap(st);
    tap.picture(dx, dy, w, h, in);
    if (checked("putPixels", st, [&] { return gdi::putPixels(st, dx, dy, w, h, in); },
                [&] { qtdraw::putPixels(st, dx, dy, w, h, in); }))
        return;
    qtdraw::putPixels(st, dx, dy, w, h, in);
    rejoin(st.surface);
}

// [patched] 0.37.14 (tier 3a-M3): GDI's now
void copyPlane(const PaintState& st, Surface src, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy, uint32_t plane)
{
    scene::Tap tap(st);
    tap.pixels(dx, dy, w, h);
    if (checked("copyPlane", st, [&] { return gdi::copyPlane(st, src, srcOx, srcOy, sx, sy, w, h, dx, dy, plane); },
                [&] { qtdraw::copyPlane(st, src, srcOx, srcOy, sx, sy, w, h, dx, dy, plane); }))
        return;
    qtdraw::copyPlane(st, src, srcOx, srcOy, sx, sy, w, h, dx, dy, plane);
    rejoin(st.surface);
}

void getPixels(Surface s, int x, int y, int w, int h, uint32_t* out)
{
    gdi::getPixels(s, x, y, w, h, out);
}

// ([patched] 0.37.17, requested by Forrest Cowcat: text and fonts are core's now -- core/text.cpp fills through
// PaintState::textMask -- so nothing is left that only QPainter draws; COWKIT_X11_WIN32_DRAW=GDI does without
// this file and without Qt, win32/draw_gdi_only.cpp)

}  // namespace be
}  // namespace cowx11
