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
/* marsscene_w.h: the Mars view of the Windows interface without its window: what
 * GUI/xephem/marsmenu.cpp does between the widgets and data/marsview.h.  53, requested by Forrest
 * Cowcat.  No Windows headers.
 */
#ifndef MARSSCENE_W_H
#define MARSSCENE_W_H

#include <string>
#include <vector>

#include "marsview.h"
#include "viewres_w.h"

class PSOut;		/* data/psout.h */

class MarsScene
{
    public:
	MarsScene (void);
	void colors (void);	/* 66 */
	bool load (std::string &err);	/* m_readmap, m_readFeatures */

	/* the controls, first from the resources */
	int halfsize, grid, flip_lr, flip_tb;
	std::vector<char> typeset;	/* the Features window's toggles, by MarsFeatures::t */
	std::vector<char> selected;	/* its list's selection, by MarsFeatures::f */
	MarsView mv;			/* seeing, cml, slt: the info window's */
	MarsFeatures feats;

	int size (void) const { return (mv.winsz + 2*MARS_BORD); }	/* of the drawing area */
	XCanvas main;			/* resize() it to that first */

	void setsize (void);		/* m_setsize: after halfsize changed */
	void stats (Now *np);		/* m_stats: the centre as it is now */
	void flipped (int tb);		/* after flip_tb (tb = 1) or flip_lr (0) changed */
	void setselected (void);	/* m_setselected: the selection the toggles mean */
	void redraw (int newim);	/* m_redraw: newim: the disk too */
	void print (PSOut &out);	/* 67: what goes into the file */
	void addgrid (void);		/* the grid over what is there, as when it is turned on */

	/* what is under [x,y] of the drawing area: false: not Mars */
	bool where (int x, int y, double *lt, double *lg) const;
	/* the popup's lines (all but "Point") */
	std::vector<std::string> popup (int x, int y) const;
	/* a feature's coordinates and so on */
	void glass (int x, int y) { gl.show (main, xim, mv.winsz, mv.winsz, MARS_BORD, x, y); }
	void noglass (void) { gl.hide (main); }

    private:
	std::vector<unsigned char> mimage;	/* grey levels of the map */
	std::vector<uint32_t> xim, mcolors;
	XPen pens[3];
	VRGlass gl;
	void swap_colors (void);
	void render (const DrawList &dl);
	static void hook (const DLOp &op, XCanvas &cv, void *arg);
};

#endif /* MARSSCENE_W_H */
