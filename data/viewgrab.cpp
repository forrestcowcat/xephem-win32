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
/* viewgrab.cpp: see viewgrab.h.  59, requested by Forrest Cowcat. */
#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "astro.h"
#include "viewgrab.h"

bool
HandDrag::move (int px, int py, int &dx, int &dy)
{
	if (!down)
	    return (false);
	if (!on && std::abs (px - x0) < 3 && std::abs (py - y0) < 3)
	    return (false);
	on = true;
	dx = px - x;
	dy = py - y;
	x = px;
	y = py;
	return (true);
}

/* -PI .. PI */
static double
turn (double a)
{
	a = fmod (a, 2*PI);
	return (a > PI ? a - 2*PI : a < -PI ? a + 2*PI : a);
}

void
vg_turn (HandDrag &h, int dx, int dy, double px, int sx, int sy, const ViewAt &at, double *clat, double *clng)
{
	auto clamp = [] (double a) { return (std::min (std::max (a, -PI/2), PI/2)); };
	double la, lo;

	if (!at (*clat, *clng, &la, &lo) || !h.held) {
	    /* not on it: by angles; a pixel is a larger angle about the pole near the pole */
	    *clat = clamp (*clat + sy*dy*px);
	    *clng += sx*dx*px/std::max (cos(*clat), 0.2);
	    h.held = at (*clat, *clng, &h.la, &h.lo) != 0;
	    range (clng, 2*PI);
	    return;
	}

	/* the tilt: secant steps toward the held latitude, no more than the pointer moved */
	double most = 2*px*std::max (1.0, hypot ((double)dx, (double)dy));
	double from = *clat, best = from, err = fabs (la - h.la), c = from, step = h.la - la;
	for (int i = 0; i < 6 && err > px/20; i++) {
	    double n = clamp (std::min (std::max (c + step, from - most), from + most)), l, g;
	    if (n == c || !at (n, *clng, &l, &g))
		break;
	    double e = h.la - l, was = h.la - la;
	    if (fabs (e) < err) {
		err = fabs (e);
		best = n;
	    }
	    if (fabs (was - e) < 1e-12)
		break;
	    step = e*(n - c)/(was - e);
	    c = n;
	    la = l;
	}
	*clat = best;

	/* then about the pole */
	if (at (*clat, *clng, &la, &lo))
	    *clng += turn (h.lo - lo);
	range (clng, 2*PI);
}
