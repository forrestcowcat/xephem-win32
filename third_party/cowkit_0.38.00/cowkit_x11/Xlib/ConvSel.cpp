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
// ConvSel.cpp -- cowkit_x11 (requested by Forrest Cowcat): XConvertSelection, in place of libX11's ConvSel.c.
// Selections between the windows of this one process; [patched] qt3b_m4_01: CLIPBOARD (and, where the
// windowing system has one, PRIMARY) joined to the system clipboard by core/clipboard.cpp.
#include "../core/cowx11.h"

using namespace cowx11;

extern "C" {
int XConvertSelection(Display* dpy, Atom selection, Atom target, Atom property, Window requestor, Time time)
{
    (void)dpy;
    if (clipboardConvert(selection, target, property, requestor, time))
        return 1;   // the system clipboard's text, answered at once
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    auto it = g.selections.find(selection);
    if (it != g.selections.end() && it->second.owner != None && win(it->second.owner)) {
        ev.xselectionrequest.type = SelectionRequest;
        ev.xselectionrequest.owner = it->second.owner;
        ev.xselectionrequest.requestor = requestor;
        ev.xselectionrequest.selection = selection;
        ev.xselectionrequest.target = target;
        ev.xselectionrequest.property = property;
        ev.xselectionrequest.time = time;
    } else {
        ev.xselection.type = SelectionNotify;
        ev.xselection.requestor = requestor;
        ev.xselection.selection = selection;
        ev.xselection.target = target;
        ev.xselection.property = None;
        ev.xselection.time = time;
    }
    enqueue(ev);
    return 1;
}

}  // extern "C"
