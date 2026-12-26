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
/* XCanvas_paint.cpp: the drawing half that CowKit's X rasterizers (cowkit_x11/core: xraster.cpp,
 * midraw.cpp + mi/, text.cpp, fonts.cpp) draw through, on plain memory: 32-bit pixels
 * (0x00RRGGBB) or depth-1 masks, X's sixteen GC functions, plane mask, clip rectangles, clip
 * and text masks, tiles and stipples.  With it a Win32 program draws with X's
 * own pixel rules and no X at all: no server, no libX11, no GDI lines -- the result is shown
 * with Win32RHI (or GDI) as a picture.  Portable C++, so cowkit_motif/tests/xcanvas_test.cpp can check it
 * against a real X server on Linux.  Its rules follow cowkit_x11's QPainter half (qt/draw_qt.cpp).
 * XEphem 49, in CowKit from 0.37.35.03, requested by Forrest Cowcat.
 */

#include <stdint.h>
#include <string.h>
#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "cowx11.h"
#include "backend_draw.h"
#include "scenetap.h"		/* 0.37.35.10 */

namespace cowx11 {

/* the little of cowkit_x11's state fonts.cpp keeps its fonts in */
State g;

XID
newId()
{
	static XID next = 0x100000;

	return (next++);
}

FontRec *
fontRec (XID id)
{
	auto it = g.fonts.find (id);

	return (it == g.fonts.end() ? nullptr : it->second);
}

Atom
internAtom (const char *name, bool onlyIfExists)
{
	static std::map<std::string, Atom> atoms;
	static Atom next = 1000;

	auto it = atoms.find (name);
	if (it != atoms.end())
	    return (it->second);
	if (onlyIfExists)
	    return (None);
	return (atoms[name] = next++);
}

namespace be {

namespace {

struct Surf {
    int w = 0, h = 0, depth = 24;
    std::vector<uint32_t> px;
};

Surf *of (Surface s) { return (static_cast<Surf *>(s)); }

uint32_t
rop (int function, uint32_t s, uint32_t d)
{
	switch (function & 15) {
	case 0:  return (0);			/* GXclear */
	case 1:  return (s & d);		/* GXand */
	case 2:  return (s & ~d);		/* GXandReverse */
	case 3:  return (s);			/* GXcopy */
	case 4:  return (~s & d);		/* GXandInverted */
	case 5:  return (d);			/* GXnoop */
	case 6:  return (s ^ d);		/* GXxor */
	case 7:  return (s | d);		/* GXor */
	case 8:  return (~(s | d));		/* GXnor */
	case 9:  return (~s ^ d);		/* GXequiv */
	case 10: return (~d);			/* GXinvert */
	case 11: return (s | ~d);		/* GXorReverse */
	case 12: return (~s);			/* GXcopyInverted */
	case 13: return (~s | d);		/* GXorInverted */
	case 14: return (~(s & d));		/* GXnand */
	default: return (0xffffffffu);		/* GXset */
	}
}

int
mod (int a, int m)
{
	int r = a % m;

	return (r < 0 ? r + m : r);
}

/* whether the surface pixel (sx, sy) may be touched: clip rectangles, clip mask, text mask */
bool
allowed (const PaintState &st, int sx, int sy)
{
	if (!st.noClip) {
	    bool in = false;
	    for (const Rect &r : st.clip)
		if (sx >= r.x && sy >= r.y && sx < r.x + r.w && sy < r.y + r.h) {
		    in = true;
		    break;
		}
	    if (!in)
		return (false);
	}
	if (st.clipMask) {
	    const Surf *m = of (st.clipMask);
	    int mx = sx - st.clipMaskX, my = sy - st.clipMaskY;
	    if (mx < 0 || my < 0 || mx >= m->w || my >= m->h || !(m->px[(size_t)my*m->w + mx] & 1))
		return (false);
	}
	if (st.textMask) {
	    const Surf *m = of (st.textMask);
	    int mx = sx - st.textMaskX, my = sy - st.textMaskY;
	    if (mx < 0 || my < 0 || mx >= st.textMaskW || my >= st.textMaskH || mx >= m->w || my >= m->h
					|| !(m->px[(size_t)my*m->w + mx] & 1))
		return (false);
	}
	return (true);
}

/* put source value v at surface pixel (sx, sy) through the GC's function and plane mask */
inline void
put (const PaintState &st, Surf *s, int sx, int sy, uint32_t v)
{
	uint32_t all = s->depth == 1 ? 1u : 0xffffffu;
	uint32_t pm = st.planeMask & all;
	uint32_t &d = s->px[(size_t)sy*s->w + sx];
	uint32_t r = rop (st.function, v & all, d) & all;

	d = (r & pm) | (d & ~pm & all);
}

/* the clip as rectangles to walk (surface coordinates), within the surface */
void
span (const PaintState &st, const Surf *s, int x0, int y0, int x1, int y1, int &cx0, int &cy0, int &cx1, int &cy1)
{
	cx0 = x0 < 0 ? 0 : x0;
	cy0 = y0 < 0 ? 0 : y0;
	cx1 = x1 > s->w ? s->w : x1;
	cy1 = y1 > s->h ? s->h : y1;
	(void)st;
}

} // namespace

void drawInit() {}
void drawShutdown() {}
void drawIdle() {}
const char *drawInfo() { return ("memory"); }

Surface
newSurface (int w, int h, int depth)
{
	Surf *s = new Surf;

	s->w = w > 0 ? w : 0;
	s->h = h > 0 ? h : 0;
	s->depth = depth == 1 ? 1 : 24;
	s->px.assign ((size_t)s->w * s->h, 0u);
	if (depth == 1)
	    scene::plain (s);
	return (s);
}

void
freeSurface (Surface s)
{
	scene::gone (s);
	delete of (s);
}

void
resizeSurface (Surface sp, int w, int h, uint32_t fillPixel)
{
	Surf *s = of (sp);
	std::vector<uint32_t> n ((size_t)(w > 0 ? w : 0) * (h > 0 ? h : 0), fillPixel & (s->depth == 1 ? 1u : 0xffffffu));

	for (int y = 0; y < h && y < s->h; y++)
	    for (int x = 0; x < w && x < s->w; x++)
		n[(size_t)y*w + x] = s->px[(size_t)y*s->w + x];
	s->w = w > 0 ? w : 0;
	s->h = h > 0 ? h : 0;
	s->px.swap (n);
	scene::resized (sp);
}

int surfaceWidth (Surface s) { return (of (s)->w); }
int surfaceHeight (Surface s) { return (of (s)->h); }

SurfaceBits
surfaceBits (Surface sp)
{
	SurfaceBits b;
	Surf *s = of (sp);

	b.pixels = s->px.data();
	b.width = s->w;
	b.height = s->h;
	b.stride = s->w;
	return (b);
}

void
fillRects (const PaintState &st, const Rect *r, int n)
{
	if (!st.surface || st.clipAll)
	    return;
	scene::Tap tap (st);
	tap.rects (r, n);
	Surf *s = of (st.surface);
	const Surf *tile = (st.fillStyle == 1 && st.tile) ? of (st.tile) : nullptr;	/* FillTiled */
	const Surf *stip = ((st.fillStyle == 2 || st.fillStyle == 3) && st.stipple) ? of (st.stipple) : nullptr;
	bool opaque = st.fillStyle == 3;
	int bx = st.ox + st.tsx, by = st.oy + st.tsy;	/* the tile / stipple origin on the surface */

	for (int i = 0; i < n; i++) {
	    if (r[i].w <= 0 || r[i].h <= 0)
		continue;
	    int x0, y0, x1, y1;
	    span (st, s, r[i].x + st.ox, r[i].y + st.oy, r[i].x + st.ox + r[i].w, r[i].y + st.oy + r[i].h,
								    x0, y0, x1, y1);
	    for (int y = y0; y < y1; y++)
		for (int x = x0; x < x1; x++) {
		    if (!allowed (st, x, y))
			continue;
		    uint32_t v = st.fg;
		    if (tile && tile->w > 0 && tile->h > 0)
			v = tile->px[(size_t)mod (y - by, tile->h)*tile->w + mod (x - bx, tile->w)];
		    else if (stip && stip->w > 0 && stip->h > 0) {
			if (stip->px[(size_t)mod (y - by, stip->h)*stip->w + mod (x - bx, stip->w)] & 1)
			    v = st.fg;
			else if (opaque)
			    v = st.bg;
			else
			    continue;	/* X: a stipple's 0 bits leave the pixel alone */
		    }
		    put (st, s, x, y, v);
		}
	}
}

void
copyArea (const PaintState &st, Surface src, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy)
{
	if (!st.surface || st.clipAll || w <= 0 || h <= 0)
	    return;
	scene::Tap tap (st);
	tap.copy (src, srcOx + sx, srcOy + sy, w, h, dx, dy);
	Surf *d = of (st.surface);
	const Surf *s = of (src);
	if (s != d && st.noClip && st.function == 3 && !st.clipMask && !st.textMask && d->depth == s->depth &&
						(d->depth == 1 || (st.planeMask & 0xffffffu) == 0xffffffu)) {
	    /* 0.37.35.10: rows as they are */
	    int fx = srcOx + sx, fy = srcOy + sy, tx = st.ox + dx, ty = st.oy + dy;
	    int cut = std::max (0, std::max (-fx, -tx)), top = std::max (0, std::max (-fy, -ty));
	    int cw = std::min (w, std::min (s->w - fx, d->w - tx)) - cut;
	    int ch = std::min (h, std::min (s->h - fy, d->h - ty));
	    for (int y = top; cw > 0 && y < ch; y++)
		memcpy (&d->px[(size_t)(ty + y)*(size_t)d->w + (size_t)(tx + cut)],
			&s->px[(size_t)(fy + y)*(size_t)s->w + (size_t)(fx + cut)], (size_t)cw*sizeof(uint32_t));
	    return;
	}
	std::vector<uint32_t> part ((size_t)w*h, 0u);	/* a copy: the source may be the destination */
	std::vector<char> have ((size_t)w*h, 0);

	for (int y = 0; y < h; y++)
	    for (int x = 0; x < w; x++) {
		int px = srcOx + sx + x, py = srcOy + sy + y;
		if (px >= 0 && py >= 0 && px < s->w && py < s->h) {
		    part[(size_t)y*w + x] = s->px[(size_t)py*s->w + px];
		    have[(size_t)y*w + x] = 1;
		}
	    }
	for (int y = 0; y < h; y++)
	    for (int x = 0; x < w; x++) {
		int tx = st.ox + dx + x, ty = st.oy + dy + y;
		if (!have[(size_t)y*w + x] || tx < 0 || ty < 0 || tx >= d->w || ty >= d->h || !allowed (st, tx, ty))
		    continue;
		put (st, d, tx, ty, part[(size_t)y*w + x]);
	    }
}

void
copyPlane (const PaintState &st, Surface src, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy,
								    uint32_t plane)
{
	if (!st.surface || st.clipAll || w <= 0 || h <= 0)
	    return;
	scene::Tap tap (st);
	tap.pixels (dx, dy, w, h);
	Surf *d = of (st.surface);
	const Surf *s = of (src);

	for (int y = 0; y < h; y++)
	    for (int x = 0; x < w; x++) {
		int px = srcOx + sx + x, py = srcOy + sy + y;
		int tx = st.ox + dx + x, ty = st.oy + dy + y;
		if (px < 0 || py < 0 || px >= s->w || py >= s->h)
		    continue;
		if (tx < 0 || ty < 0 || tx >= d->w || ty >= d->h || !allowed (st, tx, ty))
		    continue;
		put (st, d, tx, ty, (s->px[(size_t)py*s->w + px] & plane) ? st.fg : st.bg);
	    }
}

void
getPixels (Surface sp, int x, int y, int w, int h, uint32_t *out)
{
	const Surf *s = of (sp);

	for (int j = 0; j < h; j++)
	    for (int i = 0; i < w; i++) {
		int px = x + i, py = y + j;
		out[(size_t)j*w + i] = (px >= 0 && py >= 0 && px < s->w && py < s->h) ? s->px[(size_t)py*s->w + px] : 0u;
	    }
}

void
putPixels (const PaintState &st, int dx, int dy, int w, int h, const uint32_t *in)
{
	if (!st.surface || st.clipAll || w <= 0 || h <= 0)
	    return;
	scene::Tap tap (st);
	tap.picture (dx, dy, w, h, in);
	Surf *d = of (st.surface);

	for (int y = 0; y < h; y++)
	    for (int x = 0; x < w; x++) {
		int tx = st.ox + dx + x, ty = st.oy + dy + y;
		if (tx < 0 || ty < 0 || tx >= d->w || ty >= d->h || !allowed (st, tx, ty))
		    continue;
		put (st, d, tx, ty, in[(size_t)y*w + x]);
	    }
}

} // namespace be
} // namespace cowx11
