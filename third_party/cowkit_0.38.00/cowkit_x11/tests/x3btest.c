/*
 * x3btest -- tier 3b test for the Consed 29 Motif builds: checks cowkit_x11 (libX11 with no X
 * server, on Qt 6) call by call -- atoms, properties, the window tree, Expose, clipping by
 * children, GC functions (GXxor twice puts back every pixel), pixmaps, images, fonts and text,
 * colours, selections, XSendEvent, stipples, clip rectangles, the keyboard mapping. Draws into
 * windows and reads the pixels back with XGetImage. Prints each check and
 * "X3BTEST RESULT: PASS" or FAIL; exits by itself.
 *
 *   x3btest
 *
 * Tier 3b portions Copyright (c) 2026 Forrest Cowcat
 * Written for the Consed 29 Motif builds (tier 3b, M1), requested by Forrest Cowcat.
 * Third-party libraries: libX11 from X.Org (MIT/X11 licence, its COPYING in the libX11 tree given as
 * COWKIT_X11_LIBX11_DIR). Part of CowKit since 0.37.4 (cowkit_x11/tests; MIT, see CowKit's LICENSE).
 *
 * In memory of John Ioannidis, who first tried to bring Consed to Windows.
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "cowkit_x11.h"

#if defined(__MINGW32__) && defined(__GNUC__)
/* [patched] CowKit 0.37.40.00, requested by Forrest Cowcat ("警告没必要留着"): MinGW-w64's <stdlib.h> does not declare
   _putenv_s in this file's build (the X libraries' defines are on), and C then takes it as an undeclared function */
int __cdecl _putenv_s(const char *name, const char *value);
#endif

static int failures = 0;

static void check(int ok, const char *what)
{
    printf("  %-56s %s\n", what, ok ? "ok" : "FAILED");
    if (!ok)
        failures++;
}

static Display *dpy;
static unsigned long black, white;

/* (CowKit 0.37.5) CowkitX11SetTestHook's check: counts its calls, keeps the display it was given */
static int hookCalls = 0;
static void *hookDisplay = NULL;
static void testHook(void *display, void *closure)
{
    hookDisplay = display;
    ++*(int *)closure;
}

/* take every queued event; count the Expose events for a window and remember their area */
static int drainExposes(Window w, XRectangle *last)
{
    int n = 0;
    XEvent ev;
    XSync(dpy, False);
    while (XPending(dpy)) {
        XNextEvent(dpy, &ev);
        if (ev.type == Expose && ev.xexpose.window == w) {
            n++;
            if (last) {
                last->x = (short)ev.xexpose.x;
                last->y = (short)ev.xexpose.y;
                last->width = (unsigned short)ev.xexpose.width;
                last->height = (unsigned short)ev.xexpose.height;
            }
        }
    }
    return n;
}

static unsigned long pixelAt(Drawable d, int x, int y)
{
    XImage *img = XGetImage(dpy, d, x, y, 1, 1, AllPlanes, ZPixmap);
    unsigned long p;
    if (!img)
        return 0xdeadbeef;
    p = XGetPixel(img, 0, 0);
    XDestroyImage(img);
    return p;
}

/* does any pixel of the rectangle have the given value? */
static int anyPixel(Drawable d, int x, int y, int w, int h, unsigned long value)
{
    XImage *img = XGetImage(dpy, d, x, y, (unsigned)w, (unsigned)h, AllPlanes, ZPixmap);
    int i, j, found = 0;
    if (!img)
        return 0;
    for (j = 0; j < h && !found; j++)
        for (i = 0; i < w && !found; i++)
            if (XGetPixel(img, i, j) == value)
                found = 1;
    XDestroyImage(img);
    return found;
}

static int sameImages(XImage *a, XImage *b)
{
    int i, j;
    if (!a || !b || a->width != b->width || a->height != b->height)
        return 0;
    for (j = 0; j < a->height; j++)
        for (i = 0; i < a->width; i++)
            if (XGetPixel(a, i, j) != XGetPixel(b, i, j))
                return 0;
    return 1;
}

int main(void)
{
    int screen;
    Window root, top, child, r, p, *kids = NULL, c;
    unsigned int nkids = 0, w, h, bw, depth;
    int x, y;
    GC gc;
    XEvent ev;
    XRectangle area;
    Atom foo, type;
    int format;
    unsigned long nitems, after;
    unsigned char *data = NULL;
    long values[4] = { 1, 2, 3, 4 };
    XFontStruct *fs;
    char **names;
    int nnames;
    XColor sdef, edef;
    Pixmap pm, stip;
    XImage *img, *before, *afterImg;
    KeyCode kc;
    char buf[8];
    KeySym ks;

    setvbuf(stdout, NULL, _IONBF, 0);
    printf("x3btest (Consed 29 Motif, tier 3b: cowkit_x11), %d-bit\n", (int)(sizeof(void *) * 8));
    dpy = XOpenDisplay(NULL);
    check(dpy != NULL, "XOpenDisplay");
    if (!dpy) {
        printf("X3BTEST RESULT: FAIL\n");
        return 1;
    }
    printf("server: %s, release %d\n", ServerVendor(dpy), VendorRelease(dpy));
    screen = DefaultScreen(dpy);
    root = RootWindow(dpy, screen);
    black = BlackPixel(dpy, screen);
    white = WhitePixel(dpy, screen);
    check(DefaultDepth(dpy, screen) == 24 && DefaultVisual(dpy, screen)->red_mask == 0xff0000, "24-bit TrueColor visual");

    /* ---- atoms */
    foo = XInternAtom(dpy, "COWKIT_TEST_ATOM", False);
    check(foo != None && foo == XInternAtom(dpy, "COWKIT_TEST_ATOM", True), "XInternAtom: same atom twice");
    check(XInternAtom(dpy, "COWKIT_NO_SUCH_ATOM", True) == None, "XInternAtom only_if_exists: None");
    {
        char *n = XGetAtomName(dpy, XA_WM_NAME);
        check(n && strcmp(n, "WM_NAME") == 0, "XGetAtomName(XA_WM_NAME) = WM_NAME");
        XFree(n);
    }

    /* ---- windows */
    top = XCreateSimpleWindow(dpy, root, 10, 10, 200, 150, 0, black, white);
    child = XCreateSimpleWindow(dpy, top, 20, 30, 50, 40, 2, black, white);
    XSelectInput(dpy, top, ExposureMask | PropertyChangeMask | StructureNotifyMask | SubstructureNotifyMask);
    XSelectInput(dpy, child, ExposureMask);
    XStoreName(dpy, top, "x3btest");
    check(XQueryTree(dpy, top, &r, &p, &kids, &nkids) && nkids == 1 && kids[0] == child && p == root,
          "XQueryTree: one child, parent is the root");
    if (kids)
        XFree(kids);
    check(XGetGeometry(dpy, child, &r, &x, &y, &w, &h, &bw, &depth) && x == 20 && y == 30 && w == 50 && h == 40 &&
          bw == 2 && depth == 24, "XGetGeometry of the child");
    XMapWindow(dpy, child);
    XMapWindow(dpy, top);
    XSync(dpy, False);
    {
        int topExposed = 0, childExposed = 0, mapped = 0;
        while (XPending(dpy)) {
            XNextEvent(dpy, &ev);
            if (ev.type == Expose && ev.xexpose.window == top) topExposed++;
            if (ev.type == Expose && ev.xexpose.window == child) childExposed++;
            if (ev.type == MapNotify && ev.xmap.window == top) mapped++;
        }
        check(mapped >= 1, "MapNotify for the top-level window");
        check(topExposed == 1 && childExposed == 1, "Expose for the window and its child");
    }
    XTranslateCoordinates(dpy, child, top, 5, 5, &x, &y, &c);
    check(x == 27 && y == 37, "XTranslateCoordinates child -> parent (border counted)");
    XTranslateCoordinates(dpy, top, top, 30, 40, &x, &y, &c);
    check(c == child, "XTranslateCoordinates: the child under a point");

    /* ---- properties */
    XChangeProperty(dpy, top, foo, XA_INTEGER, 32, PropModeReplace, (unsigned char *)values, 2);
    XChangeProperty(dpy, top, foo, XA_INTEGER, 32, PropModeAppend, (unsigned char *)(values + 2), 2);
    check(XGetWindowProperty(dpy, top, foo, 1, 2, False, XA_INTEGER, &type, &format, &nitems, &after, &data) == Success &&
          type == XA_INTEGER && format == 32 && nitems == 2 && after == 4 && ((long *)data)[0] == 2 && ((long *)data)[1] == 3,
          "XGetWindowProperty: 32-bit, offset 1 length 2");
    if (data) XFree(data);
    data = NULL;
    check(XGetWindowProperty(dpy, top, foo, 0, 10, True, XA_STRING, &type, &format, &nitems, &after, &data) == Success &&
          type == XA_INTEGER && nitems == 0 && after == 16, "XGetWindowProperty: wrong type gives the type, no data");
    if (data) XFree(data);
    data = NULL;
    XGetWindowProperty(dpy, top, foo, 0, 10, True, AnyPropertyType, &type, &format, &nitems, &after, &data);
    if (data) XFree(data);
    data = NULL;
    check(XGetWindowProperty(dpy, top, foo, 0, 10, False, AnyPropertyType, &type, &format, &nitems, &after, &data) == Success &&
          type == None, "XGetWindowProperty delete: the property is gone");
    {
        int notifies = 0;
        XSync(dpy, False);
        while (XPending(dpy)) {
            XNextEvent(dpy, &ev);
            if (ev.type == PropertyNotify && ev.xproperty.atom == foo) notifies++;
        }
        check(notifies == 3, "PropertyNotify: two changes and a delete");
    }

    /* ---- drawing, clipped by the child */
    gc = XCreateGC(dpy, top, 0, NULL);
    XSetForeground(dpy, gc, black);
    XFillRectangle(dpy, top, gc, 0, 0, 200, 150);
    check(pixelAt(top, 5, 5) == black, "XFillRectangle on the window");
    check(pixelAt(child, 10, 10) == white, "ClipByChildren: the child's inside untouched");
    XSetSubwindowMode(dpy, gc, IncludeInferiors);
    XSetForeground(dpy, gc, 0x00ff00);
    XFillRectangle(dpy, top, gc, 0, 0, 200, 150);
    check(pixelAt(child, 10, 10) == 0x00ff00, "IncludeInferiors: drawn over the child");
    XSetSubwindowMode(dpy, gc, ClipByChildren);

    /* GXxor twice gives back every pixel */
    XSetForeground(dpy, gc, white);
    XFillRectangle(dpy, top, gc, 0, 0, 200, 150);
    XSetForeground(dpy, gc, black);
    XDrawLine(dpy, top, gc, 0, 0, 199, 149);
    XDrawString(dpy, top, gc, 100, 20, "xor", 3);
    before = XGetImage(dpy, top, 0, 0, 200, 150, AllPlanes, ZPixmap);
    XSetFunction(dpy, gc, GXxor);
    XSetForeground(dpy, gc, 0x123456);
    XDrawLine(dpy, top, gc, 0, 149, 199, 0);
    XFillRectangle(dpy, top, gc, 5, 5, 60, 30);
    afterImg = XGetImage(dpy, top, 0, 0, 200, 150, AllPlanes, ZPixmap);
    check(!sameImages(before, afterImg), "GXxor once changes the window");
    if (afterImg) XDestroyImage(afterImg);
    XDrawLine(dpy, top, gc, 0, 149, 199, 0);
    XFillRectangle(dpy, top, gc, 5, 5, 60, 30);
    afterImg = XGetImage(dpy, top, 0, 0, 200, 150, AllPlanes, ZPixmap);
    check(sameImages(before, afterImg), "GXxor twice: every pixel back as it was");
    if (before) XDestroyImage(before);
    if (afterImg) XDestroyImage(afterImg);
    XSetFunction(dpy, gc, GXcopy);

    /* X's rectangle sizes: XFillRectangle w x h, XDrawRectangle w+1 x h+1 */
    XSetForeground(dpy, gc, white);
    XFillRectangle(dpy, top, gc, 0, 0, 200, 150);
    XSetForeground(dpy, gc, black);
    XFillRectangle(dpy, top, gc, 100, 100, 10, 10);
    check(pixelAt(top, 109, 109) == black && pixelAt(top, 110, 110) == white, "XFillRectangle covers width x height");
    XSetForeground(dpy, gc, white);
    XFillRectangle(dpy, top, gc, 100, 100, 20, 20);
    XSetForeground(dpy, gc, black);
    XDrawRectangle(dpy, top, gc, 100, 100, 10, 10);
    check(pixelAt(top, 110, 110) == black && pixelAt(top, 105, 105) == white && pixelAt(top, 111, 111) == white,
          "XDrawRectangle outlines width+1 x height+1");

    /* clip rectangles */
    {
        XRectangle cr = { 0, 0, 10, 10 };
        XSetForeground(dpy, gc, white);
        XFillRectangle(dpy, top, gc, 0, 0, 200, 150);
        XSetClipRectangles(dpy, gc, 150, 100, &cr, 1, Unsorted);
        XSetForeground(dpy, gc, black);
        XFillRectangle(dpy, top, gc, 140, 90, 40, 40);
        check(pixelAt(top, 155, 105) == black && pixelAt(top, 145, 95) == white && pixelAt(top, 165, 115) == white,
              "XSetClipRectangles limits drawing");
        XSetClipMask(dpy, gc, None);
    }

    /* ---- pixmaps and images */
    pm = XCreatePixmap(dpy, top, 30, 20, 24);
    XSetForeground(dpy, gc, 0xff0000);
    XFillRectangle(dpy, pm, gc, 0, 0, 30, 20);
    XSetForeground(dpy, gc, 0x0000ff);
    XDrawPoint(dpy, pm, gc, 3, 4);
    check(pixelAt(pm, 3, 4) == 0x0000ff && pixelAt(pm, 10, 10) == 0xff0000, "drawing on a pixmap");
    XCopyArea(dpy, pm, top, gc, 0, 0, 30, 20, 150, 10);
    check(pixelAt(top, 153, 14) == 0x0000ff && pixelAt(top, 160, 20) == 0xff0000, "XCopyArea pixmap -> window");
    {
        int noExpose = 0;
        XSync(dpy, False);
        while (XPending(dpy)) {
            XNextEvent(dpy, &ev);
            if (ev.type == NoExpose) noExpose++;
        }
        check(noExpose == 1, "NoExpose after XCopyArea (graphics_exposures)");
    }
    img = XGetImage(dpy, pm, 0, 0, 30, 20, AllPlanes, ZPixmap);
    if (img) {
        XPutPixel(img, 7, 8, 0x00ff00);
        XPutImage(dpy, pm, gc, img, 0, 0, 0, 0, 30, 20);
        XDestroyImage(img);
    }
    check(pixelAt(pm, 7, 8) == 0x00ff00 && pixelAt(pm, 3, 4) == 0x0000ff, "XGetImage / XPutImage round trip");
    XFreePixmap(dpy, pm);

    /* a stipple: FillStippled draws the foreground where the stipple is 1 only */
    {
        static char bits[] = { 0x01 };   /* 2x1: 1 0 */
        stip = XCreateBitmapFromData(dpy, top, bits, 2, 1);
        XSetForeground(dpy, gc, white);
        XFillRectangle(dpy, top, gc, 0, 0, 200, 150);
        XSetStipple(dpy, gc, stip);
        XSetTSOrigin(dpy, gc, 0, 0);
        XSetFillStyle(dpy, gc, FillStippled);
        XSetForeground(dpy, gc, black);
        XFillRectangle(dpy, top, gc, 10, 120, 10, 4);
        check(pixelAt(top, 10, 120) == black && pixelAt(top, 11, 120) == white, "FillStippled: foreground on 1, nothing on 0");
        XSetFillStyle(dpy, gc, FillSolid);
        XFreePixmap(dpy, stip);
    }

    /* ---- fonts and text */
    fs = XLoadQueryFont(dpy, "9x15");
    check(fs && fs->max_bounds.width == 9 && fs->ascent + fs->descent == 15, "XLoadQueryFont(\"9x15\"): 9 wide, 15 high");
    if (fs) {
        check(XTextWidth(fs, "abc", 3) == 27, "XTextWidth(9x15, \"abc\") = 27");
        XSetFont(dpy, gc, fs->fid);
        XSetForeground(dpy, gc, white);
        XFillRectangle(dpy, top, gc, 0, 0, 200, 150);
        XSetForeground(dpy, gc, black);
        XDrawString(dpy, top, gc, 20, 80, "M", 1);
        check(anyPixel(top, 20, 80 - fs->ascent, 9, 15, black), "XDrawString: ink inside the character cell");
        check(!anyPixel(top, 30, 60, 30, 30, black) && !anyPixel(top, 0, 60, 19, 30, black),
              "XDrawString: no ink outside it");
        XSetBackground(dpy, gc, 0x0000ff);
        XDrawImageString(dpy, top, gc, 120, 80, " ", 1);   /* clear of the child */
        check(pixelAt(top, 124, 80 - fs->ascent) == 0x0000ff && pixelAt(top, 124, 80 + fs->descent - 1) == 0x0000ff &&
              pixelAt(top, 124, 80 - fs->ascent - 1) == white,
              "XDrawImageString fills the cell with the background");
        XFreeFont(dpy, fs);
    }
    fs = XLoadQueryFont(dpy, "-misc-fixed-bold-r-normal--13-100-100-100-c-70-iso8859-1");
    check(fs && fs->max_bounds.width == 7 && fs->ascent + fs->descent == 13, "Consed's 7x13 bold XLFD (100 dpi) -> 7x13B");
    if (fs) XFreeFont(dpy, fs);
    fs = XLoadQueryFont(dpy, "fixed");
    check(fs && fs->max_bounds.width == 6 && fs->ascent + fs->descent == 13, "\"fixed\" is 6x13");
    if (fs) XFreeFont(dpy, fs);
    check(XLoadQueryFont(dpy, "-adobe-nosuchfont-*") == NULL, "an unknown font: NULL");
    names = XListFonts(dpy, "-misc-fixed-*", 100, &nnames);
    check(names && nnames >= 6, "XListFonts(\"-misc-fixed-*\") lists the fonts");
    if (names) XFreeFontNames(names);

    /* [patched] qt3b_m5_01 (requested by Forrest Cowcat): Consed's GuiApp::getFonts reads the
       names by walking list[0] past each NUL, as libX11 lays them out in one block; then it
       takes the biggest one whose 7th '-' field (pixel size) is <= consed.smallFontSize (10). */
    names = XListFonts(dpy, "-misc-fixed-*-r-*--*-*-*-*-*-*-iso8859-*", 500, &nnames);
    {
        int contiguous = names != NULL && nnames > 0;
        int i, best = -1, bestSize = -1;
        const char* walk = names ? names[0] : NULL;
        char bestName[256] = "";
        for (i = 0; contiguous && i < nnames; ++i) {
            if (names[i] != walk) contiguous = 0;
            else {
                const char* q = walk;
                int dashes = 0, size = 0;
                while (*q && dashes < 7) if (*q++ == '-') ++dashes;
                while (*q >= '0' && *q <= '9') size = size * 10 + (*q++ - '0');
                if (size <= 10 && size > bestSize) { bestSize = size; best = i;
                    snprintf(bestName, sizeof bestName, "%s", walk); }   /* [patched] CowKit 0.37.4, requested by Forrest Cowcat: snprintf (MSVC C4996: was strncpy) */
                walk += strlen(walk) + 1;
            }
        }
        check(contiguous, "XListFonts: names one after another in one block (as libX11)");
        check(best >= 0, "Consed's small-font pattern: a font of size <= 10");
        if (best >= 0) {
            XFontStruct* small = XLoadQueryFont(dpy, bestName);
            check(small != NULL, "XLoadQueryFont of that name");
            if (small) XFreeFont(dpy, small);
        }
    }
    if (names) XFreeFontNames(names);

    /* ---- colours */
    check(XAllocNamedColor(dpy, DefaultColormap(dpy, screen), "navy blue", &sdef, &edef) && sdef.pixel == 0x000080,
          "XAllocNamedColor(\"navy blue\") = 0x000080");
    check(XParseColor(dpy, DefaultColormap(dpy, screen), "#f00", &edef) && edef.red == 0xf000 && edef.green == 0,
          "XParseColor(\"#f00\")");
    check(XParseColor(dpy, DefaultColormap(dpy, screen), "rgb:ff/80/0", &edef) && edef.red == 0xffff &&
          edef.green == 0x8080 && edef.blue == 0, "XParseColor(\"rgb:ff/80/0\")");
    sdef.red = 0x1234; sdef.green = 0x5678; sdef.blue = 0x9abc;
    check(XAllocColor(dpy, DefaultColormap(dpy, screen), &sdef) && sdef.pixel == 0x12569a, "XAllocColor: TrueColor pixel");

    /* ---- Expose from XClearArea and from unmapping the child */
    drainExposes(top, NULL);
    XClearArea(dpy, top, 10, 10, 20, 20, True);
    check(drainExposes(top, &area) == 1 && area.x == 10 && area.width == 20, "XClearArea(exposures): Expose");
    XUnmapWindow(dpy, child);
    check(drainExposes(top, &area) == 1 && area.x == 20 && area.y == 30 && area.width == 54 && area.height == 44,
          "XUnmapWindow: Expose for the area under the child");

    /* ---- selections */
    {
        Atom sel = XInternAtom(dpy, "COWKIT_TEST_SELECTION", False);
        int requests = 0;
        XSetSelectionOwner(dpy, sel, top, CurrentTime);
        check(XGetSelectionOwner(dpy, sel) == top, "XSetSelectionOwner / XGetSelectionOwner");
        XConvertSelection(dpy, sel, XA_STRING, foo, top, CurrentTime);
        XSync(dpy, False);
        while (XPending(dpy)) {
            XNextEvent(dpy, &ev);
            if (ev.type == SelectionRequest && ev.xselectionrequest.owner == top && ev.xselectionrequest.target == XA_STRING)
                requests++;
        }
        check(requests == 1, "XConvertSelection: SelectionRequest to the owner");
    }

    /* ---- XSendEvent */
    {
        XEvent cm;
        int got = 0;
        memset(&cm, 0, sizeof cm);
        cm.xclient.type = ClientMessage;
        cm.xclient.window = top;
        cm.xclient.message_type = foo;
        cm.xclient.format = 32;
        cm.xclient.data.l[0] = 42;
        XSendEvent(dpy, top, False, 0, &cm);
        XSync(dpy, False);
        while (XPending(dpy)) {
            XNextEvent(dpy, &ev);
            if (ev.type == ClientMessage && ev.xclient.data.l[0] == 42 && ev.xclient.send_event)
                got++;
        }
        check(got == 1, "XSendEvent: ClientMessage arrives, send_event set");
    }

    /* ---- the keyboard mapping, as XLookupString sees it */
    kc = XKeysymToKeycode(dpy, XK_a);
    check(kc >= 8, "XKeysymToKeycode(XK_a)");
    memset(&ev, 0, sizeof ev);
    ev.xkey.type = KeyPress;
    ev.xkey.display = dpy;
    ev.xkey.window = top;
    ev.xkey.keycode = kc;
    ev.xkey.state = ShiftMask;
    buf[0] = 0;
    check(XLookupString(&ev.xkey, buf, sizeof buf, &ks, NULL) == 1 && buf[0] == 'A' && ks == XK_A,
          "XLookupString: Shift + a = \"A\"");
    ev.xkey.keycode = XKeysymToKeycode(dpy, XK_1);
    check(XLookupString(&ev.xkey, buf, sizeof buf, &ks, NULL) == 1 && buf[0] == '!', "XLookupString: Shift + 1 = \"!\"");
    ev.xkey.keycode = kc;
    ev.xkey.state = ControlMask;
    check(XLookupString(&ev.xkey, buf, sizeof buf, &ks, NULL) == 1 && buf[0] == 1, "XLookupString: Ctrl + a = ^A");
    ev.xkey.keycode = XKeysymToKeycode(dpy, XK_Return);
    ev.xkey.state = 0;
    check(XLookupString(&ev.xkey, buf, sizeof buf, &ks, NULL) == 1 && ks == XK_Return && buf[0] == '\r',
          "XLookupString: Return");

    /* ---- destroy: DestroyNotify for the child through SubstructureNotify */
    {
        int destroyed = 0;
        XDestroyWindow(dpy, child);
        XSync(dpy, False);
        while (XPending(dpy)) {
            XNextEvent(dpy, &ev);
            if (ev.type == DestroyNotify && ev.xdestroywindow.window == child) destroyed++;
        }
        check(destroyed == 1, "XDestroyWindow: DestroyNotify to the parent");
    }

    /* (CowKit 0.37.5, requested by Forrest Cowcat) the test hook a program's test driver uses
       (the Consed Motif tree's consed_autotest): called from the wait, with the display; none
       after it is taken away */
    {
        int callsBefore;   /* (0.37.6: was "before", which hid main's own -- MSVC C4456) */
        time_t t0 = time(NULL);
        CowkitX11SetTestHook(testHook, &hookCalls, 50);
        /* the wait may return early (something came in): wait again, as Xt does, for up to 3 s */
        while (hookCalls < 3 && time(NULL) - t0 < 3)
            CowkitX11WaitForEvents(20);
        CowkitX11SetTestHook(NULL, NULL, 0);
        check(hookCalls >= 2 && hookDisplay == (void *)dpy,
              "CowkitX11SetTestHook: called from the wait, with the display");
        callsBefore = hookCalls;
        CowkitX11WaitForEvents(100);
        check(hookCalls == callsBefore, "CowkitX11SetTestHook(NULL): no more calls");
    }

    /* [patched] 0.37.10, requested by Forrest Cowcat: the saved choice of how windows are presented
       (CowkitX11SetSavedPresenter / CowkitX11SavedPresenter), in an ini file of this test's own
       (COWKIT_X11_SETTINGS_INI), never the user's setting */
    {
        const char *ini = "x3btest_settings.ini";
        const char *s;
        remove(ini);
#ifdef _WIN32
        _putenv_s("COWKIT_X11_SETTINGS_INI", ini);
#else
        setenv("COWKIT_X11_SETTINGS_INI", ini, 1);
#endif
        s = CowkitX11SavedPresenter();
        check(s != NULL && s[0] == 0, "CowkitX11SavedPresenter: nothing saved yet = \"\" (automatic)");
        CowkitX11SetSavedPresenter("off");
        s = CowkitX11SavedPresenter();
        check(s != NULL && strcmp(s, "off") == 0, "CowkitX11SetSavedPresenter(\"off\"): read back");
        CowkitX11SetSavedPresenter("");
        s = CowkitX11SavedPresenter();
        check(s != NULL && s[0] == 0 && CowkitX11PresenterKeys() != NULL, "CowkitX11SetSavedPresenter(\"\"): automatic again; CowkitX11PresenterKeys");
        printf("  (this build's APIs: \"%s\")\n", CowkitX11PresenterKeys());
        remove(ini);
    }

    XFreeGC(dpy, gc);
    XDestroyWindow(dpy, top);
    XCloseDisplay(dpy);
    printf("X3BTEST RESULT: %s (%d failed)\n", failures ? "FAIL" : "PASS", failures);
    return failures ? 1 : 0;
}
