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
// CopyGC.cpp -- cowkit_x11 (requested by Forrest Cowcat): XCopyGC, in place of libX11's CopyGC.c.
// [patched] 0.37.23.01: found missing while porting XEphem 4.3.0 to C++17 (rotated.cpp, 2 calls).
// The components in mask go from src to dest, as the X server's CopyGC: a clip list set by
// XSetClipRectangles goes with GCClipMask, the dash list with GCDashList.
#include "../core/cowx11.h"

using namespace cowx11;

extern "C" {
int XCopyGC(Display* dpy, GC src, unsigned long mask, GC dest)
{
    (void)dpy;
    if (!src || !dest || src == dest)
        return 1;
    XGCValues v = src->values;
    applyGCValues(dest, mask, &v);
    if ((mask & GCClipMask) && src->rects) {
        auto it = g.gcExtras.find(src);
        std::vector<XRectangle> rects;
        if (it != g.gcExtras.end())
            rects = it->second.clipRects;
        g.gcExtras[dest].clipRects = rects;
        dest->rects = True;
    }
    if (mask & GCDashList)
        dest->dashes = src->dashes;
    dest->dirty &= ~mask;
    return 1;
}

}  // extern "C"
