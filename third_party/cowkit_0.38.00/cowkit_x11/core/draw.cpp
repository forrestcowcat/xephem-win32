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
// draw.cpp -- the state a drawing call needs (backend.h's PaintState) from a drawable and a GC, and
// the painting of window backgrounds and borders.
#include "cowx11.h"

namespace cowx11 {

static void regionToClip(Region r, be::PaintState& st)
{
    st.clip.clear();
    for (long i = 0; i < r->numRects; ++i) {
        const BOX& b = r->rects[i];
        st.clip.push_back({ b.x1, b.y1, b.x2 - b.x1, b.y2 - b.y1 });
    }
    st.clipAll = st.clip.empty();
}

static void gcToState(GC gc, be::PaintState& st)
{
    if (!gc) {
        st.font = defaultFont();
        return;
    }
    const XGCValues& v = gc->values;
    st.fg = (uint32_t)v.foreground;
    st.bg = (uint32_t)v.background;
    st.function = v.function;
    st.planeMask = (uint32_t)v.plane_mask;
    st.lineWidth = v.line_width;
    st.lineStyle = v.line_style;
    st.capStyle = v.cap_style;
    st.joinStyle = v.join_style;
    st.fillStyle = v.fill_style;
    st.fillRule = v.fill_rule;
    st.arcMode = v.arc_mode;
    if (Pix* t = pix(v.tile))
        st.tile = t->surface;
    if (Pix* s = pix(v.stipple))
        st.stipple = s->surface;
    st.tsx = v.ts_x_origin;
    st.tsy = v.ts_y_origin;
    FontRec* f = fontRec(v.font);
    st.font = (f && f->font) ? f->font : defaultFont();
    st.dashLength = v.dashes ? (unsigned char)v.dashes : 4;
    st.dashOffset = v.dash_offset;
}

// the GC's clip rectangles, in surface coordinates, as a region (nullptr: the GC has none)
static Region gcClipRegion(GC gc, int ox, int oy)
{
    if (!gc || !gc->rects)
        return nullptr;
    Region r = XCreateRegion();
    auto it = g.gcExtras.find(gc);
    if (it != g.gcExtras.end())
        for (XRectangle xr : it->second.clipRects) {
            xr.x = (short)(xr.x + ox + gc->values.clip_x_origin);
            xr.y = (short)(xr.y + oy + gc->values.clip_y_origin);
            XUnionRectWithRegion(&xr, r, r);
        }
    return r;
}

bool drawState(Drawable d, GC gc, be::PaintState& st, Win** top, be::Rect* changed)
{
    gcToState(gc, st);
    *top = nullptr;
    Region r = nullptr;
    if (Win* w = win(d)) {
        if (w->id == g.root || w->inputOnly || !viewable(w))
            return false;
        Win* t = topOf(w);
        if (!t || !t->top)
            return false;
        st.surface = be::topSurface(t->top);
        originOnSurface(w, st.ox, st.oy);
        r = visibleRegion(w, gc && gc->values.subwindow_mode == IncludeInferiors, false);
        if (Region c = gcClipRegion(gc, st.ox, st.oy)) {
            XIntersectRegion(r, c, r);
            XDestroyRegion(c);
        }
        *top = t;
    } else if (Pix* p = pix(d)) {
        st.surface = p->surface;
        st.ox = st.oy = 0;
        r = gcClipRegion(gc, 0, 0);
        if (!r) {
            st.noClip = true;
            changed->x = changed->y = 0;
            changed->w = p->w;
            changed->h = p->h;
        } else {
            XRectangle all = { 0, 0, (unsigned short)p->w, (unsigned short)p->h };
            Region a = XCreateRegion();
            XUnionRectWithRegion(&all, a, a);
            XIntersectRegion(r, a, r);
            XDestroyRegion(a);
        }
    } else {
        error(BadDrawable, d, 0);
        return false;
    }
    if (gc && gc->values.clip_mask != None)
        if (Pix* m = pix(gc->values.clip_mask)) {
            st.clipMask = m->surface;
            st.clipMaskX = st.ox + gc->values.clip_x_origin;
            st.clipMaskY = st.oy + gc->values.clip_y_origin;
        }
    if (r) {
        regionToClip(r, st);
        changed->x = r->extents.x1;
        changed->y = r->extents.y1;
        changed->w = r->extents.x2 - r->extents.x1;
        changed->h = r->extents.y2 - r->extents.y1;
        XDestroyRegion(r);
        if (st.clipAll)
            return false;
    }
    return true;
}

void showChanged(Win* top, const be::Rect& r)
{
    if (top && top->top && r.w > 0 && r.h > 0)
        be::updateTop(top->top, r);
}

// fill a region of a window's surface with a background (a pixel, or a pixmap tiled from tileOwner's origin)
static void fillWithBackground(Win* w, Region r, BgKind kind, unsigned long pixel, Pixmap tile, const Win* tileOwner)
{
    Win* t = topOf(w);
    if (!t || !t->top || r->numRects == 0)
        return;
    be::PaintState st;
    st.surface = be::topSurface(t->top);
    originOnSurface(w, st.ox, st.oy);
    regionToClip(r, st);
    if (kind == BgPixmap) {
        Pix* p = pix(tile);
        if (!p)
            return;
        st.fillStyle = FillTiled;
        st.tile = p->surface;
        int tx, ty;
        originOnSurface(tileOwner, tx, ty);
        st.tsx = tx - st.ox;
        st.tsy = ty - st.oy;
    } else {
        st.fg = (uint32_t)pixel;
    }
    be::Rect all = { r->extents.x1 - st.ox, r->extents.y1 - st.oy, r->extents.x2 - r->extents.x1, r->extents.y2 - r->extents.y1 };
    be::fillRects(st, &all, 1);
    showChanged(t, { r->extents.x1, r->extents.y1, all.w, all.h });
}

void paintBackground(Win* w, int x, int y, int width, int height)
{
    if (!w || w->inputOnly || !viewable(w))
        return;
    const Win* owner = w;                  // ParentRelative: the first ancestor with a background of its own
    while (owner->bgKind == BgParentRelative && owner->parent != None && owner->parent != g.root)
        owner = win(owner->parent);
    if (owner->bgKind == BgNone || owner->bgKind == BgParentRelative)
        return;
    Region r = visibleRegion(w, false, false);
    int ox, oy;
    originOnSurface(w, ox, oy);
    XRectangle xr = { (short)(ox + x), (short)(oy + y), (unsigned short)(width > 0 ? width : 0), (unsigned short)(height > 0 ? height : 0) };
    Region a = XCreateRegion();
    XUnionRectWithRegion(&xr, a, a);
    XIntersectRegion(r, a, r);
    XDestroyRegion(a);
    fillWithBackground(w, r, owner->bgKind, owner->bgPixel, owner->bgPixmap, owner);
    XDestroyRegion(r);
}

void paintBorder(Win* w)
{
    if (!w || w->bw <= 0 || w->inputOnly || isTopLevel(w) || !viewable(w))
        return;
    Region r = visibleRegion(w, true, true);
    int ox, oy;
    originOnSurface(w, ox, oy);
    XRectangle in = { (short)ox, (short)oy, (unsigned short)w->w, (unsigned short)w->h };
    Region a = XCreateRegion();
    XUnionRectWithRegion(&in, a, a);
    XSubtractRegion(r, a, r);
    XDestroyRegion(a);
    if (w->borderPixmap != None)
        fillWithBackground(w, r, BgPixmap, 0, w->borderPixmap, w);
    else
        fillWithBackground(w, r, BgPixel, w->borderPixel, None, w);
    XDestroyRegion(r);
}

bool sourceOf(Drawable src, be::Surface& s, int& ox, int& oy)
{
    if (Win* w = win(src)) {
        Win* t = topOf(w);
        if (!t || !t->top || !viewable(w))
            return false;   // nothing there to copy (X: the destination gets GraphicsExpose: NOT PORTED YET)
        s = be::topSurface(t->top);
        originOnSurface(w, ox, oy);
        return true;
    }
    if (Pix* p = pix(src)) {
        s = p->surface;
        ox = oy = 0;
        return true;
    }
    error(BadDrawable, src, X_CopyArea);
    return false;
}

// [patched] qt3b_m45_01 (requested by Forrest Cowcat): X copies only the part of the source that is
// there -- inside a pixmap, the visible part of a window (its children cut out unless the GC says
// IncludeInferiors) -- and leaves the destination as it was elsewhere, with GraphicsExpose for it.
// cowkit_x11 copied the whole rectangle (black outside a pixmap, a child's pixels from a window).
// Found by tests/xdifftest.c against a real X server.
Region copySourceRegion(Drawable src, GC gc, int sx, int sy, int w, int h)
{
    Region want = XCreateRegion();
    if (w <= 0 || h <= 0)
        return want;
    XRectangle r = { (short)sx, (short)sy, (unsigned short)w, (unsigned short)h };
    XUnionRectWithRegion(&r, want, want);
    Region have = XCreateRegion();
    if (Win* sw = win(src)) {
        if (viewable(sw) && topOf(sw) && topOf(sw)->top) {
            Region v = visibleRegion(sw, gc && gc->values.subwindow_mode == IncludeInferiors, false);
            int ox, oy;
            originOnSurface(sw, ox, oy);
            XOffsetRegion(v, -ox, -oy);
            XUnionRegion(v, have, have);
            XDestroyRegion(v);
        }
    } else if (Pix* p = pix(src)) {
        XRectangle all = { 0, 0, (unsigned short)p->w, (unsigned short)p->h };
        XUnionRectWithRegion(&all, have, have);
    }
    XIntersectRegion(want, have, have);
    XDestroyRegion(want);
    return have;
}

void copyExposures(Drawable dest, GC gc, Region missing, int majorCode)
{
    if (!gc || !gc->values.graphics_exposures)
        return;
    if (!missing || missing->numRects == 0) {
        noExpose(dest, gc, majorCode);
        return;
    }
    for (long i = 0; i < missing->numRects; ++i) {
        const BOX& b = missing->rects[i];
        XEvent ev;
        memset(&ev, 0, sizeof ev);
        ev.xgraphicsexpose.type = GraphicsExpose;
        ev.xgraphicsexpose.drawable = dest;
        ev.xgraphicsexpose.x = b.x1;
        ev.xgraphicsexpose.y = b.y1;
        ev.xgraphicsexpose.width = b.x2 - b.x1;
        ev.xgraphicsexpose.height = b.y2 - b.y1;
        ev.xgraphicsexpose.count = (int)(missing->numRects - 1 - i);
        ev.xgraphicsexpose.major_code = majorCode;
        enqueue(ev);
    }
}

void noExpose(Drawable dest, GC gc, int majorCode)
{
    // the source is all there (a surface keeps every pixel): nothing to expose, as X tells with NoExpose
    if (!gc || !gc->values.graphics_exposures)
        return;
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xnoexpose.type = NoExpose;
    ev.xnoexpose.drawable = dest;
    ev.xnoexpose.major_code = majorCode;
    enqueue(ev);
}

}  // namespace cowx11
