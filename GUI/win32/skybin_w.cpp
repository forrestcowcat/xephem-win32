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
/* skybin_w.cpp: see skybin_w.h.  57, requested by Forrest Cowcat. */

#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include <vector>

#include "drawlist_w.h"
#include "viewres_w.h"
#include "skybin_w.h"
#include "pscap.h"

#define	PSTARD	6		/* primary star diameter, pixels */
#define	FSTARD	4		/* future star diameter, pixels */
#define	SSTARD	2		/* secondary star diameter, pixels */
#define	NPLOTS	50		/* points to plot orbit */

namespace {

struct Pt { double yr, pa, sep; int d; bool lbl; };

template <class... A> std::string
str (const char *fmt, A... a)
{
	char buf[1024];

	snprintf (buf, sizeof(buf), fmt, a...);
	return (buf);
}

struct Map {
    XCanvas &cv;
    XPen gc, star;
    int w, h, x0, y0;
    double ppas = 0;

    Map (XCanvas &c, Obj *op) : cv(c), w(c.width()), h(c.height()), x0(c.width()/2), y0(c.height()/2)
    {
	gc.font = vr_font ("viewsFont");
	gc.fg = vr_color ("SkyColor");
	cv.fillRectangle (gc, 0, 0, w, h);
	/* primary star in center */
	star = vr_objpen (op);
	xps::fillArc (cv, star, x0-PSTARD/2, y0-PSTARD/2, PSTARD, PSTARD, 0, 360*64);
	gc.fg = vr_color ("SkyAnnotColor");
    }

    void text (int x, int y, const std::string &s) { xps::drawString (cv, gc, x, y, s.c_str(), (int)s.size()); }

    /* convenient scale indicator, N/E annotation */
    void frame (double a, int yscale, int yn, int xe)
    {
	double nicescale = pow (10.0, floor(log10(a)));
	int i = (int)floor(ppas*nicescale + 0.5);

	xps::drawLine (cv, star, x0-i/2, yscale, x0+i/2, yscale);
	text (x0-i/2, yscale+15, str ("%g\"", nicescale));
	text (x0-3, yn, "N");
	text (xe, y0+5, "E");
    }

    int px (const Pt &p) const { return (x0 - (int)floor(ppas*p.sep*sin(p.pa) + 0.5) - p.d/2); }
    int py (const Pt &p) const { return (y0 - (int)floor(ppas*p.sep*cos(p.pa) + 0.5) - p.d/2); }

    /* a pen for the spectral class of the secondary; plot it */
    void secondary (const Obj *op, const std::vector<Pt> &v)
    {
	Obj s;
	memset (&s, 0, sizeof(s));
	s.o_type = FIXED;
	s.f_class = 'S';
	strcpy (s.o_name, "BinaryTemp");
	memmove (s.f_spect, op->b_2spect, sizeof(s.f_spect));
	XPen p = vr_objpen (&s);
	std::vector<int> a;
	for (const Pt &t : v)
	    a.insert (a.end(), {px (t), py (t), t.d, t.d, 0, 360*64});
	if (!a.empty())
	    xps::fillArcs (cv, p, a);
    }
};

std::string
header (const char *what, const char *name)		/* center if short */
{
	int i = (int)strlen (name);

	return (str ("%*s%s %s\n      Year      Sep    PA\n", i < 13 ? (13 - i)/2 : 0, "", what, name));
}

void
row (std::string &t, size_t i, const Pt &p)
{
	t += str ("%2d  %8.3f %7.2f  %5.1f\n", (int)i + 1, p.yr, p.sep, raddeg(p.pa));
}

/* plot discrete binary positions (bs_discrete) */
std::string
discrete (Obj *op, XCanvas &cv)
{
	std::string t = header ("Binary system", op->o_name);
	std::vector<Pt> v;
	double maxsep = 0;

	for (int i = 0; i < op->b_nbp; i++) {
	    const BinPos &b = op->b_bp[i];
	    v.push_back (Pt {(double)b.bp_ep, (double)b.bp_pa, (double)b.bp_sep, FSTARD, true});
	    maxsep = b.bp_sep > maxsep ? b.bp_sep : maxsep;
	    row (t, (size_t)i, v.back());
	}
	Map m (cv, op);
	m.ppas = 0.35 * (m.w > m.h ? m.h/maxsep : m.w/maxsep);
	m.frame (2*maxsep, m.y0 + (int)floor(1.2*m.ppas*maxsep), m.y0 - (int)floor(1.1*m.ppas*maxsep),
								m.x0 - (int)floor(1.1*m.ppas*maxsep));
	m.secondary (op, v);
	for (size_t i = 0; i < v.size(); i++)
	    m.text (m.px (v[i]) + 5, m.py (v[i]) - 5, str ("%d", (int)i + 1));
	return (t);
}

/* plot one orbit using orbital elements (bs_orbit) */
std::string
orbit (const Now *np, Obj *op, XCanvas &cv)
{
	Now now = *np;
	BinOrbit *bop = &op->b_bo;
	const double P = bop->bo_P;		/* period in years */
	double yr0, ticks[NPLOTS+2], maxsep = 0;
	std::vector<Pt> v;

	/* find nice orbit marks no more than once around */
	mjd_year (now.n_mjd, &yr0);
	int nt = tickmarks (yr0, yr0+P, NPLOTS, ticks);
	while (nt > 1 && ticks[nt-1] >= ticks[0]+P)
	    --nt;

	/* compute orbit points, and find max sep */
	for (int i = 0; i < nt; i++) {
	    bool tenth = i < nt-1 && ((i+1)%10) == 0;
	    year_mjd (ticks[i], &now.n_mjd);
	    op->b_2compute = 1;
	    obj_cir (&now, op);
	    v.push_back (Pt {ticks[i], (double)bop->bo_pa, (double)bop->bo_sep, i == 0 ? PSTARD : tenth ? FSTARD : SSTARD,
									i == 0 || tenth});
	    maxsep = bop->bo_sep > maxsep ? bop->bo_sep : maxsep;
	}

	Map m (cv, op);
	int sz = m.w > m.h ? m.h : m.w;
	m.ppas = (sz-50)/(2*maxsep);
	m.frame ((double)(2*bop->bo_a), m.y0 + sz/2 - 20, m.y0 - sz/2 + 20, m.x0 - sz/2 + 10);
	m.secondary (op, v);

	std::string t = header ("One orbit for", op->o_name);
	for (size_t i = 0; i < v.size(); i++) {
	    int x = m.px (v[i]), y = m.py (v[i]);
	    row (t, i, v[i]);
	    if (v[i].lbl)
		m.text (x + (x > m.w/2 ? 5 : -10), y + (y > m.h/2 ? 15 : -5), str ("%d", (int)i + 1));
	}
	return (t);
}

} // namespace

std::string
skb_draw (Now *np, Obj op, XCanvas &cv)
{
	if (cv.width() <= 0 || cv.height() <= 0)
	    return ("");
	return (op.b_nbp > 0 ? discrete (&op, cv) : orbit (np, &op, cv));
}

/* bs_print: chop out square center */
void
skb_print (Now *np, const Obj &op, XCanvas &cv, PSOut &out)
{
	int s = std::min (cv.width(), cv.height());
	std::string table;

	dlw_print (out, cv, (cv.width() - s)/2, (cv.height() - s)/2, s, s, (int)(3.5*72), 1*72,
								    [&] { table = skb_draw (np, op, cv); });
	pscap_binary (out, table.c_str());
}
