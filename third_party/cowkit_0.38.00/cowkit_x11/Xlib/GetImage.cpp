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
// GetImage.cpp -- cowkit_x11 (requested by Forrest Cowcat): XGetImage, XGetSubImage, in place of libX11's GetImage.c.
// [patched] 0.37.23.01: XGetSubImage, found missing while porting XEphem 4.3.0 to C++17 (rotated.cpp).
#include "../core/cowx11.h"

extern "C" {
#include <X11/ImUtil.h>   // _XSetImage (0.37.23.01; the header has no extern "C" of its own)
}

using namespace cowx11;

extern "C" {
XImage* XGetImage(Display* dpy, Drawable d, int x, int y, unsigned int width, unsigned int height,
                  unsigned long plane_mask, int format)
{
    be::Surface s = nullptr;
    int ox = 0, oy = 0, depth = 24;
    if (Win* w = win(d)) {
        Win* t = topOf(w);
        if (!t || !t->top || !viewable(w) || w->inputOnly) {
            error(BadMatch, d, X_GetImage);
            return nullptr;
        }
        s = be::topSurface(t->top);
        originOnSurface(w, ox, oy);
        depth = w->depth;
    } else if (Pix* p = pix(d)) {
        s = p->surface;
        depth = p->depth;
    } else {
        error(BadDrawable, d, X_GetImage);
        return nullptr;
    }
    if (width == 0 || height == 0)
        return nullptr;
    XImage* img = XCreateImage(dpy, depth == 1 ? nullptr : &g.visual, (unsigned)depth, format, 0, nullptr,
                               width, height, 32, 0);
    if (!img)
        return nullptr;
    size_t bytes = (size_t)img->bytes_per_line * height * (format == XYPixmap ? (size_t)depth : 1);
    img->data = (char*)Xcalloc(bytes ? bytes : 1, 1);
    if (!img->data) {
        XDestroyImage(img);
        return nullptr;
    }
    std::vector<uint32_t> px((size_t)width * height);
    be::getPixels(s, ox + x, oy + y, (int)width, (int)height, px.data());
    for (unsigned j = 0; j < height; ++j)
        for (unsigned i = 0; i < width; ++i)
            XPutPixel(img, (int)i, (int)j, px[(size_t)j * width + i] & plane_mask);
    return img;
}

// [patched] 0.37.23.01, requested by Forrest Cowcat (XEphem): as libX11's GetImage.c -- XGetImage, then
// _XSetImage (ImUtil.c, built as it is) puts it into dest_image at dest_x, dest_y.
XImage* XGetSubImage(Display* dpy, Drawable d, int x, int y, unsigned int width, unsigned int height,
                     unsigned long plane_mask, int format, XImage* dest_image, int dest_x, int dest_y)
{
    XImage* temp = XGetImage(dpy, d, x, y, width, height, plane_mask, format);
    if (!temp)
        return nullptr;
    _XSetImage(temp, dest_image, dest_x, dest_y);
    XDestroyImage(temp);
    return dest_image;
}

}  // extern "C"
