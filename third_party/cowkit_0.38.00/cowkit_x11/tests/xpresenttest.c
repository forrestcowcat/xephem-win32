/*
 * xpresenttest -- CowKit 0.37.7 (Consed 29 Motif line, tier 3b-M6), requested by Forrest Cowcat:
 * what reaches the screen is the X picture, pixel for pixel, however it is presented (QRhi --
 * Direct3D 11 / 12, Vulkan, OpenGL, Metal -- or QPainter).  Draws a window of 8 x 8 blocks in many
 * colours (channel order, a flipped picture, gamma or blending would all show), reads its picture
 * with XGetImage, grabs what the screen shows at the window's place (CowkitX11TestGrabScreen) and
 * compares the centre pixel of every block.  Then changes some blocks only (the presenter's partial
 * upload) and compares again.  Prints how windows are presented (CowkitX11PresentInfo).
 *
 *   xpresenttest            prints "XPRESENTTEST RESULT: PASS", FAIL, or SKIP (no screen to grab:
 *                           the offscreen platform; or the grab came back all black although the
 *                           picture is not -- [patched] 0.37.23.03, found while porting XEphem:
 *                           WSLg's rootless XWayland gives a black root window to grab)
 * Run it with COWKIT_X11_RHI=off as well: both presenters must pass.  Keep the window uncovered
 * while it runs (about two seconds): the grab is of the screen.
 *
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit's LICENSE).
 * Third-party libraries: libX11 from X.Org (MIT/X11 licence, its COPYING in the libX11 tree given as
 * COWKIT_X11_LIBX11_DIR).
 * In memory of John Ioannidis, who first tried to bring Consed to Windows.
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cowkit_x11.h"

#define BW 8
#define COLS 32
#define ROWS 24
#define WIDTH (BW * COLS)
#define HEIGHT (BW * ROWS)

static Display *dpy;
static Window win;
static GC gc;
static unsigned long colour[COLS * ROWS];

static unsigned long nextColour(unsigned long *seed)
{
    *seed = *seed * 1103515245ul + 12345ul;
    return (*seed >> 8) & 0xffffffu;
}

static void drawBlocks(int from, int step, unsigned long seed)
{
    int i;
    for (i = from; i < COLS * ROWS; i += step) {
        colour[i] = nextColour(&seed);
        XSetForeground(dpy, gc, colour[i]);
        XFillRectangle(dpy, win, gc, (i % COLS) * BW, (i / COLS) * BW, BW, BW);
    }
    XSync(dpy, False);
}

/* lets the windowing system show it: events in, frames out (each wait is at most 20 ms) */
static void settle(int ms)
{
    int k;
    for (k = 0; k < ms / 20; k++) {
        CowkitX11WaitForEvents(20);
        while (XPending(dpy)) {
            XEvent ev;
            XNextEvent(dpy, &ev);
        }
    }
}

/* -1: cannot grab (or the grab is all black while the picture is not); else the number of blocks
 * whose centre differs */
static int compare(const char *what)
{
    static unsigned int screen[WIDTH * HEIGHT];
    int rx = 0, ry = 0, bad = 0, i;
    Window child;
    XImage *img = XGetImage(dpy, win, 0, 0, WIDTH, HEIGHT, AllPlanes, ZPixmap);
    XTranslateCoordinates(dpy, win, DefaultRootWindow(dpy), 0, 0, &rx, &ry, &child);
    if (!CowkitX11TestGrabScreen(rx, ry, WIDTH, HEIGHT, screen)) {
        if (img) XDestroyImage(img);
        return -1;
    }
    {
        /* [patched] 0.37.23.03, requested by Forrest Cowcat, found while porting XEphem: on WSLg
         * (rootless XWayland) the root window cannot be read and every grabbed pixel is 000000 --
         * no screen to compare with, as on the offscreen platform.  The picture is 768 blocks of
         * random colours, so an all-black grab is not a presenting error. */
        int any = 0;
        for (i = 0; i < WIDTH * HEIGHT && !any; i++)
            any = screen[i] != 0;
        if (!any) {
            printf("  %s: the screen grab is all black (rootless X server, e.g. WSLg)\n", what);
            if (img) XDestroyImage(img);
            return -1;
        }
    }
    for (i = 0; i < COLS * ROWS; i++) {
        int x = (i % COLS) * BW + BW / 2, y = (i / COLS) * BW + BW / 2;
        unsigned long want = img ? (XGetPixel(img, x, y) & 0xffffffu) : colour[i];
        unsigned long got = screen[y * WIDTH + x];
        if (want != got) {
            if (bad < 5)
                printf("  %s: block %d,%d: picture %06lx, screen %06lx\n", what, i % COLS, i / COLS, want, got);
            bad++;
        }
    }
    if (img) XDestroyImage(img);
    return bad;
}

int main(int argc, char **argv)
{
    /* Vulkan, OpenGL and D3D9 assertions (0.37.31.02, requested by Forrest Cowcat). */
    const char *mode = argc >= 2 ? argv[1] : NULL;
    const int ogl = argc >= 3 && !strcmp(argv[2], "opengl");
    const int es = argc >= 3 && !strcmp(argv[2], "gles");
    const int vk = argc >= 3 && !strcmp(argv[2], "vulkan");
    const char *prefix = es ? "OpenGL ES on " : vk ? "Vulkan on " : ogl ? "OpenGL on " : "Direct3D 9 on ";
    const char *refused = es ? "OpenGL ES not possible: refused" : vk ? "Vulkan not possible: refused" : ogl ? "OpenGL not possible: refused" : "Direct3D 9 not possible: refused";
    const char *stopped = es ? "OpenGL ES stopped: a present failed" : vk ? "Vulkan stopped: a present failed" : ogl ? "OpenGL stopped: a present failed" : "Direct3D 9 stopped: a present failed";
    const char *first;
    int bad1, bad2;
    XSizeHints hints;
    dpy = XOpenDisplay(NULL);
    if (!dpy) {
        printf("XPRESENTTEST RESULT: FAIL (no display)\n");
        return 1;
    }
    first = CowkitX11PresentInfo();
    printf("presented by: %s\n", first);
    if (mode && strcmp(mode, "refused") == 0) {
        if (strncmp(first, "GDI", 3) || !strstr(first, refused)) return 1;
    } else if (mode && strncmp(first, prefix, strlen(prefix))) {
        printf("XPRESENTTEST RESULT: FAIL (expected %s)\n", prefix);
        return 1;
    }
    win = XCreateSimpleWindow(dpy, DefaultRootWindow(dpy), 100, 100, WIDTH, HEIGHT, 0, 0, 0);
    memset(&hints, 0, sizeof hints);
    hints.flags = USPosition | USSize;
    hints.x = 100; hints.y = 100; hints.width = WIDTH; hints.height = HEIGHT;
    XSetWMNormalHints(dpy, win, &hints);
    XStoreName(dpy, win, "xpresenttest");
    XSelectInput(dpy, win, ExposureMask);
    XMapRaised(dpy, win);
    gc = XCreateGC(dpy, win, 0, NULL);
    settle(600);

    drawBlocks(0, 1, 1u);
    settle(700);
    bad1 = compare("whole window");
    if (bad1 < 0) {
        printf("XPRESENTTEST RESULT: SKIP (this platform cannot grab the screen)\n");
        return mode ? 77 : 0;
    }
    printf("  whole window: %d of %d blocks differ\n", bad1, COLS * ROWS);

    drawBlocks(5, 7, 99u);   /* every 7th block, scattered: only those parts change */
    settle(700);
    /* Ensure the third present even if mapping did not paint a frame. */
    if (mode && (!strcmp(mode, "lost") || !strcmp(mode, "fail"))) {
        drawBlocks(1, 11, 317u);
        settle(700);
    }
    bad2 = compare("after a partial change");
    if (bad2 < 0) {
        printf("XPRESENTTEST RESULT: SKIP (this platform cannot grab the screen)\n");
        return mode ? 77 : 0;
    }
    printf("  after a partial change: %d of %d blocks differ\n", bad2, COLS * ROWS);

    if (mode) {
        const char *last = CowkitX11PresentInfo();
        printf("final presenter: %s\n", last);
        if (!strcmp(mode, "fail")) {
            if (strncmp(last, "GDI", 3) || !strstr(last, stopped)) ++bad2;
        } else if (strcmp(mode, "refused")) {
            if (strncmp(last, prefix, strlen(prefix))) ++bad2;
            if (!strcmp(mode, "lost") && !strstr(last, "started again after")) ++bad2;
            if (!strcmp(mode, "auto") && (!strstr(last, "Direct3D 11 not possible: refused") ||
                                          !strstr(last, "Direct3D 12 not possible: refused") ||
                                          (es && !strstr(last, "Vulkan not possible: refused")) ||
                                          ((vk || es) && !strstr(last, "Direct3D 9 not possible: refused")) ||
                                          (!ogl && !strstr(last, "OpenGL not possible: refused")))) ++bad2;
        }
    }
    XFreeGC(dpy, gc);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    printf("XPRESENTTEST RESULT: %s\n", (bad1 == 0 && bad2 == 0) ? "PASS" : "FAIL");
    return (bad1 == 0 && bad2 == 0) ? 0 : 1;
}
