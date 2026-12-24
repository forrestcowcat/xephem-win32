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
// SendEvent.cpp -- cowkit_x11 (requested by Forrest Cowcat): XSendEvent, in place of libX11's SendEvent.c.
#include "../core/cowx11.h"

using namespace cowx11;

extern "C" {
Status XSendEvent(Display* dpy, Window w, Bool propagate, long event_mask, XEvent* event_send)
{
    (void)dpy;
    Win* to = nullptr;
    if (w == PointerWindow)
        to = win(g.pointerWin);
    else if (w == InputFocus)
        to = win(g.focus);
    else
        to = win(w);
    if (!to) {
        if (w != PointerWindow && w != InputFocus)
            error(BadWindow, w, X_SendEvent);
        return 0;
    }
    XEvent ev = *event_send;
    ev.xany.send_event = True;
    if (event_mask == 0) {          // to the client that made the window: this one
        enqueue(ev);
        return 1;
    }
    for (Win* x = to; x; x = win(x->parent)) {
        if (selects(x, event_mask)) {
            enqueue(ev);
            return 1;
        }
        if (!propagate || (x->dontPropagate & event_mask))
            break;
    }
    return 1;
}

}  // extern "C"
