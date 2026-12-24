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
/* drawlist.cpp: see drawlist.h.  [patched] 14, requested by Forrest Cowcat. */
#include <stdlib.h>
#include <string.h>

#include "drawlist.h"

/* close_screenobj() of the moon views, the same in all four of them */
PickObj *
PickList::closest (int x, int y, int minr)
{
	PickObj *minsop = NULL;
	int minr2 = 2*minr;

	for (PickObj &so : v) {
	    int r = abs(x - so.x) + abs(y - so.y);
	    if (r < minr2) {
		minr2 = r;
		minsop = &so;
	    }
	}
	return (minr2 <= minr ? minsop : NULL);
}

DLOp &
DrawList::add (DLKind k, int color, bool ps)
{
	ops.emplace_back();
	DLOp &op = ops.back();
	op.kind = k;
	op.color = color;
	op.ps = ps;
	op.x = op.y = op.w = op.h = op.a1 = op.a2 = 0;
	op.mode = op.list = op.hook = 0;
	op.bgidx = -1;
	memset (op.d, 0, sizeof(op.d));
	memset (&op.obj, 0, sizeof(op.obj));
	return (op);
}

void
DrawList::fillRect (int c, bool ps, int x, int y, int w, int h)
{
	DLOp &op = add (DL_FILLRECT, c, ps);
	op.x = x; op.y = y; op.w = w; op.h = h;
}

void
DrawList::line (int c, bool ps, int x1, int y1, int x2, int y2)
{
	DLOp &op = add (DL_LINE, c, ps);
	op.x = x1; op.y = y1; op.w = x2; op.h = y2;
}

void
DrawList::lines (int c, bool ps, const std::vector<int> &pts, int mode)
{
	DLOp &op = add (DL_LINES, c, ps);
	op.pts = pts;
	op.mode = mode;
}

void
DrawList::point (int c, bool ps, int x, int y)
{
	DLOp &op = add (DL_POINT, c, ps);
	op.x = x; op.y = y;
}

void
DrawList::star (int c, bool ps, int x, int y, int d)
{
	DLOp &op = add (DL_STAR, c, ps);
	op.x = x; op.y = y; op.w = d;
}

void
DrawList::string (int c, bool ps, int x, int y, const char *s, int l)
{
	DLOp &op = add (DL_STRING, c, ps);
	op.x = x; op.y = y;
	op.text.assign (s, l);
}

void
DrawList::fillArc (int c, bool ps, int x, int y, int w, int h, int a1, int a2)
{
	DLOp &op = add (DL_FILLARC, c, ps);
	op.x = x; op.y = y; op.w = w; op.h = h; op.a1 = a1; op.a2 = a2;
}

void
DrawList::arc (int c, bool ps, int x, int y, int w, int h, int a1, int a2)
{
	DLOp &op = add (DL_ARC, c, ps);
	op.x = x; op.y = y; op.w = w; op.h = h; op.a1 = a1; op.a2 = a2;
}

DLOp &
DrawList::image (int c, int x, int y, int w, int h)
{
	DLOp &op = add (DL_IMAGE, c, false);
	op.x = x; op.y = y; op.w = w; op.h = h;
	op.img.assign ((size_t)(w > 0 && h > 0 ? w*h : 0), -1);
	return (op);
}

void
DrawList::pick (int list, const Obj *o, int x, int y)
{
	DLOp &op = add (DL_PICK, 0, false);
	op.list = list;
	op.obj = *o;
	op.x = x; op.y = y;
}

void
DrawList::pickReset (int list)
{
	DLOp &op = add (DL_PICKRESET, 0, false);
	op.list = list;
}

void
DrawList::hook (int id, double d0, double d1, double d2, double d3, double d4, double d5)
{
	DLOp &op = add (DL_HOOK, 0, false);
	op.hook = id;
	op.d[0] = d0; op.d[1] = d1; op.d[2] = d2; op.d[3] = d3; op.d[4] = d4; op.d[5] = d5;
}

/* [patched] 18: the batched kinds */
void
DrawList::points (int c, bool ps, const std::vector<int> &pts, int mode)
{
	DLOp &op = add (DL_POINTS, c, ps);
	op.pts = pts;
	op.mode = mode;
}

void
DrawList::segments (int c, bool ps, const std::vector<int> &pts)
{
	DLOp &op = add (DL_SEGMENTS, c, ps);
	op.pts = pts;
}

void
DrawList::arcs (int c, bool ps, const std::vector<int> &pts)
{
	DLOp &op = add (DL_ARCS, c, ps);
	op.pts = pts;
}

void
DrawList::fillPoly (int c, bool ps, const std::vector<int> &pts, int shape, int mode)
{
	DLOp &op = add (DL_FILLPOLY, c, ps);
	op.pts = pts;
	op.a1 = shape;
	op.mode = mode;
}

/* [patched] 35 */
void
DrawList::fillArcs (int c, bool ps, const std::vector<int> &pts)
{
	DLOp &op = add (DL_FILLARCS, c, ps);
	op.pts = pts;
}

void
DrawList::rects (int c, bool ps, const std::vector<int> &pts)
{
	DLOp &op = add (DL_RECTS, c, ps);
	op.pts = pts;
}

void
DrawList::fillRects (int c, bool ps, const std::vector<int> &pts)
{
	DLOp &op = add (DL_FILLRECTS, c, ps);
	op.pts = pts;
}
