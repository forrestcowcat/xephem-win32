/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif, the half without Qt (0.37.35.03): things Motif, Xt and Xlib give a program and
 * Win32 does not, written for Forrest Cowcat's native Windows version of XEphem. No Motif code is
 * used, in namespace cowkit::motif. No Qt, no X server; portable C++17.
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
/* DrawingA_win32.h: XmDrawingArea for a native Windows program: a child window that shows an
 * XCanvas and tells the program about its size and about mouse and keys.  CowKit 0.37.35.04, requested by
 * Forrest Cowcat.  As Motif's: resize (XmNresizeCallback, also when it first gets a size) and input
 * (XmNinputCallback).  Exposure needs no callback: the canvas is shown again by itself.
 */
#ifndef COWKIT_MOTIF_XM_DRAWINGA_WIN32_H
#define COWKIT_MOTIF_XM_DRAWINGA_WIN32_H

#include <windows.h>

#include <functional>
#include <string>

namespace cowkit::motif {
class XCanvas;
}

namespace cowkit::motif::win32 {

/* an X event, as far as a drawing area's input callback looks at it */
struct DrawingInput {
    enum Type { ButtonPress, ButtonRelease, Motion, KeyPress, Leave } type;
    int button;			/* 1 left, 2 middle, 3 right, 4 / 5 wheel up / down (as X) */
    int x, y;			/* client pixels */
    unsigned state;		/* 1 shift, 4 control, 0x100 left, 0x200 middle, 0x400 right held (as X) */
    int key;			/* KeyPress: Windows' virtual key */
    int xroot, yroot;		/* screen pixels */
};

struct DrawingAreaCallbacks {
    std::function<void (int w, int h)> resize;	/* the canvas already has this size, cleared */
    std::function<void (const DrawingInput &)> input;
};

/* canvas: the caller's; it is resized with the window and must outlive it */
HWND createDrawingArea (HWND parent, int id, XCanvas *canvas, const DrawingAreaCallbacks &cb);
/* XCopyArea of the pixmap: the canvas was drawn on, show it now */
void drawingAreaShow (HWND);
/* 0.37.35.16: something that is shown over the picture for now and leaves no trace on the canvas (a rubber
 * band, a text that follows the pointer; X programs draw that with GXxor on the window).  draw gets a copy of
 * the canvas each time the area is shown; empty: no more */
void drawingAreaOver (HWND, const std::function<void (XCanvas &)> &draw);
/* 0.37.35.08: the performance display, the HDR switch and the anti-aliasing of the graphics options
 * (cowkit_x11/graphics/gfxhud.h) in this area; on as soon as an option is.  center: the display in the middle
 * of the top edge, for a picture that has something in its top right corner */
void drawingAreaGraphics (HWND, bool on, bool center = false);
/* how it is shown ("Win32RHI: Direct3D 11 on ...", "GDI (...)") */
std::string drawingAreaInfo (HWND);

/* a hand that holds the picture, for dragging it (0.37.35.09; Windows has only the pointing one) */
HCURSOR handCursor (void);

} // namespace cowkit::motif::win32

#endif /* COWKIT_MOTIF_XM_DRAWINGA_WIN32_H */
