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
/* xgpudrawtest.c -- CowKit 0.37.35.17, requested by Forrest Cowcat: the "drawn by the GPU" mode on the screen.
   Rectangles, text and pictures must be there pixel for pixel, lines and discs in their places with smooth
   edges, GXxor twice must leave nothing, and with the mode off the screen is the X picture again.  Last line:
   "XGPUDRAWTEST RESULT: PASS", "FAIL", or "SKIP" where the graphics API can not draw them. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "cowkit_x11.h"

#define W 256
#define H 192

static Display *d;
static Window a;
static GC gc;
static int bad = 0;
static unsigned int screen[W * H], pixels[W * H];
static const unsigned int palette[] = { 0x102040, 0xff0000, 0x00ff00, 0x3060ff, 0xffff00, 0xffffff };

static void check(int ok, const char *what)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    fflush(stdout);
    bad += !ok;
}

static void run(int ms)
{
    int i;
    XEvent e;
    for (i = 0; i < ms / 20; ++i) {
        CowkitX11WaitForEvents(20);
        while (XPending(d))
            XNextEvent(d, &e);
    }
}

/* the picture, drawn as programs do it: into a pixmap, then copied */
static void draw(void)
{
    static char data[32 * 32 * 4];
    int x, y;
    Pixmap p = XCreatePixmap(d, a, W, H, (unsigned)DefaultDepth(d, DefaultScreen(d)));
    XImage *im = XCreateImage(d, DefaultVisual(d, DefaultScreen(d)), (unsigned)DefaultDepth(d, DefaultScreen(d)), ZPixmap, 0, data, 32, 32, 32, 0);
    XPoint t[3] = { { 150, 100 }, { 230, 130 }, { 170, 170 } };
    XSetForeground(d, gc, palette[0]);
    XFillRectangle(d, p, gc, 0, 0, W, H);
    XSetForeground(d, gc, palette[1]);
    XFillRectangle(d, p, gc, 4, 4, 40, 10);          /* top left: which way is up */
    XSetForeground(d, gc, palette[2]);
    XDrawLine(d, p, gc, 10, 180, 120, 131);
    XDrawLine(d, p, gc, 60, 8, 180, 8);
    XSetForeground(d, gc, palette[3]);
    XFillArc(d, p, gc, 20, 40, 61, 61, 0, 360 * 64);
    XSetForeground(d, gc, palette[4]);
    XFillPolygon(d, p, gc, t, 3, Convex, CoordModeOrigin);
    XSetForeground(d, gc, palette[5]);
    XDrawString(d, p, gc, 100, 50, "Cowcat", 6);
    for (y = 0; y < 32; ++y)
        for (x = 0; x < 32; ++x)
            XPutPixel(im, x, y, (unsigned long)(x * 8) << 16 | (unsigned long)(y * 8) << 8 | 0x55u);
    XPutImage(d, p, gc, im, 0, 0, 200, 20, 32, 32);
    XCopyArea(d, p, a, gc, 0, 0, W, H, 0, 0);
    XFreePixmap(d, p);
    im->data = NULL;
    XDestroyImage(im);
    XSync(d, False);
}

static int grab(void)
{
    int rx, ry, x, y;
    Window junk;
    XImage *im = XGetImage(d, a, 0, 0, W, H, AllPlanes, ZPixmap);
    for (y = 0; y < H; ++y)
        for (x = 0; x < W; ++x)
            pixels[y * W + x] = (unsigned int)XGetPixel(im, x, y) & 0xffffffu;
    XDestroyImage(im);
    XTranslateCoordinates(d, a, DefaultRootWindow(d), 0, 0, &rx, &ry, &junk);
    if (!CowkitX11TestGrabScreen(rx, ry, W, H, screen))
        return 0;
    for (x = y = 0; x < W * H; ++x) {
        screen[x] &= 0xffffffu;
        y += screen[x] != 0;
    }
    return y > 0;                                    /* all black: the screen can not be read (WSLg) */
}

/* the X picture is plain around x, y */
static int plain(int x, int y)
{
    int i, j;
    for (j = y - 1; j <= y + 1; ++j)
        for (i = x - 1; i <= x + 1; ++i)
            if (i >= 0 && j >= 0 && i < W && j < H && pixels[j * W + i] != pixels[y * W + x])
                return 0;
    return 1;
}

static int differ(int x0, int y0, int w, int h, int onlyPlain)
{
    int x, y, n = 0;
    for (y = y0; y < y0 + h; ++y)
        for (x = x0; x < x0 + w; ++x)
            if (screen[y * W + x] != pixels[y * W + x] && (!onlyPlain || plain(x, y))) {
                if (!n)
                    printf("     first at %d,%d: screen %06x, X %06x\n", x, y, screen[y * W + x], pixels[y * W + x]);
                ++n;
            }
    return n;
}

/* colours on the left side that nobody drew: smooth edges */
static int between(void)
{
    int x, y, n = 0;
    size_t i;
    for (y = 20; y < H; ++y)
        for (x = 0; x < 95; ++x) {
            for (i = 0; i < sizeof palette / sizeof palette[0]; ++i)
                if (screen[y * W + x] == palette[i])
                    break;
            n += i == sizeof palette / sizeof palette[0];
        }
    return n;
}

static void sharp(const char *when)
{
    char s[120];
    snprintf(s, sizeof s, "%s: rectangles, level lines", when);
    check(!differ(0, 0, 190, 18, 0), s);
    snprintf(s, sizeof s, "%s: text", when);
    check(!differ(96, 36, 60, 20, 0), s);
    snprintf(s, sizeof s, "%s: a picture", when);
    check(!differ(196, 16, 40, 40, 0), s);
    snprintf(s, sizeof s, "%s: shapes in their places", when);
    check(!differ(0, 0, W, H, 1), s);
}

int main(int argc, char **argv)
{
    Window top;
    XSizeHints h;
    XWindowChanges wc;
    int i, n;

    d = XOpenDisplay(NULL);
    if (!d)
        return 1;
    top = XCreateSimpleWindow(d, DefaultRootWindow(d), 80, 60, W + 40, H + 30, 0, 0, 0x808080);
    memset(&h, 0, sizeof h);
    h.flags = USPosition | USSize;
    h.x = 80;
    h.y = 60;
    h.width = W + 40;
    h.height = H + 30;
    XSetWMNormalHints(d, top, &h);
    a = XCreateSimpleWindow(d, top, 20, 14, W, H, 0, 0, palette[0]);
    XSelectInput(d, a, ExposureMask);
    XMapWindow(d, a);
    XMapWindow(d, top);
    run(300);
    gc = XCreateGC(d, a, 0, NULL);
    XSetGraphicsExposures(d, gc, False);
    CowkitX11GraphicsView(a, COWKIT_X11_GRAPHICS_RIGHT);
    draw();
    run(300);
    printf("%s\n", CowkitX11PresentInfo());
    if (strcmp(CowkitX11GraphicsOption("candraw"), "on") || !grab()) {
        printf("XGPUDRAWTEST RESULT: SKIP (%s)\n", strcmp(CowkitX11GraphicsOption("candraw"), "on") ?
               "this graphics API does not draw shapes" : "the screen can not be read");
        return 77;
    }
    check(!differ(0, 0, W, H, 0), "off at the start: the X picture");

    CowkitX11SetGraphicsOption("draw", "gpu");
    CowkitX11SetGraphicsOption("msaa", "4");
    draw();
    for (i = 0, n = 0; i < 20 && n <= 100; ++i) {    /* (the first time it has shaders to make) */
        run(200);
        grab();
        n = between();
    }
    printf("     %d pixels between two colours\n", n);
    check(n > 100, "MSAA: smooth edges");
    sharp("MSAA");

    CowkitX11SetGraphicsOption("msaa", "off");
    run(300);
    grab();
    check(between() == 0, "no MSAA: hard edges");
    sharp("no MSAA");
    CowkitX11SetGraphicsOption("msaa", "4");

    XSetFunction(d, gc, GXxor);                      /* a rubber band on the window itself */
    XSetForeground(d, gc, 0xffffff);
    XDrawRectangle(d, a, gc, 30, 30, 120, 90);
    XSync(d, False);
    run(200);
    grab();
    check(screen[30 * W + 40] == (palette[0] ^ 0xffffffu) && screen[60 * W + 150] == (palette[0] ^ 0xffffffu), "GXxor: a rubber band");
    XDrawRectangle(d, a, gc, 30, 30, 120, 90);
    XSync(d, False);
    XSetFunction(d, gc, GXcopy);
    run(200);
    grab();
    sharp("the band away");
    for (i = 0; i < 40; ++i) {                       /* frame after frame */
        draw();
        run(20);
    }
    run(200);
    grab();
    check(between() > 100, "after 40 frames: smooth");
    sharp("after 40 frames");

    wc.width = W + 90;
    wc.height = H + 60;
    XConfigureWindow(d, top, CWWidth | CWHeight, &wc);
    run(300);
    draw();
    run(300);
    grab();
    sharp("another size of the window");

    CowkitX11SetGraphicsOption("draw", "cpu");
    run(300);
    grab();
    check(!differ(0, 0, W, H, 0), "off again: the X picture");
    if (argc > 1)                                    /* which API was asked for */
        check(strstr(CowkitX11PresentInfo(), argv[1]) != NULL, argv[1]);
    printf("XGPUDRAWTEST RESULT: %s\n", bad ? "FAIL" : "PASS");
    XCloseDisplay(d);
    return bad != 0;
}
