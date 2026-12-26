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
// xcb_io.cpp -- cowkit_x11 (requested by Forrest Cowcat): _XEatDataWords, _XFlush (_XFlushIt on Windows), _XIDHandler, _XRead, _XReadPad, _XReply, _XSend, in place of libX11's xcb_io.c.
// libX11's wire input and output (through XCB): cowkit_x11 has no wire. Flushing has nothing to
// send; a reply never comes.
#include "../core/cowx11.h"

using namespace cowx11;

extern "C" {
// _XFlush: on Windows Xlibint.h names it _XFlushIt
void _XFlush(Display* dpy)
{
    dpy->bufptr = dpy->buffer;
}

void _XSend(Display* dpy, const char* data, long size)
{
    (void)data; (void)size;
    dpy->bufptr = dpy->buffer;
}

Status _XReply(Display* dpy, xReply* rep, int extra, Bool discard)
{
    (void)dpy; (void)extra; (void)discard;
    COWX11_NOT_PORTED_YET("_XReply (a reply from an X server)");
    memset(rep, 0, sizeof(xReply));
    return 0;
}

int _XRead(Display* dpy, char* data, long size)
{
    (void)dpy;
    if (data && size > 0)
        memset(data, 0, (size_t)size);
    return 0;
}

void _XReadPad(Display* dpy, char* data, long size)
{
    _XRead(dpy, data, size);
}

void _XEatDataWords(Display* dpy, unsigned long n)
{
    (void)dpy; (void)n;
}

void _XIDHandler(Display* dpy)
{
    (void)dpy;
}

}  // extern "C"
