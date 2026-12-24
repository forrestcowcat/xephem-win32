/*
 * C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * Based on XEphem 4.3.0, Copyright (c) 1990-2025 Elwood Charles Downey, MIT License.
 * Third-party libraries in this tree (libjpeg, libpng, zlib, the AIPS WCS code in libip,
 * liblilxml) keep their own licenses.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 */
/* mainwin_shim.c: LD_PRELOAD for tests/mainwin_oracle.py (50): time() stands still at
 * $VIEW_SHOTS_EPOCH, and what XtSetValues puts on widgets is written to $FIELDLOG.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <X11/Intrinsic.h>
#include <X11/StringDefs.h>
time_t time(time_t *t) { static time_t v = -1; if (v < 0) v = (time_t)atoll(getenv("VIEW_SHOTS_EPOCH")); if (t) *t = v; return v; }
static FILE *lf;
static FILE *logf_(void) { if (!lf) { const char *p = getenv("FIELDLOG"); lf = fopen(p ? p : "/dev/null", "w"); setvbuf(lf, NULL, _IOLBF, 0);} return lf; }
static void wname(Widget w, char *buf, size_t n) {
    Widget p = XtParent(w); int idx = 0, cnt = 0;
    if (p && XtIsComposite(p)) {
        WidgetList kids; Cardinal nk; Arg a[2];
        XtSetArg(a[0], (char *)"children", &kids); XtSetArg(a[1], (char *)"numChildren", &nk); XtGetValues(p, a, 2);
        for (Cardinal i = 0; i < nk; i++) if (!strcmp(XtName(kids[i]), XtName(w))) { if (kids[i] == w) idx = cnt; cnt++; }
    }
    if (cnt > 1) snprintf(buf, n, "%s/%s#%d", p ? XtName(p) : "", XtName(w), idx);
    else snprintf(buf, n, "%s/%s", p ? XtName(p) : "", XtName(w));
}
void XtSetValues(Widget w, ArgList args, Cardinal n) {
    static void (*real)(Widget, ArgList, Cardinal);
    static Boolean (*ltor)(void *, char *, char **);
    if (!real) { real = dlsym(RTLD_NEXT, "XtSetValues"); ltor = dlsym(RTLD_DEFAULT, "XmStringGetLtoR"); }
    char nm[256]; int named = 0;
    for (Cardinal i = 0; i < n; i++) {
        const char *r = args[i].name;
        if (!strcmp(r, "labelString") || !strcmp(r, "labelPixmap") || !strcmp(r, "userData") ||
            !strcmp(r, "foreground") || !strcmp(r, "background") || !strcmp(r, "sensitive")) {
            if (!named) { wname(w, nm, sizeof nm); named = 1; }
            if (!strcmp(r, "labelString")) {
                char *s = NULL;
                if (ltor && ltor((void *)args[i].value, "", &s) && s) {
                    fprintf(logf_(), "%s\tlabel\t", nm);
                    for (char *c = s; *c; c++) fputs(*c == '\n' ? "\\n" : (char[]){*c, 0}, logf_());
                    fputc('\n', logf_()); XtFree(s);
                } else fprintf(logf_(), "%s\tlabel\t?\n", nm);
            } else fprintf(logf_(), "%s\t%s\t%ld\n", nm, r, (long)args[i].value);
        }
    }
    real(w, args, n);
}
Pixmap XCreatePixmapFromBitmapData(Display *d, Drawable dr, char *data, unsigned int w, unsigned int h,
                                   unsigned long fg, unsigned long bg, unsigned int depth) {
    static Pixmap (*real)(Display *, Drawable, char *, unsigned, unsigned, unsigned long, unsigned long, unsigned);
    if (!real) real = dlsym(RTLD_NEXT, "XCreatePixmapFromBitmapData");
    Pixmap p = real(d, dr, data, w, h, fg, bg, depth);
    fprintf(logf_(), "!pixmap\t%lu\t%u\t%lu\t%lu\t", (unsigned long)p, w, fg, bg);
    for (unsigned i = 0; i < ((w + 7) / 8) * h; i++) fprintf(logf_(), "%02x", (unsigned char)data[i]);
    fputc('\n', logf_());
    return p;
}
