/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11/graphics (0.37.35.08): the graphics options of Forrest Cowcat's Qt port of Consed
 * (performance display, HDR switch, shadows, anti-aliasing, vertical sync) for windows shown by
 * cowkit_x11 or by cowkit_motif's XPresenter. His design; no Consed code is used. No Qt, no X.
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
/* xgraphicstest.c -- CowKit 0.37.35.08, requested by Forrest Cowcat: the graphics options on X windows (cowkit_x11.h):
   the X picture (XGetImage) stays as drawn, the display's clicks never reach the program, the others do, the menu
   comes as a ClientMessage.  Last line: "XGRAPHICSTEST RESULT: PASS" or FAIL. */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "cowkit_x11.h"

static int bad = 0;
static char kept[64];

static void check(int ok, const char* what)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    bad += !ok;
}

static void keep(const char* name, const char* value) { snprintf(kept, sizeof kept, "%s=%s", name, value); }

/* [patched] 0.37.43.00: by the clock (a wait ends early when an event comes) */
static double seconds(void)
{
    struct timespec t;
#ifdef _WIN32
    timespec_get(&t, TIME_UTC);
#else
    clock_gettime(CLOCK_MONOTONIC, &t);   /* (Android has timespec_get only since API 29) */
#endif
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

static void run(int ms)
{
    const double end = seconds() + ms / 1000.0;
    while (seconds() < end)
        CowkitX11WaitForEvents(20);
}

static int events(Display* d, int type)
{
    XEvent e;
    int n = 0;
    while (XPending(d)) {
        XNextEvent(d, &e);
        n += e.type == type;
    }
    return n;
}

static int click(Display* d, int button, int x, int y)
{
    CowkitX11TestMotion(x, y);
    events(d, 0);
    CowkitX11TestButton(button, 1);
    CowkitX11TestButton(button, 0);
    return events(d, ButtonPress);
}

int main(void)
{
    Display* d = XOpenDisplay(NULL);
    Window top, a, junk;
    XImage *before, *after;
    XEvent e;
    GC gc;
    int i, x, y, rx, ry, same = 1, tx = -1, ty = -1;
    XSizeHints h;

    if (!d)
        return 1;
    top = XCreateSimpleWindow(d, DefaultRootWindow(d), 50, 60, 400, 300, 0, 0, 0x203040);
    memset(&h, 0, sizeof h);
    h.flags = USPosition | USSize;
    h.x = 50;
    h.y = 60;
    h.width = 400;
    h.height = 300;
    XSetWMNormalHints(d, top, &h);
    a = XCreateSimpleWindow(d, top, 20, 10, 360, 280, 0, 0, 0x101010);
    XSelectInput(d, a, ButtonPressMask | ButtonReleaseMask | ExposureMask);
    XMapWindow(d, a);
    XMapWindow(d, top);
    run(300);
    gc = XCreateGC(d, a, 0, NULL);
    for (i = 0; i < 40; ++i) {
        XSetForeground(d, gc, 0x30a040u * (unsigned)i);
        XDrawLine(d, a, gc, 0, i * 7, 359, 279 - i * 5);
    }
    run(100);
    before = XGetImage(d, a, 0, 0, 360, 280, AllPlanes, ZPixmap);
    XTranslateCoordinates(d, a, DefaultRootWindow(d), 0, 0, &rx, &ry, &junk);

    check(!strcmp(CowkitX11GraphicsOption("hud"), "off") && !strcmp(CowkitX11GraphicsOption("hdrswitch"), "off"), "off at the start");
    check(!CowkitX11GraphicsView(12345678, COWKIT_X11_GRAPHICS_RIGHT), "no such window");
    check(CowkitX11GraphicsView(a, COWKIT_X11_GRAPHICS_RIGHT) == 1, "a window gets them");
    run(100);
    check(click(d, 1, rx + 350, ry + 8) == 1, "all off: a click there is the program's");

    CowkitX11SetGraphicsKeeper(keep);
    check(CowkitX11SetGraphicsOption("hud", "on") == 1 && !CowkitX11SetGraphicsOption("nonsense", "on"), "options by name");
    check(!kept[0], "set by the program: not kept");
    run(400);
    check((CowkitX11GraphicsState(a) & COWKIT_X11_GRAPHICS_SHOWN) != 0, "the display is shown");
    after = XGetImage(d, a, 0, 0, 360, 280, AllPlanes, ZPixmap);
    for (y = 0; y < 280; ++y)
        for (x = 0; x < 360; ++x)
            same = same && XGetPixel(before, x, y) == XGetPixel(after, x, y);
    check(same, "the X picture is as drawn");
    check(click(d, 1, rx + 100, ry + 200) == 1, "a click beside it is the program's");
    for (y = 0; y < 20 && tx < 0; y += 2)
        for (x = 358; x > 330 && tx < 0; x -= 2)
            if (!click(d, 1, rx + x, ry + y)) {
                tx = x;
                ty = y;
            }
    check(tx >= 0, "a click on its triangle is not");
    run(700);
    check(!(CowkitX11GraphicsState(a) & COWKIT_X11_GRAPHICS_SHOWN), "it hides the display");
    CowkitX11GraphicsDo(a, "hide");
    run(500);
    check((CowkitX11GraphicsState(a) & COWKIT_X11_GRAPHICS_SHOWN) != 0, "and the menu's item shows it");
    CowkitX11GraphicsDo(a, "float");
    run(300);
    check((CowkitX11GraphicsState(a) & COWKIT_X11_GRAPHICS_FLOATING) != 0, "floating");
    CowkitX11GraphicsDo(a, "float");
    run(400);

    CowkitX11TestMotion(rx + tx, ry + ty);
    events(d, 0);
    CowkitX11TestButton(3, 1);
    CowkitX11TestButton(3, 0);
    for (i = 0; XPending(d);) {
        XNextEvent(d, &e);
        if (e.type == ClientMessage && e.xclient.message_type == XInternAtom(d, "COWKIT_GRAPHICS_MENU", False) &&
            e.xclient.window == a && e.xclient.data.l[0] == rx + tx && e.xclient.data.l[1] == ry + ty)
            ++i;
        if (e.type == ButtonPress || e.type == ButtonRelease)
            i = -100;
    }
    check(i == 1, "a right click: the menu's message, and no button events");
    CowkitX11ChangeGraphicsOption("hud", "off");
    check(!strcmp(kept, "hud=off"), "the user's choice: kept");
    run(100);
    check(click(d, 1, rx + tx, ry + ty) == 1, "off again: a click there is the program's");

    /* 0.37.43.00: two lines in a place of the program's; its triangle at that place's top right */
    CowkitX11SetGraphicsOption("hud", "on");
    check(!CowkitX11GraphicsSpot(top, 0, 0, 100, 40, 36, 60, 0xffff00, 0xffff00), "a place in a window without a display: no");
    check(CowkitX11GraphicsSpot(a, 10, 100, 200, 40, 136, 80, 0xffff00, 0x00ff00) == 1, "a place of the program's");
    run(200);
    check(click(d, 1, rx + tx, ry + ty) == 1, "the display left the corner");
    check(click(d, 1, rx + 208, ry + 102) == 0, "and is in its place");
    run(700);
    check(!(CowkitX11GraphicsState(a) & COWKIT_X11_GRAPHICS_SHOWN), "a click on its triangle there hides it");
    CowkitX11GraphicsDo(a, "hide");
    run(400);
    CowkitX11GraphicsDo(a, "float");
    run(300);
    XDestroyWindow(d, a);          /* with its small window */
    run(100);
    check(CowkitX11GraphicsState(a) == 0, "destroyed: forgotten");
    XDestroyWindow(d, top);
    XCloseDisplay(d);
    printf("XGRAPHICSTEST RESULT: %s\n", bad ? "FAIL" : "PASS");
    return bad != 0;
}
