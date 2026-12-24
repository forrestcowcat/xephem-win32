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
// XKBUse.cpp -- cowkit_x11 (requested by Forrest Cowcat): XkbNoteMapChanges, XkbUseExtension, _XkbNoteCoreMapChanges, in place of libX11's XKBUse.c.
// cowkit_x11 has no XKB extension: Xlib's keyboard functions use the core keyboard mapping
// (keymap.cpp).
#include "../core/cowx11.h"

#include <X11/XKBlib.h>
#include "XKBlibint.h"   // libX11's src/xkb: XkbInfoRec

using namespace cowx11;

extern "C" {
static void freeXkbInfo(Display* dpy)
{
    Xfree(dpy->xkb_info);
    dpy->xkb_info = nullptr;
}

// As libX11 does when the server has no XKB: the display still gets its XkbInfoRec (XLookupString
// keeps its character converters there), with Xlib's default lookup controls, and is marked NoXkb.
Bool XkbUseExtension(Display* dpy, int* major_rtrn, int* minor_rtrn)
{
    if (major_rtrn) *major_rtrn = 0;
    if (minor_rtrn) *minor_rtrn = 0;
    if (!dpy->xkb_info) {
        XkbInfoPtr xkbi = (XkbInfoPtr)Xcalloc(1, sizeof(XkbInfoRec));
        if (!xkbi)
            return False;
        dpy->xkb_info = xkbi;
        dpy->free_funcs->xkb = freeXkbInfo;
        xkbi->xlib_ctrls |= (XkbLC_ControlFallback | XkbLC_ConsumeLookupMods);
    }
    dpy->flags |= XlibDisplayNoXkb;
    return False;
}

void XkbNoteMapChanges(XkbMapChangesPtr old, XkbMapNotifyEvent* new_, unsigned int wanted)
{
    (void)old; (void)new_; (void)wanted;
}

void _XkbNoteCoreMapChanges(XkbMapChangesPtr old, XMappingEvent* new_, unsigned int wanted)
{
    (void)old; (void)new_; (void)wanted;
}

}  // extern "C"
