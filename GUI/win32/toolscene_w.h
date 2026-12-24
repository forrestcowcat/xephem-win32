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
/* toolscene_w.h: the pictures of a plot, Night at a glance and the Sun view for the Windows interface:
 * GUI/xephem's plot_aux.cpp, glance.cpp and sunmenu.cpp between the widgets and data/.  63, requested
 * by Forrest Cowcat.  No Windows headers: tests/view_w_compare.py checks them on Linux.
 */
#ifndef TOOLSCENE_W_H
#define TOOLSCENE_W_H

#include <stdio.h>
#include <string>
#include <vector>

#include "plotview.h"
#include "viewres_w.h"

class PSOut;		/* data/psout.h */

/* a .plt file's graph (plt_da_manage's DrawInfo) */
class PlotScene
{
    public:
	PlotScene (void);			/* the flags from the resources */
	~PlotScene ();
	void colors (void);	/* 66 */
	PlotScene (const PlotScene &) = delete;
	PlotScene &operator= (const PlotScene &) = delete;
	bool open (const std::string &fn);
	void close (void);
	int flipx, flipy, grid, xyr, xjd;	/* the last two: years, JDs as dates */
	XCanvas main;
	std::string file;
	bool draw (std::string &err);		/* plot_cartesian */
	void print (PSOut &out);	/* 67: what goes into the file */
	bool coords (int x, int y);		/* plot_coords: what is there; false: outside the graph */
    private:
	FILE *fp = NULL;
	PlotOut out = PlotOut();
	std::vector<XPen> pens;
	XPen bg;
};

/* Night at a glance */
class NightScene
{
    public:
	NightScene (void);
	void colors (void);	/* 66 */
	int onecolor;
	XCanvas main;
	void draw (Now *np);			/* ng_drawpm */
	void print (PSOut &out);	/* 67: what goes into the file */
	/* ng_da_input_cb: the time under [x,y], and the object with its rise, transit, set lines, if one is there */
	struct Pick {
	    Now now;
	    std::string name;
	    std::vector<std::string> lines;
	    std::vector<const char *> tips;
	};
	Pick pick (Now *np, int x, int y);
    private:
	std::string vfont, lfont;
	std::vector<uint32_t> gray;
	uint32_t solid;
	int ng_w = 0, ng_h = 0, skyh = 1, midx = 1, nowx = 0;
	void rs_x (Now *np, RiseSet *rp, int *xr, int *xs) const;
	int rs_xrs (Now *np, Obj *op, int *xr, int *xs) const;
	int rs_es (const XPen &p, Now *np, Obj *op, int y, int *xrp, int *xsp);
};

/* the Sun's pictures from SOHO */
class SunScene
{
    public:
	struct Type { const char *name, *label, *file; int dx, dy; double scale; };	/* at 1024 pixels */
	struct Size { const char *name, *label, *file; int scale; };			/* wrt 1024 */
	static const std::vector<Type> types;
	static const std::vector<Size> sizes;

	SunScene (void);
	int type, size;				/* the choice in the menus; -1: none */
	int bytype, bysize;			/* Filter Files by Type, by Size */
	XCanvas main;				/* the picture, its size too */
	std::string picfn;			/* what Save calls it */
	bool ok = false;			/* there is a picture */

	std::vector<std::string> gather (void) const;	/* local files (sun_gather) */
	bool load (const std::string &name, std::string &err);	/* one of these; type and size follow */
	bool download (std::string &err);	/* the latest of this type and size; then it can be saved */
	bool canSave (void) const { return (!raw.empty()); }
	bool save (std::string &err);		/* in the user's directory; once */
	std::string coords (int x, int y) const;	/* what the pointer is on */
	void annotate (XCanvas &cv) const;	/* 68: the user annotation over it */
	void print (PSOut &out);		/* 67: what goes into the file */
	static double carrington (Now *np);
    private:
	std::string raw;			/* the file just downloaded */
	bool display (const std::string &fn, const std::string &path, std::string &err);
};

#endif /* TOOLSCENE_W_H */
