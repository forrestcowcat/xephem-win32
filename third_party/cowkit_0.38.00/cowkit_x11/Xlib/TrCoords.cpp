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
// TrCoords.cpp -- cowkit_x11 (requested by Forrest Cowcat): XTranslateCoordinates, in place of libX11's TrCoords.c.
#include "../core/cowx11.h"

using namespace cowx11;

extern "C" {
Bool XTranslateCoordinates(Display* dpy, Window src_w, Window dest_w, int src_x, int src_y, int* dest_x_return,
                           int* dest_y_return, Window* child_return)
{
    (void)dpy;
    Win* s = win(src_w);
    Win* d = win(dest_w);
    *child_return = None;
    if (!s || !d) {
        error(BadWindow, s ? dest_w : src_w, X_TranslateCoords);
        return False;
    }
    int sx = 0, sy = 0, dx = 0, dy = 0;
    if (s->id != g.root) rootPosition(s, sx, sy);
    if (d->id != g.root) rootPosition(d, dx, dy);
    *dest_x_return = src_x + sx - dx;
    *dest_y_return = src_y + sy - dy;
    int x = *dest_x_return, y = *dest_y_return;
    for (auto it = d->kids.rbegin(); it != d->kids.rend(); ++it) {
        Win* c = win(*it);
        if (c && c->mapped && x >= c->x && y >= c->y && x < c->x + c->w + 2 * c->bw && y < c->y + c->h + 2 * c->bw) {
            *child_return = c->id;
            break;
        }
    }
    return True;
}

}  // extern "C"
