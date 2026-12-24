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
/* cowkit_motif/tests/scene_test.cpp (0.37.35.10): the "drawn by the GPU" mode's shapes against X's pixels.
 * Random drawing on XCanvas goes into its pixels and its Scene; the Scene's triangles, filled here by a
 * small rasterizer with a graphics card's rules (one sample in a pixel's middle), must give nearly the same
 * picture -- exactly the same for rectangles, points, text, pictures, copies and rubber bands -- and numbers drawn again and
 * again in one place must not pile up.  For Forrest Cowcat.  No window, no graphics card.
 */

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include <cowkit_motif/Xlib/XCanvas.h>
#include <cowkit_x11/graphics/gfxscene.h>

using namespace cowkit;
using motif::XCanvas;
using motif::XPen;

static const int W = 300, H = 240;
static unsigned long seed = 1;
static int rnd (int n) { seed = (seed*1103515245UL + 12345UL) & 0x7fffffffUL; return ((int)((seed >> 8) % (unsigned long)n)); }

/* what a graphics card makes of the scene, without anti-aliasing */
static bool
render (const graphics::Scene &s, std::vector<uint32_t> &out)
{
	graphics::SceneMesh m;

	if (!s.mesh (m))
	    return (false);
	const graphics::SceneAtlas &a = graphics::sceneAtlas();
	out.assign ((size_t)(s.width()*s.height()), 0);
	for (const graphics::SceneBatch &b : m.batches)
	    for (int i = b.first; i < b.first + b.count; i += 3) {
		const graphics::SceneVertex *v = &m.vertices[(size_t)i];
		double d = (v[1].x - v[0].x)*(v[2].y - v[0].y) - (v[1].y - v[0].y)*(v[2].x - v[0].x);
		if (d == 0)
		    continue;
		double x0 = std::fmin (v[0].x, std::fmin (v[1].x, v[2].x)), x1 = std::fmax (v[0].x, std::fmax (v[1].x, v[2].x));
		double y0 = std::fmin (v[0].y, std::fmin (v[1].y, v[2].y)), y1 = std::fmax (v[0].y, std::fmax (v[1].y, v[2].y));
		for (int y = std::max ((int)v[0].clip[1], (int)std::floor (y0)); y < v[0].clip[3] && y <= y1; y++)
		    for (int x = std::max ((int)v[0].clip[0], (int)std::floor (x0)); x < v[0].clip[2] && x <= x1; x++) {
			double w[3];
			bool in = true;
			for (int k = 0; k < 3 && in; k++) {	/* the top-left rule */
			    const graphics::SceneVertex &p = v[(k+1)%3], &q = v[(k+2)%3];
			    double ex = q.x - p.x, ey = q.y - p.y, s1 = d > 0 ? 1 : -1;
			    w[k] = (ex*(y + .5 - p.y) - ey*(x + .5 - p.x))/d;
			    in = w[k] > 0 || (w[k] == 0 && (ey*s1 < 0 || (ey == 0 && ex*s1 > 0)));
			}
			if (!in)
			    continue;
			uint32_t c = (uint32_t)v[0].rgba[0] << 16 | (uint32_t)v[0].rgba[1] << 8 | v[0].rgba[2];
			uint32_t &o = out[(size_t)(y*s.width() + x)];
			if (v[0].u >= 0) {
			    int u = (int)std::floor (w[0]*v[0].u + w[1]*v[1].u + w[2]*v[2].u);
			    int t = (int)std::floor (w[0]*v[0].v + w[1]*v[1].v + w[2]*v[2].v);
			    if (b.picture)
				c = b.picture->px[(size_t)(t*b.picture->w + u)] & 0xffffff;
			    else if (a.texels[(size_t)(t*graphics::SceneAtlas::W + u)] < 128)
				continue;
			}
			o = b.invert ? o ^ c : c;
		    }
	    }
	return (true);
}

static int bad;

/* most: how many pixels may differ */
static void
check (const char *what, const XCanvas &c, int most)
{
	std::vector<uint32_t> px;
	int n = 0;

	if (!c.scene() || !c.scene()->ok() || !render (*c.scene(), px))
	    n = -1;
	else
	    for (int i = 0; i < c.width()*c.height(); i++)
		n += px[(size_t)i] != c.pixels()[i];
	bool ok = n >= 0 && n <= most;
	printf ("%-34s %5d pixels differ (up to %d) %s\n", what, n, most, ok ? "ok" : "WRONG");
	bad += !ok;
}

static void
expect (const char *what, bool ok)
{
	printf ("%-34s %s\n", what, ok ? "ok" : "WRONG");
	bad += !ok;
}

static void
wipe (XCanvas &c, uint32_t rgb = 0x101010)
{
	XPen p;

	p.fg = rgb;
	c.fillRectangle (p, 0, 0, c.width(), c.height());
}

int
main ()
{
	static const uint32_t colors[] = {0xffffff, 0xff0000, 0x00ff00, 0x3060ff, 0xffc040};
	XCanvas c (W, H), d (W, H);
	XPen p;

	expect ("off: no scene", c.scene() == nullptr);
	wipe (c, 0x203040);
	graphics::setGpuDrawing (true);
	check ("what was there before", c, 0);

	wipe (c);
	for (int i = 0; i < 60; i++) {
	    p.fg = colors[rnd (5)];
	    c.fillRectangle (p, rnd (W) - 20, rnd (H) - 20, rnd (80), rnd (60));
	    c.drawPoint (p, rnd (W), rnd (H));
	}
	check ("rectangles, points", c, 0);

	wipe (c);
	for (int i = 0; i < 40; i++) {
	    p.fg = colors[rnd (5)];
	    p.clipped = rnd (3) == 0;
	    p.cx = 40; p.cy = 30; p.cw = 150; p.ch = 120;
	    c.drawString (p, rnd (W) - 20, rnd (H), "Betelgeuse 12:34", 16);
	    c.drawImageString (p, rnd (W) - 20, rnd (H), "M31", 3);
	}
	p.clipped = false;
	check ("text", c, 0);

	std::vector<uint32_t> im (90*70);
	for (uint32_t &v : im)
	    v = (uint32_t)rnd (0x1000000);
	for (int i = 0; i < 6; i++)
	    c.putImage (p, rnd (W) - 30, rnd (H) - 30, 90, 70, im.data());
	check ("pictures", c, 0);

	wipe (d);
	d.copyArea (p, c, 0, 0, W, H, 0, 0);
	check ("a copy", d, 0);
	d.copyArea (p, c, 30, 20, 100, 90, 120, 100);
	d.copyArea (p, d, 10, 10, 120, 90, 50, 40);
	d.copyArea (p, c, -20, 200, 90, 90, 10, -10);
	check ("parts, within itself, past edges", d, 0);

	size_t before = d.scene()->shapes();
	XPen x;
	x.fg = 0xffff00;
	x.function = 6;
	for (int i = 0; i < 500; i++) {
	    d.drawRectangle (x, 20, 20, i % 200, i % 150);
	    d.drawLine (x, 5, 5, i % 250, 100);
	    d.drawRectangle (x, 20, 20, i % 200, i % 150);
	    d.drawLine (x, 5, 5, i % 250, 100);
	}
	expect ("rubber bands leave nothing", d.scene()->shapes() == before);
	check ("... on the picture", d, 0);
	for (int i = 0; i < 500; i++) {		/* numbers under the mouse */
	    std::string s = std::to_string (i*7919);
	    p.fg = 0;
	    d.fillRectangle (p, 200, 5, 90, 20);
	    p.fg = 0xffffff;
	    d.drawString (p, 202, 20, s.c_str(), (int)s.size());
	}
	expect ("numbers do not pile up", d.scene()->shapes() < before + 4);
	check ("... on the picture", d, 0);

	/* the shapes a card draws its own way: near, not the same */
	wipe (c);
	for (int i = 0; i < 40; i++) {
	    int a[4] = {rnd (W), rnd (H), rnd (W), rnd (H)};
	    p.fg = colors[rnd (5)];
	    p.lineWidth = i % 5;
	    c.drawLine (p, a[0], a[1], a[2], a[3]);
	}
	check ("lines", c, 800);
	wipe (c);
	p.lineWidth = 0;
	for (int i = 0; i < 20; i++) {
	    p.fg = colors[rnd (5)];
	    int r = 4 + rnd (60);
	    c.fillArc (p, rnd (W), rnd (H), r, r, 0, 360*64);
	    c.fillArc (p, rnd (W), rnd (H), r, r/2, rnd (360)*64, rnd (360)*64);
	}
	check ("filled arcs", c, 250);
	wipe (c);
	for (int i = 0; i < 20; i++) {
	    std::vector<int> xy;
	    int n = 3 + rnd (8), ox = rnd (W), oy = rnd (H);
	    for (int k = 0; k < n; k++) {
		xy.push_back (ox + rnd (90));
		xy.push_back (oy + rnd (90));
	    }
	    p.fg = colors[rnd (5)];
	    p.fillRule = i & 1;
	    c.fillPolygon (p, xy, 0, 0);
	}
	check ("polygons, crossing themselves", c, 20);
	wipe (c);
	p.fg = 0xffffff;
	c.drawArc (p, 20, 20, 200, 200, 0, 360*64);
	c.drawArc (p, 60, 60, 41, 90, 30*64, 200*64);
	check ("arcs", c, 300);

	p.fillStyle = 0;
	x.function = 1;				/* GXand: no shape for it, its pixels then */
	x.fg = 0xff00ff;
	d.fillRectangle (x, 30, 30, 100, 100);
	d.drawLine (x, 0, 0, W, H);
	check ("other GC functions", d, 0);

	graphics::setGpuDrawing (false);
	expect ("off again", c.scene() == nullptr);
	wipe (c, 0x445566);
	graphics::setGpuDrawing (true);
	check ("and on", c, 0);
	printf ("SCENE_TEST RESULT: %s\n", bad ? "FAIL" : "PASS");
	return (bad != 0);
}
