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
// Font.cpp -- cowkit_x11 (requested by Forrest Cowcat): XFreeFont, XLoadQueryFont, XQueryFont, in place of libX11's Font.c.
#include "../core/cowx11.h"

using namespace cowx11;

extern "C" {
XFontStruct* XLoadQueryFont(Display* dpy, const char* name)
{
    (void)dpy;
    FontRec* f = openFont(name);
    return f ? makeFontStruct(f, true) : nullptr;
}

XFontStruct* XQueryFont(Display* dpy, XID font_ID)
{
    (void)dpy;
    // [patched] 0.37.23.01 (xephem): a GC's id may be given for its font (X allows it) -- queryFontRec
    FontRec* f = queryFontRec(font_ID);
    if (!f)
        return nullptr;
    if (f->fid != font_ID)
        ++f->refs;   // the GC's font, which the GC keeps: XFreeFont's close must not take it away
    return makeFontStruct(f, true);
}

int XFreeFont(Display* dpy, XFontStruct* fs)
{
    (void)dpy;
    if (!fs)
        return 1;
    closeFont(fontRec(fs->fid));
    if (fs->per_char)
        Xfree(fs->per_char);
    if (fs->properties)
        Xfree(fs->properties);
    _XFreeExtData(fs->ext_data);
    Xfree(fs);
    return 1;
}

}  // extern "C"
