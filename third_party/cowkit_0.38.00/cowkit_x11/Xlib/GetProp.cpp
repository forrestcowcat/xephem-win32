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
// GetProp.cpp -- cowkit_x11 (requested by Forrest Cowcat): XGetWindowProperty, in place of libX11's GetProp.c.
// X's GetProperty rules: offset and length in 32-bit units, the type checked, delete after the last
// part is read.
#include "../core/cowx11.h"

using namespace cowx11;

extern "C" {
int XGetWindowProperty(Display* dpy, Window w, Atom property, long long_offset, long long_length, Bool del,
                       Atom req_type, Atom* actual_type_return, int* actual_format_return,
                       unsigned long* nitems_return, unsigned long* bytes_after_return, unsigned char** prop_return)
{
    (void)dpy;
    *actual_type_return = None;
    *actual_format_return = 0;
    *nitems_return = 0;
    *bytes_after_return = 0;
    *prop_return = nullptr;
    Win* x = win(w);
    if (!x) {
        error(BadWindow, w, X_GetProperty);
        return BadWindow;
    }
    auto it = x->props.find(property);
    if (it == x->props.end())
        return Success;
    Prop& p = it->second;
    size_t unit = (size_t)p.format / 8;               // bytes per item as the server counts them
    size_t n = p.nItems() * unit;                     // the value's length in the server's bytes
    *actual_type_return = p.type;
    *actual_format_return = p.format;
    if (req_type != AnyPropertyType && req_type != p.type) {
        *bytes_after_return = (unsigned long)n;
        return Success;
    }
    long long i = 4LL * long_offset;
    if (i < 0 || (size_t)i > n) {
        error(BadValue, (XID)long_offset, X_GetProperty);
        *actual_type_return = None;
        *actual_format_return = 0;
        return BadValue;
    }
    size_t t = n - (size_t)i;
    size_t l = (long_length < 0) ? 0 : (size_t)4 * (size_t)long_length;
    if (l > t)
        l = t;
    size_t items = l / unit;
    size_t first = (size_t)i / unit;
    *bytes_after_return = (unsigned long)(t - l);
    *nitems_return = (unsigned long)items;
    size_t cbytes = items * p.itemSize();
    unsigned char* out = (unsigned char*)Xmalloc(cbytes + 1);   // Xlib adds a 0 at the end
    if (!out)
        return BadAlloc;
    if (cbytes)
        memcpy(out, p.data.data() + first * p.itemSize(), cbytes);
    out[cbytes] = 0;
    *prop_return = out;
    if (del && *bytes_after_return == 0)
        deleteProperty(x, property);
    return Success;
}

}  // extern "C"
