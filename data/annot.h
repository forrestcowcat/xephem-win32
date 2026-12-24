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
/* annot.h: the user's own remarks on the views: a text and a line from it to a place that moves with
 * the view.  Which there are, their file, where they are drawn; no windows.
 * 68: moved here from GUI/xephem/annotmenu.cpp, for the Win32 front end too.
 */
#ifndef ANNOT_H
#define ANNOT_H

#include <functional>
#include <string>
#include <vector>

struct Annot {
    bool active = false;	/* set when in use, false can reuse */
    bool hide = false;		/* set to hide this entry */
    std::string win;		/* drawing area for which it was created, "": not placed yet */
    std::string text;
    int tdx = 0, tdy = 0;	/* text from the target */
    int ldx = 0, ldy = 0;	/* the line's other end from the target */
    double wa = 0, wb = 0;	/* world coords of target */
    bool worldok = false;	/* whether wa and wb are set */
    int x0 = 0, y0 = 0;		/* target X coords (just until worldok) */
    int arg = 0;		/* the view's draw() arg */
};

#define	ANNOT_ATB	3	/* text border to start of line */

class Annots
{
    public:
	/* world to (w2x) or from pixels; a is angle above equator (such as lat/alt/dec), b is
	 * rotation (long/az/ra); whether visible */
	typedef std::function<int (double *ap, double *bp, int *xp, int *yp, int w2x, int arg)> Conv;

	std::vector<Annot> list;	/* an entry keeps its place; skip those not active */

	int add (void);			/* a new entry: its index */
	/* all that belong to win: text at [x,y], line */
	void draw (const char *win, const Conv &conv, int arg,
	    const std::function<void (int x, int y, const std::string &txt)> &text,
	    const std::function<void (int x1, int y1, int x2, int y2)> &line);
	/* files; false: msg says why, or it is empty when the user has been told already */
	bool load (const char *fn, std::string &msg);
	bool save (const char *fn, std::string &msg);
	static std::string filename (const std::string &typed);	/* with .ano */

	/* placing: the text goes at [tx,ty], its box is l,r,a,d around that (XTextExtents: lbearing,
	 * rbearing, ascent, descent); the line to [x,y] starts at [*x0p,*y0p] */
	static void linestart (int tx, int ty, int l, int r, int a, int d, int x, int y, int *x0p, int *y0p);
	/* done: the line ends at [x,y] in win */
	static void placed (Annot &a, const char *win, int tx, int ty, int x0, int y0, int x, int y);
};

#endif /* ANNOT_H */
