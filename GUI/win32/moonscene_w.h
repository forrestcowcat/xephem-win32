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
/* moonscene_w.h: the Moon view of the Windows interface without its window: what
 * GUI/xephem/moonmenu.cpp does between the widgets and data/lunarview.h.  53, requested by Forrest
 * Cowcat.  No Windows headers.
 */
#ifndef MOONSCENE_W_H
#define MOONSCENE_W_H

#include <string>
#include <vector>

#include "datatable.h"
#include "lunarview.h"
#include "viewres_w.h"
#include "fldstars_w.h"

class PSOut;		/* data/psout.h */

class MoonScene
{
    public:
	enum { MAXSHRINK = 6 };
	MoonScene (void);
	void colors (void);	/* 66 */
	bool load (std::string &err);		/* the picture at the size of shrink; the features the first time */

	/* the controls, first from the resources */
	int spacecraft, labels, grid, flip_lr, flip_tb, skybkg, umbra;
	int shrink = 0;			/* 1 full size .. MAXSHRINK */
	int eshine;			/* earthshine factor */
	LunarView lv;
	ViewStars stars {"Moon View"};	/* 64: behind it; clear() when the view closes */

	int width (void) const { return (lv.mncols + 2*LV_BORD); }	/* of the drawing area */
	int height (void) const { return (lv.mnrows + 2*LV_BORD); }
	XCanvas main;			/* resize() it to that first */

	void info (Now *np) { lv_info (lv, np); }	/* m_info: the numbers alone */
	void redraw (Now *np);		/* m_draw */
	void print (PSOut &out);	/* 67: what goes into the file */
	bool flipped (int tb);		/* after flip_tb (tb = 1) or flip_lr (0) changed; false: could not (changed back) */
	/* over what is there, as when these are turned on */
	void addgrid (void);
	void addumbra (Now *np);
	void addlabels (void);

	bool over (int x, int y) const;		/* overMoon: [x,y] of the drawing area */
	/* the point of the picture under [x,y]: false: outside */
	bool where (int x, int y, double *lt, double *lg) const;
	MoonDB *feature (int x, int y) const;	/* closeMoonDB, or NULL */
	/* the popup's lines: f or, if NULL, the place itself */
	std::vector<std::string> popup (Now *np, const MoonDB *f, int x, int y) const;
	Obj *sky (int x, int y);		/* closeSkyObj, or NULL */
	void glass (int x, int y) { gl.show (main, xim, lv.mncols, lv.mnrows, LV_BORD, x, y); }
	void noglass (void) { gl.hide (main); }

	/* the info window's numbers */
	enum Info { LAT, LNG, SUNALT, NSRT, NSRD, NSST, NSSD, SRLNG, SSLAT, LLAT, LLONG, LIMB, TILT, AGE, NINFO };
	DtCell number (int i) const;

    private:
	std::vector<uint32_t> xim, mgray;
	PickList skyobjs;
	uint32_t mbg;
	XPen pens[LV_NCOLORS], bgpen;
	std::string font;
	VRGlass gl;
	bool dbread = false;
	int fx (int x) const { return (flip_lr ? lv.mncols-1-x : x); }	/* FX, FY */
	int fy (int y) const { return (flip_tb ? lv.mnrows-1-y : y); }
	void drawsky (void);
	LVDrawIn drawin (void) const;
	void render (const DrawList &dl);
	static void hook (const DLOp &op, XCanvas &cv, void *arg);
};

#endif /* MOONSCENE_W_H */
