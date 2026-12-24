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
// state.cpp -- cowkit_x11's state (cowx11.h): ids, lookups, where a window is, what of it is visible.
#include "cowx11.h"

#include <set>
#include <string>
#if defined(_MSC_VER)
#include <io.h>
#endif

namespace cowx11 {

State g;

// [patched] qt3b_m3_01 (requested by Forrest Cowcat): from Xlib/XlibInt.cpp, for every file.
// MSVC: _dupenv_s, not getenv (C4996)
std::string environmentValue(const char* name)
{
#ifdef _MSC_VER
    char* v = nullptr;
    size_t len = 0;
    std::string r;
    if (_dupenv_s(&v, &len, name) == 0 && v)
        r = v;
    free(v);
    return r;
#else
    const char* v = getenv(name);
    return v ? v : "";
#endif
}

bool fileReadable(const char* path)
{
#ifdef _MSC_VER
    return _access(path, 4) == 0;   // 4: read
#else
    FILE* f = fopen(path, "r");
    if (f)
        fclose(f);
    return f != nullptr;
#endif
}

void notPortedYet(const char* szFunction)
{
    static std::set<std::string> said;
    if (said.insert(szFunction).second)
        fprintf(stderr, "cowkit_x11: %s: NOT PORTED YET\n", szFunction);
}

XID newId()
{
    // the range a server gives its one client: base 0x00400000, mask 0x001fffff (OpenDis.cpp)
    return g.dpy->resource_base + (++g.nextId & g.dpy->resource_mask);
}

Win* win(XID id)
{
    auto it = g.wins.find(id);
    return it == g.wins.end() ? nullptr : it->second;
}

Pix* pix(XID id)
{
    auto it = g.pixmaps.find(id);
    return it == g.pixmaps.end() ? nullptr : it->second;
}

FontRec* fontRec(XID id)
{
    auto it = g.fonts.find(id);
    return it == g.fonts.end() ? nullptr : it->second;
}

bool isTopLevel(const Win* w)
{
    return w && w->parent == g.root && w->parent != None;
}

Win* topOf(Win* w)
{
    while (w && w->parent != None && w->parent != g.root)
        w = win(w->parent);
    return (w && w->parent == g.root) ? w : nullptr;
}

bool viewable(const Win* w)
{
    if (!w || w->id == g.root)
        return w != nullptr;
    for (; w && w->id != g.root; w = win(w->parent))
        if (!w->mapped)
            return false;
    return true;
}

void originOnSurface(const Win* w, int& x, int& y)
{
    x = y = 0;
    for (; w && w->parent != None && w->parent != g.root; w = win(w->parent)) {
        x += w->x + w->bw;
        y += w->y + w->bw;
    }
}

void rootPosition(const Win* w, int& x, int& y)
{
    originOnSurface(w, x, y);
    Win* t = topOf(const_cast<Win*>(w));
    if (t) {
        x += t->x;
        y += t->y;
    }
}

static void subtractRect(Region r, int x, int y, int w, int h)
{
    if (w <= 0 || h <= 0)
        return;
    XRectangle xr;
    xr.x = (short)x; xr.y = (short)y; xr.width = (unsigned short)w; xr.height = (unsigned short)h;
    Region s = XCreateRegion();
    XUnionRectWithRegion(&xr, s, s);
    XSubtractRegion(r, s, r);
    XDestroyRegion(s);
}

static void intersectRect(Region r, int x, int y, int w, int h)
{
    Region s = XCreateRegion();
    if (w > 0 && h > 0) {
        XRectangle xr;
        xr.x = (short)x; xr.y = (short)y; xr.width = (unsigned short)w; xr.height = (unsigned short)h;
        XUnionRectWithRegion(&xr, s, s);
    }
    XIntersectRegion(r, s, r);
    XDestroyRegion(s);
}

// X's clipping of output to a window: its own area (withBorder: its border too), within every
// ancestor's inside, less the siblings stacked above it or above an ancestor, and -- unless
// includeInferiors -- less its own children. InputOnly windows take no part.
Region visibleRegion(const Win* w, bool includeInferiors, bool withBorder)
{
    Region r = XCreateRegion();
    if (!w || w->id == g.root || !viewable(w))
        return r;
    int ox, oy;
    originOnSurface(w, ox, oy);
    XRectangle xr;
    int b = (withBorder && !isTopLevel(w)) ? w->bw : 0;
    if (w->w + 2 * b <= 0 || w->h + 2 * b <= 0)
        return r;
    xr.x = (short)(ox - b); xr.y = (short)(oy - b);
    xr.width = (unsigned short)(w->w + 2 * b); xr.height = (unsigned short)(w->h + 2 * b);
    XUnionRectWithRegion(&xr, r, r);
    for (const Win* n = w; n->parent != None && n->parent != g.root; n = win(n->parent)) {
        const Win* p = win(n->parent);
        int px, py;
        originOnSurface(p, px, py);
        intersectRect(r, px, py, p->w, p->h);
        bool above = false;
        for (Window s : p->kids) {
            if (s == n->id) { above = true; continue; }
            if (!above) continue;
            const Win* sw = win(s);
            if (sw && sw->mapped && !sw->inputOnly) {
                int sx, sy;
                originOnSurface(sw, sx, sy);
                subtractRect(r, sx - sw->bw, sy - sw->bw, sw->w + 2 * sw->bw, sw->h + 2 * sw->bw);
            }
        }
    }
    if (!includeInferiors)
        for (Window c : w->kids) {
            const Win* cw = win(c);
            if (cw && cw->mapped && !cw->inputOnly) {
                int cx, cy;
                originOnSurface(cw, cx, cy);
                subtractRect(r, cx - cw->bw, cy - cw->bw, cw->w + 2 * cw->bw, cw->h + 2 * cw->bw);
            }
        }
    return r;
}

void error(unsigned char code, XID resource, unsigned char majorCode)
{
    XErrorEvent e;
    memset(&e, 0, sizeof e);
    e.type = 0;
    e.display = g.dpy;
    e.resourceid = resource;
    e.serial = g.dpy ? g.dpy->request : 0;
    e.error_code = code;
    e.request_code = majorCode;
    if (g.errorHandler)
        g.errorHandler(g.dpy, &e);
    else
        // X's default handler ends the program; cowkit_x11's says what happened and goes on
        fprintf(stderr, "cowkit_x11: X error %d (request %d, resource 0x%lx)\n", code, majorCode, (unsigned long)resource);
}

}  // namespace cowx11
