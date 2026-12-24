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
/* trails_w.cpp: see trails_w.h.  54, requested by Forrest Cowcat. */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <string>

#include "astro.h"
#include "host.h"
#include "preferences.h"
#include "xedata.h"
#include "drawlist_w.h"
#include "rottext_w.h"
#include "trails_w.h"
#include "viewres_w.h"

#define	SMALL_MAG	1.0		/* small char mag */
#define	MEDIUM_MAG	1.4		/* medium char mag */
#define	LARGE_MAG	2.0		/* large char mag */
#define	HUGE_MAG	2.8		/* huge char mag */
#define	GAP		4		/* space from line to text, pixels */

/* draw a timestamp (in parens if mark) for the given trail object at x, y.
 * direction, size and content depend on tp, sp and the line endpoints.
 */
static void
draw_stamp (XCanvas &cv, const XPen &gc, const TrTS *tp, const TrState *sp, int mark, int ticklen, int lx, int ly,
    int x, int y)
{
	std::string font;
	std::string s;
	char buf[64], *bp;
	double mag = 1.0;
	double a = 0, ca, sa;
	int align = 0;
	int gap = GAP + ticklen;
	Now *np = xehost().now();
	double t = tp->t;

	/* do nothing if no labeling at all or none for this stamp */
	if (sp->l == TRLR_NONE || !tp->lbl)
	    return;

	/* make sure the fonts are ready */
	font = vr_font ("trailsFont");

	/* establish character size */
	switch (sp->s) {
	case TRS_SMALL:	 mag = SMALL_MAG;  break;
	case TRS_MEDIUM: mag = MEDIUM_MAG; break;
	case TRS_LARGE:	 mag = LARGE_MAG;  break;
	case TRS_HUGE:	 mag = HUGE_MAG;   break;
	case TRS_N:	 break;
	}

	/* fill buf with appropriate message and trim leading blanks */
	if (pref_get(PREF_ZONE) == PREF_LOCALTZ) t -= tz/24.;
	switch (sp->f) {
	case TRF_HMS:
	    fs_time (buf, mjd_hr(t));
	    break;
	case TRF_TIME:
	    fs_mtime (buf, mjd_hr(t));
	    break;
	case TRF_DATE:
	    fs_date (buf, pref_get(PREF_DATE_FORMAT), t);
	    break;
	case TRF_N:
	    buf[0] = '\0';
	    break;
	}
	for (bp = buf; *bp == ' '; bp++)
	    continue;
	s = mark ? std::string ("[") + bp + "]" : std::string (bp);

	/* set up angle and alignment to rotate and translate into position.
	 * one rule is to never ask the user to look upside down even a little.
	 */
	switch (sp->o) {
	case TRO_UP:
	    y -= gap; align = RT_MLEFT; a = 90;
	    break;
	case TRO_DOWN:
	    y += gap; align = RT_MLEFT; a = -90;
	    break;
	case TRO_LEFT:
	    x -= gap; align = RT_MRIGHT; a = 0;
	    break;
	case TRO_RIGHT:
	    x += gap; align = RT_MLEFT; a = 0;
	    break;
	case TRO_ABOVE:
	    y -= gap; align = RT_BCENTRE; a = 0;
	    break;
	case TRO_BELOW:
	    y += gap; align = RT_TCENTRE; a = 0;
	    break;
	case TRO_UPR:
	    x += gap; y -= gap; align = RT_MLEFT; a = 45;
	    break;
	case TRO_DOWNR:
	    x += gap; y += gap; align = RT_MLEFT; a = -45;
	    break;
	case TRO_PATHL:
	case TRO_PATHR:
	    if (x-lx == 0)
		a = ly-y < 0 ? -PI/2 : PI/2;
	    else
		a = atan2((double)(ly-y),(double)(x-lx));	/* -PI .. +PI */
	    a += sp->o == TRO_PATHL ? PI/2 : -PI/2;
	    ca = cos(a);
	    sa = sin(a);
	    x += (int)(ca*gap);
	    y -= (int)(sa*gap);
	    if (a > PI/2) {
		a -= PI;
		align = RT_MRIGHT;
	    } else if (a < -PI/2) {
		a += PI;
		align = RT_MRIGHT;
	    } else {
		align = RT_MLEFT;
	    }
	    a = raddeg(a);
	    break;
	case TRO_N:
	    break;
	}

	rt_draw (cv, gc, font, a, mag, x, y, s.c_str(), align);
}

void
trw_draw (XCanvas &cv, const XPen &gc, int mark, int ticklen, const TrTS *tp, const TrTS *ltp, const TrState &s,
    int lx, int ly, int x, int y)
{
	/* the base line for sure */
	xps::drawLine (cv, gc, lx, ly, x, y);

	/* if tp, draw tick mark and stamp at [x,y] */
	if (tp) {
	    xps::fillArc (cv, gc, x-ticklen, y-ticklen, 2*ticklen+1, 2*ticklen+1, 0, 360*64);
	    draw_stamp (cv, gc, tp, &s, mark, ticklen, lx, ly, x, y);
	}

	/* same for other end if ltp */
	if (ltp) {
	    xps::fillArc (cv, gc, lx-ticklen, ly-ticklen, 2*ticklen+1, 2*ticklen+1, 0, 360*64);
	    draw_stamp (cv, gc, ltp, &s, mark, ticklen, x-2*(x-lx), y-2*(y-ly), lx, ly);
	}
}

void
trw_getres (const char *name, TrState &s)
{
	const char *val = xehost().getRes (name, "");

	if (*val && trt_crackres (val, &s) < 0)
	    host_msg (0, "Trail state resource value of %s invalid.", name);
}

void
trw_setres (const char *name, TrState &s)
{
	char val[50];

	trt_fmtres (val, &s);
	xehost().setRes (name, val);
}

int
trw_dateok (Now *np, Obj *op)
{
	char dbuf[32];

	if (dateRangeOK (np, op) == 0)
	    return (0);

	fs_date (dbuf, pref_get(PREF_DATE_FORMAT), mjd);
	host_msg (0, "Elements for %s are not valid on %s", op->o_name, dbuf);
	return (-1);
}
