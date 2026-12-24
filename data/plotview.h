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
/* plotview.h: the Plot tool's graph, without a GUI.  [patched] 20, requested by Forrest Cowcat:
 * plot_cartesian, x_ticks and draw_x_label of GUI/xephem/plot_aux.cpp moved here line for line
 * (data/plotview.cpp): read a .plt file, decide the tick marks and the layout, and describe the
 * axes, labels, title and lines as a DrawList (data/drawlist.h) the GUI plays back.
 */
#ifndef PLOTVIEW_H
#define PLOTVIEW_H

#include <stdio.h>

#include "drawlist.h"

#define MAXPLTLINES     40 	/* maximum unique functions (ie tags) */
#define MAXTAG          8	/* longest tag allowed */

/* colours: PL_FG is the drawing area's foreground, PL_LINE+i the colour of function i */
enum { PL_FG, PL_LINE };

/* width, ascent and descent of a string in the plot font (XTextExtents) */
typedef void (*PlotTextExtents) (const char *s, int l, int *width, int *ascent, int *descent,
									    void *arg);

struct PlotIn {
    FILE *fp;			/* the .plt file, at its start */
    int flipx, flipy;		/* flip state */
    int grid;			/* whether to include a grid */
    int xjd_asdate;		/* whether to show x axis JDs as dates */
    int xyr_asdate;		/* whether to show x axis years as dates */
    int nx, ny;			/* drawing area size */
    PlotTextExtents extents;
    void *arg;
};

/* graph boundaries, to plot the mouse location (was DrawInfo's) */
struct PlotOut {
    double data_minx, data_maxx, data_miny, data_maxy;
    int win_minx, win_maxx, win_miny, win_maxy;
    int top_border;		/* space for coords values */
};

/* describe the plot in dl.  return 0 if ok, else -1 with the reason in msg[] (the original's
 * xe_msg text).  out is filled as far as the original got.
 */
extern int plot_describe (const PlotIn &in, PlotOut &out, DrawList &dl, char msg[]);

#endif /* PLOTVIEW_H */
