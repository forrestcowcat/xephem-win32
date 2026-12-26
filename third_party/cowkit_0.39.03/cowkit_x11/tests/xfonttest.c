/*
 * xfonttest -- X's fonts on cowkit_x11 against a real X server's, metric by metric and pixel by pixel
 * ([patched] CowKit 0.37.17 (tier 3a-M6), requested by Forrest Cowcat).  Differential, as xdifftest:
 *   - linked with the real libX11 against a real X server (Xvfb with X.Org's misc fonts on its font path,
 *     tests/xdiff_make_reference.sh), it writes tests/xfont_ref/<font>.txt: what XQueryFont gives
 *     (ascent, descent, characters, default character, all_chars_exist, min / max bounds, every
 *     character's metrics) and every character 0 .. 255 drawn with XDrawString, as rows of hex;
 *   - linked with cowkit_x11 (any backend), it compares its own with those files, line by line.
 * Also drawn: the characters 0x7f .. 0x9f (not in these fonts: X draws the default character) and
 * XDrawString16 with byte1 1 (not in the font either).
 *
 *   xfonttest                         compare with the reference folder built in (XFONT_REF_DIR)
 *   xfonttest --ref DIR               another folder
 *   xfonttest --make-reference DIR    write the reference files (real X server only)
 *
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit's LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * Third-party libraries: libX11 from X.Org (MIT/X11 licence). The fonts are X.Org's misc-fixed fonts
 * (public domain; cowkit_x11/fonts/NOTICE.txt).
 * In memory of John Ioannidis, who first tried to bring Consed to Windows.
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(d) _mkdir(d)
#else
#include <sys/stat.h>
#define MAKE_DIR(d) mkdir(d, 0755)
#endif

static const struct { const char *file, *name; } fonts[] = {
    { "fixed", "fixed" },
    { "6x13", "-misc-fixed-medium-r-semicondensed--13-120-75-75-c-60-iso8859-1" },
    { "6x10", "-misc-fixed-medium-r-normal--10-100-75-75-c-60-iso8859-1" },
    { "7x13", "-misc-fixed-medium-r-normal--13-120-75-75-c-70-iso8859-1" },
    { "7x13B", "-misc-fixed-bold-r-normal--13-120-75-75-c-70-iso8859-1" },
    { "8x13", "-misc-fixed-medium-r-normal--13-120-75-75-c-80-iso8859-1" },
    { "9x15", "-misc-fixed-medium-r-normal--15-140-75-75-c-90-iso8859-1" },
    /* [patched] 0.37.23.04, found while porting XEphem: asked for by XEphem's own patterns (its
     * fallback resources), so the reference also says which font a real X server picks for each */
    { "lutRS10", "*-lucidatypewriter*medium*-10-*-iso8859-1" },
    { "lutRS12", "*-lucidatypewriter*medium*-12-*-iso8859-1" },
    { "helvR10", "*-helvetica-medium-r-*-10-*-iso8859-1" },
    { "helvB10", "*-helvetica*bold*-r-*10-*-iso8859-1" },
    { "timR10", "*-times-medium-r-*-10-*-iso8859-1" },
    { "timI14", "*-times-medium-i-*-14-*-iso8859-1" },
    { "symb10", "*-symbol-*-10-*" },
};
#define NFONTS ((int) (sizeof fonts / sizeof fonts[0]))

static Display *dpy;
static int failures = 0, passes = 0;

/* ---- files: MSVC wants fopen_s (no C4996) */
static FILE *openFile(const char *path, const char *mode)
{
#ifdef _MSC_VER
    FILE *f = NULL;
    if (fopen_s(&f, path, mode) != 0)
        return NULL;
    return f;
#else
    return fopen(path, mode);
#endif
}

/* the text, one growing buffer of lines */
typedef struct { char *s; size_t n, cap; } Text;

static void add(Text *t, const char *line)
{
    size_t l = strlen(line);
    if (t->n + l + 2 > t->cap) {
        size_t cap = (t->cap ? t->cap * 2 : 4096) + l;
        char *s = (char *) realloc(t->s, cap);
        if (!s)
            return;
        t->s = s;
        t->cap = cap;
    }
    memcpy(t->s + t->n, line, l);
    t->n += l;
    t->s[t->n++] = '\n';
    t->s[t->n] = 0;
}

static void addCs(Text *t, const char *what, const XCharStruct *c)
{
    char line[128];
    snprintf(line, sizeof line, "%s %d %d %d %d %d", what, c->lbearing, c->rbearing, c->width, c->ascent, c->descent);
    add(t, line);
}

/* what XQueryFont says, and the glyphs drawn */
static int describe(const char *name, Text *t)
{
    XFontStruct *fs = XLoadQueryFont(dpy, name);
    char line[512];
    unsigned c;
    int cellW, cellH, w, h, x, row;
    Pixmap p;
    GC gc;
    XImage *img;
    if (!fs)
        return 0;
    snprintf(line, sizeof line, "ascent %d descent %d chars %u %u bytes1 %u %u default %u all %d direction %d",
             fs->ascent, fs->descent, fs->min_char_or_byte2, fs->max_char_or_byte2, fs->min_byte1, fs->max_byte1,
             fs->default_char, fs->all_chars_exist ? 1 : 0, fs->direction);
    add(t, line);
    addCs(t, "min_bounds", &fs->min_bounds);
    addCs(t, "max_bounds", &fs->max_bounds);
    for (c = fs->min_char_or_byte2; c <= fs->max_char_or_byte2; c++) {
        char what[16];
        snprintf(what, sizeof what, "char %u", c);
        if (fs->per_char)
            addCs(t, what, &fs->per_char[c - fs->min_char_or_byte2]);
        else
            addCs(t, what, &fs->max_bounds);
    }
    snprintf(line, sizeof line, "XTextWidth \"Consed 29\" %d, \"\\177\\200\\237\" %d", XTextWidth(fs, "Consed 29", 9),
             XTextWidth(fs, "\177\200\237", 3));
    add(t, line);
    /* the glyphs: 16 x 16 cells, each character at its cell's origin, + one row for XDrawString16 */
    cellW = fs->max_bounds.width + 2;
    cellH = fs->ascent + fs->descent + 2;
    w = 16 * cellW;
    h = 17 * cellH;
    p = XCreatePixmap(dpy, DefaultRootWindow(dpy), (unsigned) w, (unsigned) h, (unsigned) DefaultDepth(dpy, DefaultScreen(dpy)));
    gc = XCreateGC(dpy, p, 0, NULL);
    XSetForeground(dpy, gc, 0xffffff);
    XFillRectangle(dpy, p, gc, 0, 0, (unsigned) w, (unsigned) h);
    XSetForeground(dpy, gc, 0x000000);
    XSetFont(dpy, gc, fs->fid);
    for (c = 0; c < 256; c++) {
        char ch = (char) c;
        XDrawString(dpy, p, gc, (int) (c % 16) * cellW + 1, (int) (c / 16) * cellH + 1 + fs->ascent, &ch, 1);
    }
    {
        XChar2b s16[4];
        s16[0].byte1 = 0; s16[0].byte2 = 'A';
        s16[1].byte1 = 1; s16[1].byte2 = 'A';   /* not in the font: the default character */
        s16[2].byte1 = 0; s16[2].byte2 = 0xe9;
        s16[3].byte1 = 0; s16[3].byte2 = 0x85;  /* not in the font */
        XDrawString16(dpy, p, gc, 1, 16 * cellH + 1 + fs->ascent, s16, 4);
    }
    XSync(dpy, False);
    img = XGetImage(dpy, p, 0, 0, (unsigned) w, (unsigned) h, AllPlanes, ZPixmap);
    snprintf(line, sizeof line, "image %d x %d", w, h);
    add(t, line);
    for (row = 0; img && row < h; row++) {
        char hex[1024];
        int n = 0;
        for (x = 0; x < w && n + 3 < (int) sizeof hex; x += 4) {
            int nib = 0, k;
            for (k = 0; k < 4; k++)
                if (x + k < w && (XGetPixel(img, x + k, row) & 0xffffff) == 0)
                    nib |= 8 >> k;
            hex[n++] = "0123456789abcdef"[nib];
        }
        hex[n] = 0;
        add(t, hex);
    }
    if (img)
        XDestroyImage(img);
    XFreeGC(dpy, gc);
    XFreePixmap(dpy, p);
    XFreeFont(dpy, fs);
    return 1;
}

static char *readFile(const char *path)
{
    FILE *f = openFile(path, "rb");
    long n;
    char *s;
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    s = (char *) malloc((size_t) n + 1);
    if (s) {
        size_t got = fread(s, 1, (size_t) n, f);
        s[got] = 0;
    }
    fclose(f);
    return s;
}

/* the first line where they differ (1-based), 0: the same */
static int firstDifference(const char *a, const char *b, char *la, char *lb, size_t size)
{
    int line = 1;
    for (;;) {
        const char *ea = strchr(a, '\n'), *eb = strchr(b, '\n');
        size_t na = ea ? (size_t) (ea - a) : strlen(a), nb = eb ? (size_t) (eb - b) : strlen(b);
        if (na && a[na - 1] == '\r')
            na--;
        if (nb && b[nb - 1] == '\r')
            nb--;
        if (na != nb || memcmp(a, b, na) != 0) {
            snprintf(la, size, "%.*s", (int) (na < size - 1 ? na : size - 1), a);
            snprintf(lb, size, "%.*s", (int) (nb < size - 1 ? nb : size - 1), b);
            return line;
        }
        if (!ea || !eb)
            return (!ea && !eb) ? 0 : line + 1;
        a = ea + 1;
        b = eb + 1;
        line++;
    }
}

int main(int argc, char **argv)
{
#ifdef XFONT_REF_DIR
    const char *refDir = XFONT_REF_DIR, *makeDir = NULL;
#else
    const char *refDir = "tests/xfont_ref", *makeDir = NULL;
#endif
    int i;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--ref") == 0 && i + 1 < argc)
            refDir = argv[++i];
        else if (strcmp(argv[i], "--make-reference") == 0 && i + 1 < argc)
            makeDir = argv[++i];
    }
    dpy = XOpenDisplay(NULL);
    if (!dpy) {
        printf("xfonttest: no display\n");
        return 2;
    }
    printf("xfonttest (tier 3a-M6): %s, %s\n", ServerVendor(dpy), makeDir ? "writing the reference" : "comparing with the reference");
    if (makeDir && strstr(ServerVendor(dpy), "CowKit")) {
        printf("xfonttest: the reference comes from a real X server, not from cowkit_x11\n");
        return 2;
    }
    if (makeDir)
        MAKE_DIR(makeDir);
    for (i = 0; i < NFONTS; i++) {
        Text t = { NULL, 0, 0 };
        char path[1024];
        if (!describe(fonts[i].name, &t)) {
            printf("  %-6s FAIL: XLoadQueryFont(\"%s\") found no font%s\n", fonts[i].file, fonts[i].name,
                   makeDir ? " (put X.Org's misc fonts on the X server's font path: xdiff_make_reference.sh)" : "");
            failures++;
            continue;
        }
        if (makeDir) {
            FILE *f;
            snprintf(path, sizeof path, "%s/%s.txt", makeDir, fonts[i].file);
            f = openFile(path, "wb");
            if (f) {
                fwrite(t.s, 1, t.n, f);
                fclose(f);
                printf("  %-6s written\n", fonts[i].file);
            } else {
                printf("  %-6s NOT WRITTEN (%s)\n", fonts[i].file, path);
                failures++;
            }
        } else {
            char *ref, la[200], lb[200];
            int d;
            snprintf(path, sizeof path, "%s/%s.txt", refDir, fonts[i].file);
            ref = readFile(path);
            if (!ref) {
                printf("  %-6s FAIL: no reference (%s)\n", fonts[i].file, path);
                failures++;
            } else if ((d = firstDifference(ref, t.s ? t.s : "", la, lb, sizeof la)) != 0) {
                printf("  %-6s FAIL at line %d\n    X server:   %s\n    cowkit_x11: %s\n", fonts[i].file, d, la, lb);
                failures++;
            } else {
                printf("  %-6s ok\n", fonts[i].file);
                passes++;
            }
            free(ref);
        }
        free(t.s);
    }
    XCloseDisplay(dpy);
    if (makeDir)
        printf("XFONTTEST RESULT: %s (reference written)\n", failures ? "FAIL" : "PASS");
    else
        printf("XFONTTEST RESULT: %s (%d fonts the same as the real X server, %d failed)\n", failures ? "FAIL" : "PASS",
               passes, failures);
    return failures ? 1 : 0;
}
