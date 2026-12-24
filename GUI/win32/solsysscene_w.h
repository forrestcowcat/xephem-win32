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
/* solsysscene_w.h: the Solar System view of the Windows interface without its windows: what
 * GUI/xephem/solsysmenu.cpp does between the widgets and data/solsysview.h -- the favorites' points
 * now and along their trails, the main and stereo pictures, picking.  54, requested by Forrest
 * Cowcat.  No Windows headers.
 */
#ifndef SOLSYSSCENE_W_H
#define SOLSYSSCENE_W_H

#include <string>
#include <vector>

#include "solsysview.h"
#include "trails_w.h"
#include "viewres_w.h"

class PSOut;		/* data/psout.h */

class SolSysScene
{
    public:
	SolSysScene (void);
	void colors (void);	/* 66 */

	/* the controls, first from the resources */
	int dist, hlat, hlng;		/* DistScale, HLatScale, HLongScale */
	int parallax;			/* the stereo window's scale */
	int trails, ecliptic, nametags, legs, dbtoo, dragtoo, stereo;
	TrState trstate;

	XCanvas main, second;		/* the view, the stereo view: resize() them first */

	void reset (Now *np);		/* hloc_reset: the favorites as they are now, no trails */
	void redraw (int st);		/* ss_redraw, st_redraw */
	int anytrails = 0;		/* any trails drawn: for the printed label */
	void print (PSOut &out);	/* 67: what goes into the file */
	int newtrail (TrTS ts[], TrState *statep);	/* ss_newtrail, without the redraw */
	void shortcut (int what, int add);		/* ss_shortcuts: SSScut(what,add) */

	/* ss_da_input_cb: what is at [x,y]; op NULL: nothing near */
	struct Pick {
	    Obj *op;
	    double Mjd;			/* when op is valid */
	    int fav;			/* whether op is fav or at large db */
	};
	Pick pick (int st, int x, int y) const;
	std::vector<std::string> popup (const Pick &p) const;	/* ss_popup's lines */

    private:
	std::vector<Obj *> favs;
	std::vector<std::vector<HLoc>> points;	/* per favorite: now, then its trail */
	std::vector<AllP> allp;
	std::vector<XPen> pens;
	int add (size_t favi, Now *np, int lbl);
	static void hook (const DLOp &op, XCanvas &cv, void *arg);
};

#endif /* SOLSYSSCENE_W_H */
