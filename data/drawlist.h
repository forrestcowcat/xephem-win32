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
/* drawlist.h: a drawing described without any GUI -- what a view used to draw directly with X.
 * [patched] 14, requested by Forrest Cowcat: the planet-with-moons views are split into
 * "describe" (data/, this) and "render" (the GUI: GUI/xephem/drawlist_x.cpp for X and PostScript).
 * A list is played back in order; the renderer gives each colour its own pen (GC).
 */
#ifndef DRAWLIST_H
#define DRAWLIST_H

#include <string>
#include <vector>

#include "astro.h"

/* what can be on the screen to be picked with the mouse */
struct PickObj {
    Obj o;		/* copy from the database, or for a moon just o_name, mag, ra, dec */
    int x, y;		/* where it is drawn */
};
struct PickList {
    std::vector<PickObj> v;
    void reset () { v.clear(); }
    /* the entry closest to [x,y] (|dx|+|dy|) when it is no farther than minr, else NULL.
     * the first one wins a tie, as in the original */
    PickObj *closest (int x, int y, int minr);
};

enum DLKind {
    DL_FILLRECT,	/* x y w h */
    DL_LINE,		/* x y = from, w h = to */
    DL_LINES,		/* pts, mode (0 origin, 1 previous: X's CoordMode values) */
    DL_POINT,		/* x y */
    DL_STAR,		/* x y = top left, w = diameter (XPSDrawStar) */
    DL_STRING,		/* x y = baseline start, text */
    DL_FILLARC,		/* x y w h a1 a2 (64ths of a degree) */
    DL_ARC,		/* x y w h a1 a2 */
    DL_IMAGE,		/* x y w h, img: w*h indices into the view's own colours, -1 = background;
			 * bgidx >= 0: every index whose pixel is the same as this one's is background
			 * too (Saturn: the gif's own background, compared by pixel as in the original) */
    DL_PICK,		/* add {obj, x, y} to pick list number `list` */
    DL_PICKRESET,	/* empty pick list number `list` */
    DL_HOOK,		/* a step only the GUI can do: hook id, d[] */
    /* [patched] 18: the batched calls (one X / PostScript call for many), as the solar system
     * view makes them */
    DL_POINTS,		/* pts: x y pairs, mode as DL_LINES (XDrawPoints) */
    DL_SEGMENTS,	/* pts: x1 y1 x2 y2 each (XDrawSegments) */
    DL_ARCS,		/* pts: x y w h a1 a2 each (XDrawArcs) */
    /* [patched] 27: the Earth view's sunlit area */
    DL_FILLPOLY,	/* pts: x y pairs, a1 = shape (X's Complex 0, Nonconvex 1, Convex 2), mode */
    /* [patched] 35: the Sky View's object symbols */
    DL_FILLARCS,	/* pts: x y w h a1 a2 each (XFillArcs) */
    DL_RECTS,		/* pts: x y w h each (XDrawRectangles) */
    DL_FILLRECTS,	/* pts: x y w h each (XFillRectangles) */
};

struct DLOp {
    DLKind kind;
    int color;		/* the view's own colour numbers */
    bool ps;		/* also into PostScript (the XPS* calls) */
    int x, y, w, h, a1, a2;
    int mode, list, hook;
    int bgidx;
    double d[6];
    std::string text;
    std::vector<int> pts;
    std::vector<short> img;
    Obj obj;
};

struct DrawList {
    std::vector<DLOp> ops;
    DLOp &add (DLKind k, int color, bool ps);
    void fillRect (int c, bool ps, int x, int y, int w, int h);
    void line (int c, bool ps, int x1, int y1, int x2, int y2);
    void lines (int c, bool ps, const std::vector<int> &pts, int mode);
    void point (int c, bool ps, int x, int y);
    void star (int c, bool ps, int x, int y, int d);
    void string (int c, bool ps, int x, int y, const char *s, int l);
    void fillArc (int c, bool ps, int x, int y, int w, int h, int a1, int a2);
    void arc (int c, bool ps, int x, int y, int w, int h, int a1, int a2);
    DLOp &image (int c, int x, int y, int w, int h);
    void points (int c, bool ps, const std::vector<int> &pts, int mode);
    void segments (int c, bool ps, const std::vector<int> &pts);
    void arcs (int c, bool ps, const std::vector<int> &pts);
    void fillPoly (int c, bool ps, const std::vector<int> &pts, int shape, int mode);
    void fillArcs (int c, bool ps, const std::vector<int> &pts);	/* [patched] 35 */
    void rects (int c, bool ps, const std::vector<int> &pts);
    void fillRects (int c, bool ps, const std::vector<int> &pts);
    void pick (int list, const Obj *op, int x, int y);
    void pickReset (int list);
    void hook (int id, double d0 = 0, double d1 = 0, double d2 = 0, double d3 = 0, double d4 = 0,
							double d5 = 0);
};

/* a font as the layout needs it */
struct DLFont {
    int cw, ch;		/* max width, max ascent + descent */
    int ascent;		/* ascent of the font itself */
};

#endif /* DRAWLIST_H */
