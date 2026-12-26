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
// midraw.cpp -- [patched] CowKit 0.37.15 (tier 3a-M4), requested by Forrest Cowcat.
// Wide lines, wide rectangles, filled arcs and zero-width arcs by the X server's own rules: the X.Org
// server's mi rasterizers (core/mi: miwideline.c, mipolyrect.c, mifillarc.c, mizerarc.c, midash.c,
// MIT licence, their notices kept) run inside cowkit_x11, and every span they give is filled by the
// backend's fillRects with the GC's function, fill style, plane mask and clipping -- so these come out
// as the X server draws them on every backend (QPainter's own wide lines and ellipses picked other
// pixels: xdifftest's known differences), and on tier 3a through GDI, with no Qt.
// [patched] 0.37.16 (tier 3a-M5), requested by Forrest Cowcat: wide arcs too (miarc.c), so every line and
// arc is the X server's; the backend only fills rectangles (and copies, images, text).
#include "cowx11.h"
#include "scenetap.h"   // [patched] 0.37.35.10
#include "mi/mibridge.h"

#include <algorithm>
#include <vector>

namespace cowx11 {

namespace {

struct Ctx {
    be::PaintState st;      // a copy: the foreground changes for double dashes
};

void spans(void* c, int n, const int* xy, const int* widths, unsigned long fg)
{
    Ctx* ctx = static_cast<Ctx*>(c);
    std::vector<be::Rect> r;
    r.reserve((size_t)n);
    for (int i = 0; i < n; ++i)
        if (widths[i] > 0)
            r.push_back({ xy[2 * i], xy[2 * i + 1], widths[i], 1 });
    if (r.empty())
        return;
    be::PaintState st = ctx->st;
    st.fg = (uint32_t)fg;
    be::fillRects(st, r.data(), (int)r.size());
}

void rects(void* c, int n, const int* xywh, unsigned long fg)
{
    Ctx* ctx = static_cast<Ctx*>(c);
    std::vector<be::Rect> r;
    r.reserve((size_t)n);
    for (int i = 0; i < n; ++i)
        if (xywh[4 * i + 2] > 0 && xywh[4 * i + 3] > 0)
            r.push_back({ xywh[4 * i], xywh[4 * i + 1], xywh[4 * i + 2], xywh[4 * i + 3] });
    if (r.empty())
        return;
    be::PaintState st = ctx->st;
    st.fg = (uint32_t)fg;
    be::fillRects(st, r.data(), (int)r.size());
}

void zeroLines(void* c, int n, const int* xy, unsigned long fg)
{
    Ctx* ctx = static_cast<Ctx*>(c);
    std::vector<be::Point> p((size_t)n);
    for (int i = 0; i < n; ++i)
        p[(size_t)i] = { xy[2 * i], xy[2 * i + 1] };
    be::PaintState st = ctx->st;
    st.fg = (uint32_t)fg;
    drawZeroWidthLines(st, p.data(), n);
}

// 0.37.35.02: RegionContainsRect(composite clip, box) == rgnIN, box in surface coordinates.  The clip
// rectangles do not overlap (they are an X region's), so the box is in when they cover all of it.
bool rectInClip(const be::PaintState& st, const be::Rect& box)
{
    if (box.w <= 0 || box.h <= 0)
        return false;
    int sw = st.surface ? be::surfaceWidth(st.surface) : 0, sh = st.surface ? be::surfaceHeight(st.surface) : 0;
    if (box.x < 0 || box.y < 0 || box.x + box.w > sw || box.y + box.h > sh)
        return false;   // the composite clip lies within the drawable
    if (st.noClip)
        return true;
    long long covered = 0;
    for (const be::Rect& c : st.clip) {
        int x0 = std::max(box.x, c.x), y0 = std::max(box.y, c.y);
        int x1 = std::min(box.x + box.w, c.x + c.w), y1 = std::min(box.y + box.h, c.y + c.h);
        if (x1 > x0 && y1 > y0)
            covered += (long long)(x1 - x0) * (y1 - y0);
    }
    return covered == (long long)box.w * box.h;
}

CowkitMiParams paramsOf(const be::PaintState& st)
{
    CowkitMiParams p;
    p.lineWidth = st.lineWidth;
    p.lineStyle = st.lineStyle;
    p.capStyle = st.capStyle;
    p.joinStyle = st.joinStyle;
    p.fillStyle = st.fillStyle;
    p.alu = st.function;
    p.arcMode = st.arcMode;
    p.fg = st.fg;
    p.bg = st.bg;
    p.dashLength = st.dashLength;
    p.dashOffset = st.dashOffset;
    p.fbArc = 0;   // 0.37.35.02
    // 0.37.16: the drawable's size for miarc.c's scratch bitmap -- the surface beyond the drawable's
    // origin (at least the drawable; whatever lies outside it is clipped anyway)
    p.drawW = st.surface ? be::surfaceWidth(st.surface) - st.ox : 0;
    p.drawH = st.surface ? be::surfaceHeight(st.surface) - st.oy : 0;
    if (p.drawW <= 0 || p.drawH <= 0)
        p.drawW = p.drawH = 0;   // unknown: no limit
    return p;
}

}  // namespace

void miLines(const be::PaintState& st, const be::Point* pts, int n)
{
    if (st.clipAll || n <= 0)
        return;
    scene::Tap tap(st);   // [patched] 0.37.35.10
    tap.lines(pts, n);
    Ctx ctx{ st };
    CowkitMiSink sink = { &ctx, spans, rects, zeroLines };
    CowkitMiParams p = paramsOf(st);
    std::vector<int> xy((size_t)n * 2);
    for (int i = 0; i < n; ++i) {
        xy[(size_t)i * 2] = pts[i].x;
        xy[(size_t)i * 2 + 1] = pts[i].y;
    }
    cowkitMiWideLines(&p, &sink, n, xy.data());
}

void miSegments(const be::PaintState& st, const be::Seg* s, int n)
{
    // the server's PolySegment with wide lines: each segment a polyline of its own (dashes start again)
    for (int i = 0; i < n; ++i) {
        be::Point p[2] = { { s[i].x1, s[i].y1 }, { s[i].x2, s[i].y2 } };
        miLines(st, p, 2);
    }
}

void miRectangles(const be::PaintState& st, const be::Rect* r, int n)
{
    if (st.clipAll || n <= 0)
        return;
    scene::Tap tap(st);   // [patched] 0.37.35.10
    tap.outlines(r, n);
    Ctx ctx{ st };
    CowkitMiSink sink = { &ctx, spans, rects, zeroLines };
    CowkitMiParams p = paramsOf(st);
    std::vector<int> v((size_t)n * 4);
    for (int i = 0; i < n; ++i) {
        v[(size_t)i * 4] = r[i].x;
        v[(size_t)i * 4 + 1] = r[i].y;
        v[(size_t)i * 4 + 2] = r[i].w;
        v[(size_t)i * 4 + 3] = r[i].h;
    }
    cowkitMiRectangles(&p, &sink, n, v.data());
}

static std::vector<int> arcValues(const be::Arc* a, int n)
{
    std::vector<int> v((size_t)n * 6);
    for (int i = 0; i < n; ++i) {
        v[(size_t)i * 6] = a[i].x;
        v[(size_t)i * 6 + 1] = a[i].y;
        v[(size_t)i * 6 + 2] = a[i].w;
        v[(size_t)i * 6 + 3] = a[i].h;
        v[(size_t)i * 6 + 4] = a[i].angle1;
        v[(size_t)i * 6 + 5] = a[i].angle2;
    }
    return v;
}

void miFillArcs(const be::PaintState& st, const be::Arc* a, int n)
{
    if (st.clipAll || n <= 0)
        return;
    scene::Tap tap(st);   // [patched] 0.37.35.10
    tap.fillArcs(a, n);
    Ctx ctx{ st };
    CowkitMiSink sink = { &ctx, spans, rects, zeroLines };
    CowkitMiParams p = paramsOf(st);
    std::vector<int> v = arcValues(a, n);
    cowkitMiFillArcs(&p, &sink, n, v.data());
}

void miArcs(const be::PaintState& st, const be::Arc* a, int n)
{
    if (st.clipAll || n <= 0)
        return;
    scene::Tap tap(st);   // [patched] 0.37.35.10
    tap.arcs(a, n);
    Ctx ctx{ st };
    CowkitMiSink sink = { &ctx, spans, rects, zeroLines };
    CowkitMiParams p = paramsOf(st);
    std::vector<int> v = arcValues(a, n);
    // [patched] 0.37.35.02, found while porting XEphem: fb/fbarc.c's fbPolyArc.  Zero-width solid arcs
    // go one by one; one that miCanZeroArc and whose box (x .. x + w + 1, y .. y + h + 1) lies in the
    // composite clip is the server's own (fbbits.h ARC: see mibridge.c fbArcRepeats), any other one
    // mizerarc.c / miarc.c's as before.
    if (st.lineWidth == 0 && st.lineStyle == LineSolid && st.fillStyle == FillSolid) {
        for (int i = 0; i < n; ++i) {
            const be::Arc& r = a[i];
            int w = (unsigned short)r.w, h = (unsigned short)r.h;
            bool canZero = w == h || (w <= 800 && h <= 800);
            be::Rect box = { (short)r.x + st.ox, (short)r.y + st.oy, w + 1, h + 1 };
            p.fbArc = canZero && box.x + box.w <= 32767 - st.ox && box.y + box.h <= 32767 - st.oy
                      && rectInClip(st, box);
            cowkitMiArcs(&p, &sink, 1, v.data() + (size_t)i * 6);
        }
        return;
    }
    cowkitMiArcs(&p, &sink, n, v.data());   // 0.37.16: any width
}

}  // namespace cowx11
