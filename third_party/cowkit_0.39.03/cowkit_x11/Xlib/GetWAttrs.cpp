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
// GetWAttrs.cpp -- cowkit_x11 (requested by Forrest Cowcat): XGetWindowAttributes, in place of libX11's GetWAttrs.c.
#include "../core/cowx11.h"

using namespace cowx11;

extern "C" {
Status XGetWindowAttributes(Display* dpy, Window w, XWindowAttributes* a)
{
    Win* x = win(w);
    if (!x) {
        error(BadWindow, w, X_GetWindowAttributes);
        return 0;
    }
    memset(a, 0, sizeof *a);
    a->x = x->x; a->y = x->y;
    a->width = x->w; a->height = x->h;
    a->border_width = x->bw;
    a->depth = x->depth;
    a->visual = x->visual;
    a->root = g.root;
    a->c_class = x->inputOnly ? InputOnly : InputOutput;
    a->bit_gravity = x->bitGravity;
    a->win_gravity = x->winGravity;
    a->backing_store = x->backingStore;
    a->backing_planes = AllPlanes;
    a->backing_pixel = 0;
    a->save_under = x->saveUnder;
    a->colormap = x->cmap;
    a->map_installed = True;
    a->map_state = !x->mapped ? IsUnmapped : viewable(x) ? IsViewable : IsUnviewable;
    a->all_event_masks = x->eventMask;
    a->your_event_mask = x->eventMask;
    a->do_not_propagate_mask = x->dontPropagate;
    a->override_redirect = x->overrideRedirect;
    a->screen = &dpy->screens[0];
    return 1;
}

}  // extern "C"
