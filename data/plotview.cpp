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
/* plotview.cpp: see plotview.h.  [patched] 20, requested by Forrest Cowcat. */
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "xedata.h"
#include "plotview.h"

#define	TL	5	/* tick mark length, in pixels */
#define	RB	30	/* right border */
#define	NT	10	/* rough number of tick marks on each axis */

static int x_ticks (int asdate, double minx, double maxx, int maxticks,
    double ticks[]);
static int draw_x_label (const PlotIn &in, DrawList &dl, int asdate, double v,
    int x, int y, int w);

int
plot_describe (const PlotIn &in, PlotOut &out, DrawList &dl, char msg[])
{
	const PlotIn *di = &in;
	int nx = in.nx, ny = in.ny;
	double xticks[NT+2];
	double yticks[NT+2];
	int nxt, nyt;
	static char fmt[] = "%[A-Za-z0-9 ],%lf,%lf";
	double x, y;	/* N.B. be sure these match what scanf's %lf wants*/
	double minx=0, maxx=0, miny=0, maxy=0, xscale, yscale;
	char buf[128];
	int lx[MAXPLTLINES], ly[MAXPLTLINES], one[MAXPLTLINES];
	char tag[MAXTAG+1], tags[MAXPLTLINES][MAXTAG+1];
	int sawtitle;
	int ylblw;	/* label width */
	int nlines;
	int ix, iy;	/* misc X drawing coords */
	int x0;		/* X x coord of lower left of plotting box, in pixels */
	int y0;		/* X y coord of lower left of plotting box, in pixels */
	int w, h;	/* width and height of plotting box, in pixels */
	int asc, desc;	/* font ascent and descent, in pixels */
	int maxlblw;	/* width of longest y axis label, in pixels */
	int i;
#define	XCORD(x)	(x0 + (int)((di->flipx?maxx-(x):(x)-minx)*xscale + 0.5))
#define	YCORD(y)	(y0 - (int)((di->flipy?maxy-(y):(y)-miny)*yscale + 0.5))

	/* find ranges and number of and tags for each unique line */
	nlines = 0;
	while (fgets (buf, sizeof(buf), di->fp)) {
	    if (sscanf (buf, fmt, tag, &x, &y) != 3)
		continue;
	    if (di->xjd_asdate)
		mjd_year (x-MJD0, &x);	/* work in years */
	    if (nlines == 0) {
		maxx = minx = x;
		maxy = miny = y;
	    }
	    for (i = 0; i < nlines; i++)
		if (strcmp(tag, tags[i]) == 0)
		    break;
	    if (i == nlines) {
		if (nlines == MAXPLTLINES) {
		   sprintf (msg, "Plot file contains more than %d functions.",
								   MAXPLTLINES);
		   return(-1);
		}
		strcpy (tags[nlines++], tag);
	    }
	    if (x > maxx) maxx = x;
	    else if (x < minx) minx = x;
	    if (y > maxy) maxy = y;
	    else if (y < miny) miny = y;
	}

	if (nlines == 0) {
	    strcpy (msg, "Plot file appears to be empty.");
	    return(-1);
	}
#define	SMALL	(1e-6)
	if (fabs(minx-maxx) < SMALL || fabs(miny-maxy) < SMALL) {
	    strcpy (msg, "Plot file values contain insufficient spread.");
	    return(-1);
	}

	/* (the GUI builds the gcs, fonts etc) */

	/* decide tickmarks */
	nxt = x_ticks (di->xjd_asdate || di->xyr_asdate, minx, maxx, NT, xticks);
	out.data_minx = minx = xticks[0];
	out.data_maxx = maxx = xticks[nxt-1];
	nyt = tickmarks (miny, maxy, NT, yticks);
	out.data_miny = miny = yticks[0];
	out.data_maxy = maxy = yticks[nyt-1];

	/* compute length of longest y-axis label and other char stuff.
	 */
	maxlblw = 0;
	for (i = 0; i < nyt; i++) {
	    int l, width;
	    (void) sprintf (buf, "%g", yticks[i]);
	    l = (int)strlen(buf);
	    in.extents (buf, l, &width, &asc, &desc, in.arg);
	    if (width > maxlblw)
		maxlblw = width;
	    out.top_border = 2*(asc+desc) + 5;
	}

	/* compute border sizes and the scaling factors */
	out.win_minx = x0 = maxlblw+TL+10;
	w = nx - x0 - RB;
	out.win_maxx = out.win_minx + w;
	y0 = ny - (asc+desc+2+2*TL);
	h = y0 - out.top_border;
	out.win_miny = y0 - h;
	out.win_maxy = out.win_miny + h;
	xscale = w/(maxx-minx);
	yscale = h/(maxy-miny);

	/* draw y axis, its labels, and optionally the horizontal grid */
	for (i = 0; i < nyt; i++) {
	    int l;
	    (void) sprintf (buf, "%g", yticks[i]);
	    l = (int)strlen(buf);
	    iy = YCORD(yticks[i]);
	    dl.line (PL_FG, true, x0-TL, iy, x0, iy);
	    dl.string (PL_FG, true, 1, iy+(asc-desc)/2, buf, l);
	    if (di->grid)
		dl.line (PL_FG, true, x0, iy, x0+w-1, iy);
	}

	/* draw x axis and label it's first and last tick mark.
	 * if there's room, label the center tickmark too.
	 * also grid, if requested.
	 */
	ylblw = 0;
	for (i = 0; i < nxt; i++) {
	    ix = XCORD(xticks[i]);
	    if (di->grid)
		dl.line (PL_FG, true, ix, y0, ix, y0-h);
	}
	ylblw += draw_x_label (in, dl, di->xjd_asdate || di->xyr_asdate, minx, XCORD(minx),y0,w+x0+RB);
	ylblw += draw_x_label (in, dl, di->xjd_asdate || di->xyr_asdate, maxx, XCORD(maxx),y0,w+x0+RB);
	if (ylblw < w/2)
	    (void) draw_x_label (in, dl, di->xjd_asdate || di->xyr_asdate, xticks[nxt/2],
					    XCORD(xticks[nxt/2]), y0, w+x0+RB);

	/* draw border of actual plotting area */
	dl.line (PL_FG, true, x0, y0-h, x0, y0);
	dl.line (PL_FG, true, x0, y0, x0+w, y0);
	dl.line (PL_FG, true, x0+w, y0, x0+w, y0-h);
	dl.line (PL_FG, true, x0+w, y0-h, x0, y0-h);

	/* read file again, this time plotting the data (finally!).
	 * also, the first line we see that doesn't look like a point
	 * is put up as a title line (minus its first two char and trailing \n).
	 */
	sawtitle = 0;
	rewind (di->fp);
	for (i = 0; i < nlines; i++)
	    one[i] = 0;
	while (fgets (buf, sizeof(buf), di->fp)) {
	    if (sscanf (buf, fmt, tag, &x, &y) != 3) {
		/* a title line ? */
		int l;

		if (!sawtitle && (l = (int)strlen(buf)) > 2) {
		    int as, de, ovlw;
		    in.extents (buf+2, l-2, &ovlw, &as, &de, in.arg);
		    dl.string (PL_FG, true, x0+(w-ovlw)/2, asc+1,
								buf+2, l-3);
		    sawtitle = 1;
		}
		continue;
	    }
	    if (di->xjd_asdate)
		mjd_year (x-MJD0, &x);	/* work in years */
	    for (i = 0; i < nlines; i++)
		if (strcmp(tag, tags[i]) == 0)
		    break;
	    ix = XCORD(x);
	    iy = YCORD(y);
	    if (one[i]++ > 0)
		dl.line (PL_LINE+i, true, ix, iy, lx[i], ly[i]);
	    else {
		int ytop = y0 - h + asc;
		dl.string (PL_LINE+i, true, ix+2, (iy<ytop ? ytop : iy)-2,
							    tag, (int)strlen(tag));
	    }
	    lx[i] = ix;
	    ly[i] = iy;
	}
	return (0);
}

static int
x_ticks (int asdate, double minx, double maxx, int maxticks, double ticks[])
{
	double jd, minjd, maxjd;
	double d0, d1;
	int m0, m1, y0, y1;
	int nt;
	int i;

	if (!asdate)
	    return (tickmarks (minx, maxx, maxticks, ticks));

	/* find spanning period in mjds */
	year_mjd (minx, &minjd);
	mjd_cal (minjd, &m0, &d0, &y0);
	year_mjd (maxx, &maxjd);
	mjd_cal (maxjd, &m1, &d1, &y1);

	/* use month ticks if spans well more than a month */
	if (maxjd - minjd > 40) {
	    /* put ticks on month boundaries */
	    int dt, nm;
	    double jd0;

	    if (d1 > 1 && ++m1 > 12) {		/* next whole month */
		m1 = 1;
		y1++;
	    }
	    nm = (y1*12+m1) - (y0*12+m0);	/* period */
	    dt = nm/maxticks + 1;		/* step size */
	    nt = (nm+(dt-1))/dt + 1;		/* n ticks */
	    for (i = 0; i < nt; i++) {
		cal_mjd (m0, 1.0, y0, &jd0);
		mjd_year (jd0, &ticks[i]);
		m0 += dt;
		while (m0 > 12) {
		    m0 -= 12;
		    y0++;
		}
	    }
	} else {
	    /* put ticks on day boundaries */
	    int nd, dt;

	    nd = (int)(maxjd - minjd + 1);	/* period */
	    dt = nd/maxticks + 1;		/* round up */
	    nt = (nd+(dt-1))/dt + 1;		/* n ticks */
	    jd = mjd_day (minjd);		/* whole day */
	    for (i = 0; i < nt; i++) {
		mjd_year (jd, &ticks[i]);
		jd += dt;
	    }
	}

	return (nt);
}

/* draw v centered at [x,y].
 * return width of string in pixels.
 */
static int
draw_x_label (const PlotIn &in, DrawList &dl, int asdate, double v, int x, int y, int w)
{
	int asc, des, ovlw;
	char buf[128];
	int l, lx;

	if (asdate) {
	    double jd;

	    year_mjd (v, &jd);
	    fs_date (buf, pref_get(PREF_DATE_FORMAT), jd);
	} else 
	    (void) sprintf (buf, "%g", v);
	l = (int)strlen(buf);
	in.extents (buf, l, &ovlw, &asc, &des, in.arg);
	dl.line (PL_FG, true, x, y+TL, x, y+2*TL);
	lx = x-ovlw/2;
	if (lx < 0)
	    lx = 1;
	else if (lx + ovlw > w)
	    lx = w - ovlw;
	dl.string (PL_FG, true, lx, y+2*TL+asc+1, buf, l);

	return (ovlw);
}

