/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * xwidgettest.c -- CowKit 0.37.42.00, requested by Forrest Cowcat: cowkit_x11 with COWKIT_X11_QT_WINDOWS=WIDGET, from Qt's events to
 * the X events they become.  The Qt half is xwidgettest_qt.cpp: it finds the QWidget of the X window, puts it into
 * a frame as CowKit's Android desktop does, and sends mouse, wheel and input method events the way Qt does.
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <stdio.h>
#include <string.h>
#include "cowkit_x11.h"

/* xwidgettest_qt.cpp */
int widgetsFind(void);                      /* number of X top-level QWidgets that are not menus */
void widgetsIntoFrame(void);                /* the first one into a QMdiSubWindow of a QMdiArea */
void widgetsFramePlace(int *x, int *y);     /* where its inside is on the screen */
void widgetsMoveFrame(int dx, int dy);
void widgetsDoubleClick(int x, int y);      /* press, release, double-click event, release at x, y inside */
void widgetsClickOutside(void);             /* a press and release on the QMdiArea, beside the frame */
void widgetsWheel(int steps);
void widgetsType(const char *utf8, int backspaces);   /* an input method's commit */
void widgetsKeyTab(void);

static int failed = 0;
int widgetsKeyboard(void);                  /* 0.37.44.00: would a click bring a screen keyboard */

static unsigned long asked;
static int inText = 0;
static int wantsText(unsigned long top) { asked = top; return inText; }

static void check(int ok, const char *what)
{
    printf("  %-66s %s\n", what, ok ? "ok" : "FAIL");
    if (!ok)
        failed++;
}

int main(void)
{
    Display *d = XOpenDisplay(NULL);
    Window w, menu;
    XSetWindowAttributes a;
    XEvent e;
    int x, y, x2, y2, n, rx, ry, presses = 0, releases = 0;
    Window child;
    char typed[64] = "";
    size_t len = 0;

    if (!d) {
        printf("XWIDGETTEST RESULT: FAIL (no display)\n");
        return 1;
    }
    w = XCreateSimpleWindow(d, DefaultRootWindow(d), 40, 50, 300, 200, 0, 0, 0xffffff);
    XSelectInput(d, w, ButtonPressMask | ButtonReleaseMask | KeyPressMask | StructureNotifyMask | ExposureMask);
    XMapWindow(d, w);
    XSync(d, False);
    check(widgetsFind() == 1, "an X top-level window is a QWidget");

    widgetsIntoFrame();
    XSync(d, False);
    widgetsFramePlace(&x, &y);
    XTranslateCoordinates(d, w, DefaultRootWindow(d), 0, 0, &rx, &ry, &child);
    check(rx == x && ry == y, "in a frame: XTranslateCoordinates gives its place on the screen");
    while (XCheckTypedWindowEvent(d, w, ConfigureNotify, &e))
        ;
    widgetsMoveFrame(35, 25);
    XSync(d, False);
    widgetsFramePlace(&x2, &y2);
    n = 0;
    while (XCheckTypedWindowEvent(d, w, ConfigureNotify, &e))
        n++;
    check(x2 == x + 35 && y2 == y + 25, "(the frame moved)");
    check(n > 0 && e.xconfigure.x == x2 && e.xconfigure.y == y2, "the frame moved: ConfigureNotify with the new place");

    XMoveWindow(d, w, x2 - 20, y2 - 10);
    XSync(d, False);
    widgetsFramePlace(&x, &y);
    check(x == x2 - 20 && y == y2 - 10, "XMoveWindow moves the frame so that the inside is there");
    XResizeWindow(d, w, 260, 180);
    XSync(d, False);
    {
        XWindowAttributes at;
        XGetWindowAttributes(d, w, &at);
        check(at.width == 260 && at.height == 180, "XResizeWindow in a frame");
    }

    while (XCheckMaskEvent(d, ButtonPressMask | ButtonReleaseMask, &e))
        ;
    widgetsDoubleClick(12, 34);
    XSync(d, False);
    while (XCheckMaskEvent(d, ButtonPressMask | ButtonReleaseMask, &e)) {
        if (e.type == ButtonPress && e.xbutton.button == 1 && e.xbutton.x == 12 && e.xbutton.y == 34)
            presses++;
        if (e.type == ButtonRelease)
            releases++;
    }
    check(presses == 2 && releases == 2, "a double click is two presses and two releases");

    widgetsWheel(-2);
    XSync(d, False);
    n = 0;
    while (XCheckMaskEvent(d, ButtonPressMask | ButtonReleaseMask, &e))
        if (e.type == ButtonPress && e.xbutton.button == 5)
            n++;
    check(n == 2, "two wheel steps down are button 5 twice");

    /* a menu: override-redirect, the pointer grabbed; a click elsewhere in the program comes to it */
    a.override_redirect = True;
    menu = XCreateWindow(d, DefaultRootWindow(d), x + 10, y + 10, 80, 60, 0, CopyFromParent, InputOutput, CopyFromParent,
                         CWOverrideRedirect, &a);
    XSelectInput(d, menu, ButtonPressMask);
    XMapRaised(d, menu);
    XSync(d, False);
    check(widgetsFind() == 1, "a menu is not one of the windows a desktop takes");
    check(XGrabPointer(d, menu, True, ButtonPressMask | ButtonReleaseMask, GrabModeAsync, GrabModeAsync, None, None,
                       CurrentTime) == GrabSuccess, "XGrabPointer");
    widgetsClickOutside();
    XSync(d, False);
    n = XCheckTypedWindowEvent(d, menu, ButtonPress, &e);
    check(n && (e.xbutton.x < 0 || e.xbutton.x >= 80 || e.xbutton.y < 0 || e.xbutton.y >= 60),
          "a click on another widget, with the pointer grabbed, comes to the menu");
    XUngrabPointer(d, CurrentTime);
    XDestroyWindow(d, menu);
    XSync(d, False);
    while (XCheckMaskEvent(d, ButtonPressMask | ButtonReleaseMask, &e))
        ;
    widgetsClickOutside();
    XSync(d, False);
    check(!XCheckMaskEvent(d, ButtonPressMask, &e), "without the grab it does not");

    /* a screen keyboard */
    XSetInputFocus(d, w, RevertToParent, CurrentTime);
    XSync(d, False);
    widgetsType("aB3_?", 0);
    widgetsType("", 1);
    widgetsType("\xc3\xa9\n", 0);
    widgetsKeyTab();
    XSync(d, False);
    while (XCheckTypedWindowEvent(d, w, KeyPress, &e)) {
        KeySym ks;
        char b[8];
        int k = XLookupString(&e.xkey, b, sizeof(b), &ks, NULL);
        if (ks == XK_BackSpace)
            typed[len++] = '<';
        else if (ks == XK_Return)
            typed[len++] = '|';
        else if (ks == XK_Tab)
            typed[len++] = '>';
        else if (ks == XK_eacute)   /* (its byte depends on the locale's character set) */
            typed[len++] = '\xe9';
        else if (k == 1 && len < sizeof(typed) - 1)
            typed[len++] = b[0];
        typed[len] = '\0';
    }
    check(strcmp(typed, "aB3_?<\xe9|>") == 0, "an input method's text and Backspace, and Tab, are X keys");
    check(!widgetsKeyboard(), "no screen keyboard at a click ...");
    CowkitX11SetWantsText(wantsText);
    check(!widgetsKeyboard(), "... outside a text field ...");
    inText = 1;
    check(widgetsKeyboard() && asked == w, "... in one: yes; the program is asked about this window");
    if (strcmp(typed, "aB3_?<\xe9|>") != 0)
        printf("    got %d: \"%s\"\n", (int)len, typed);

    XDestroyWindow(d, w);
    XSync(d, False);
    check(widgetsFind() == 0, "XDestroyWindow: the QWidget is gone");
    printf("XWIDGETTEST RESULT: %s (%d failed)\n", failed ? "FAIL" : "PASS", failed);
    fflush(stdout);
    return failed ? 1 : 0;
}
