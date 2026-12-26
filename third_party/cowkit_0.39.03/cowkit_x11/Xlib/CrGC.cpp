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
// CrGC.cpp -- cowkit_x11 (requested by Forrest Cowcat): XCreateGC, _XFlushGCCache, in place of libX11's CrGC.c.
// The GC is libX11's own struct (Xlibint.h); its values are read straight from gc->values when
// drawing.
#include "../core/cowx11.h"

using namespace cowx11;

extern "C" {
GC XCreateGC(Display* dpy, Drawable d, unsigned long valuemask, XGCValues* values)
{
    (void)d;
    GC gc = (GC)Xcalloc(1, sizeof(struct _XGC));
    if (!gc)
        return nullptr;
    // the protocol's defaults
    XGCValues& v = gc->values;
    v.function = GXcopy;
    v.plane_mask = AllPlanes;
    v.foreground = 0;
    v.background = 1;
    v.line_width = 0;
    v.line_style = LineSolid;
    v.cap_style = CapButt;
    v.join_style = JoinMiter;
    v.fill_style = FillSolid;
    v.fill_rule = EvenOddRule;
    v.arc_mode = ArcPieSlice;
    v.tile = ~0UL;
    v.stipple = ~0UL;
    v.ts_x_origin = v.ts_y_origin = 0;
    v.font = ~0UL;
    v.subwindow_mode = ClipByChildren;
    v.graphics_exposures = True;
    v.clip_x_origin = v.clip_y_origin = 0;
    v.clip_mask = None;
    v.dash_offset = 0;
    v.dashes = 4;
    gc->gid = newId();
    g.gcsById[gc->gid] = gc;   // [patched] 0.37.23.01 (xephem): for XGContextFromGC ids in XQueryFont / XQueryTextExtents
    gc->rects = False;
    gc->dashes = False;
    gc->ext_data = nullptr;
    if (valuemask)
        applyGCValues(gc, valuemask, values);
    gc->dirty = 0;
    (void)dpy;
    return gc;
}

void _XFlushGCCache(Display* dpy, GC gc)
{
    (void)dpy;
    gc->dirty = 0;   // nothing to send: drawing reads gc->values
}

// [patched] 0.37.23.01, requested by Forrest Cowcat: found missing while porting XEphem (skyviewmenu5.cpp passes it to
// XQueryTextExtents); as libX11's CrGC.c
GContext XGContextFromGC(GC gc)
{
    return gc->gid;
}

}  // extern "C"

namespace cowx11 {

void applyGCValues(GC gc, unsigned long mask, XGCValues* in)
{
    if (!gc || !in)
        return;
    XGCValues& v = gc->values;
    if (mask & GCFunction) v.function = in->function;
    if (mask & GCPlaneMask) v.plane_mask = in->plane_mask;
    if (mask & GCForeground) v.foreground = in->foreground;
    if (mask & GCBackground) v.background = in->background;
    if (mask & GCLineWidth) v.line_width = in->line_width;
    if (mask & GCLineStyle) v.line_style = in->line_style;
    if (mask & GCCapStyle) v.cap_style = in->cap_style;
    if (mask & GCJoinStyle) v.join_style = in->join_style;
    if (mask & GCFillStyle) v.fill_style = in->fill_style;
    if (mask & GCFillRule) v.fill_rule = in->fill_rule;
    if (mask & GCTile) v.tile = in->tile;
    if (mask & GCStipple) v.stipple = in->stipple;
    if (mask & GCTileStipXOrigin) v.ts_x_origin = in->ts_x_origin;
    if (mask & GCTileStipYOrigin) v.ts_y_origin = in->ts_y_origin;
    if (mask & GCFont) v.font = in->font;
    if (mask & GCSubwindowMode) v.subwindow_mode = in->subwindow_mode;
    if (mask & GCGraphicsExposures) v.graphics_exposures = in->graphics_exposures;
    if (mask & GCClipXOrigin) v.clip_x_origin = in->clip_x_origin;
    if (mask & GCClipYOrigin) v.clip_y_origin = in->clip_y_origin;
    if (mask & GCClipMask) {
        v.clip_mask = in->clip_mask;
        gc->rects = False;
        g.gcExtras[gc].clipRects.clear();
    }
    if (mask & GCDashOffset) v.dash_offset = in->dash_offset;
    if (mask & GCDashList) {
        v.dashes = in->dashes;
        gc->dashes = False;
    }
    if (mask & GCArcMode) v.arc_mode = in->arc_mode;
}

}  // namespace cowx11
