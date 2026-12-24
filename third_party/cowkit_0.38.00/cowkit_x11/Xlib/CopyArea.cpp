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
// CopyArea.cpp -- cowkit_x11 (requested by Forrest Cowcat): XCopyArea, in place of libX11's CopyArea.c.
#include "../core/cowx11.h"

using namespace cowx11;

extern "C" {
int XCopyArea(Display* dpy, Drawable src, Drawable dest, GC gc, int src_x, int src_y,
              unsigned int width, unsigned int height, int dest_x, int dest_y)
{
    (void)dpy;
    be::Surface s = nullptr;
    int sox = 0, soy = 0;
    if (!sourceOf(src, s, sox, soy))
        return 1;
    // [patched] qt3b_m45_01 (requested by Forrest Cowcat): only the part of the source that is there
    // (core/draw.cpp copySourceRegion); GraphicsExpose for the rest
    Region have = copySourceRegion(src, gc, src_x, src_y, (int)width, (int)height);
    draw(dest, gc, [&](const be::PaintState& st) {
        if (have->numRects > 1 && s == st.surface) {
            // several pieces within one surface: X reads the whole source before writing, so the
            // source goes to a scratch surface first, or a piece could copy one already moved
            Pix* sp = pix(src);
            be::Surface tmp = be::newSurface((int)width, (int)height, sp ? sp->depth : 24);
            be::PaintState plain;
            plain.surface = tmp;
            plain.noClip = true;
            be::copyArea(plain, s, sox, soy, src_x, src_y, (int)width, (int)height, 0, 0);
            for (long i = 0; i < have->numRects; ++i) {
                const BOX& b = have->rects[i];
                be::copyArea(st, tmp, 0, 0, b.x1 - src_x, b.y1 - src_y, b.x2 - b.x1, b.y2 - b.y1,
                             dest_x + (b.x1 - src_x), dest_y + (b.y1 - src_y));
            }
            be::freeSurface(tmp);
            return;
        }
        for (long i = 0; i < have->numRects; ++i) {
            const BOX& b = have->rects[i];
            be::copyArea(st, s, sox, soy, b.x1, b.y1, b.x2 - b.x1, b.y2 - b.y1, dest_x + (b.x1 - src_x), dest_y + (b.y1 - src_y));
        }
    });
    Region missing = XCreateRegion();
    XRectangle all = { (short)src_x, (short)src_y, (unsigned short)width, (unsigned short)height };
    XUnionRectWithRegion(&all, missing, missing);
    XSubtractRegion(missing, have, missing);
    XOffsetRegion(missing, dest_x - src_x, dest_y - src_y);
    copyExposures(dest, gc, missing, X_CopyArea);
    XDestroyRegion(missing);
    XDestroyRegion(have);
    return 1;
}

}  // extern "C"
