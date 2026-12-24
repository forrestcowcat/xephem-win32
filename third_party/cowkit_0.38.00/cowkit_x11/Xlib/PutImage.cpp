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
// PutImage.cpp -- cowkit_x11 (requested by Forrest Cowcat): XPutImage, _XReverse_Bytes, in place of libX11's PutImage.c.
#include "../core/cowx11.h"

extern "C" {
#include <X11/ImUtil.h>   // (no extern "C" of its own)
}

using namespace cowx11;

extern "C" {
int XPutImage(Display* dpy, Drawable d, GC gc, XImage* image, int src_x, int src_y, int dest_x, int dest_y,
              unsigned int width, unsigned int height)
{
    (void)dpy;
    if (!image || width == 0 || height == 0)
        return 1;
    // an XImage made by hand (XCreateBitmapFromData's, on the stack) has no pixel functions yet:
    // a copy gets them (libX11's ImUtil.c), the caller's struct is left as it is
    XImage local;
    if (!image->f.get_pixel) {
        local = *image;
        _XInitImageFuncPtrs(&local);
        image = &local;
    }
    // XYBitmap: 1 bits in the foreground, 0 bits in the background; the other formats: the pixels
    bool bitmap = image->format == XYBitmap;
    std::vector<uint32_t> px((size_t)width * height);
    for (unsigned j = 0; j < height; ++j)
        for (unsigned i = 0; i < width; ++i) {
            unsigned long v = XGetPixel(image, src_x + (int)i, src_y + (int)j);
            if (bitmap)
                v = v ? gc->values.foreground : gc->values.background;
            px[(size_t)j * width + i] = (uint32_t)v;
        }
    draw(d, gc, [&](const be::PaintState& st) {
        be::putPixels(st, dest_x, dest_y, (int)width, (int)height, px.data());
    });
    return 1;
}

// each byte's bits in the other order (libX11 keeps this in PutImage.c for its image code)
int _XReverse_Bytes(unsigned char* bpt, int nb)
{
    for (int i = 0; i < nb; ++i) {
        unsigned char b = bpt[i], r = 0;
        for (int k = 0; k < 8; ++k)
            if (b & (1 << k))
                r = (unsigned char)(r | (0x80 >> k));
        bpt[i] = r;
    }
    return 0;
}

}  // extern "C"
