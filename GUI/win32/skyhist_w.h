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
/* skyhist_w.h: the Sky View's History for the Windows interface (57, requested by Forrest Cowcat):
 * the list of settings, its file (~/.xephem/xephem_skyhist, the Motif program's own format), taking
 * them from and giving them back to a SkyScene, from GUI/xephem/skyhist.cpp and svh_get / svh_goto of
 * skyviewmenu.cpp.  No Windows headers.
 */
#ifndef SKYHIST_W_H
#define SKYHIST_W_H

#include <string>
#include <vector>

#include "skyscene_w.h"

/* svh_goto, svh_get's record, one entry of the file */
struct SkyHist {
    enum { GRIDLEN = 9 };		/* useable chars in grid size TF */
    std::string label;			/* the user's */
    double fov = 0, azra = 0, altdec = 0;
    int winw = 0, winh = 0;		/* the map's size */
    int stmag = 0, ssmag = 0, dsmag = 0, magstp = 1;
    int grid = 0, autogrid = 0, aagrid = 0, gridlbl = 0;
    std::string vgrid, hgrid;
    int aa_mode = 0, cyl_proj = 0, flip_lr = 0, flip_tb = 0, justd = 0, eclip = 0, galac = 0, eq = 0, hznmap = 0,
	hznclipping = 0, conn = 0, conf = 0, conr = 0, conb = 0, cona = 0, eyep = 0, magscale = 0, automag = 0;
    int lbl_lst = 0, lbl_lfs = 0, lbl_lss = 0, lbl_lds = 0;	/* name/mags label flags */
    int lbl_bst = 0, lbl_bfs = 0, lbl_bss = 0, lbl_bds = 0;	/* N brightest */
    char type_table[NOBJTYPES] = {};
    char fclass_table[NCLASSES] = {};

    void get (const SkyScene &s);	/* svh_get */
    void put (SkyScene &s) const;	/* svh_goto; the caller then sizes the window to winw x winh, and draws */
    std::string summary (void) const;	/* setup_label */
};

class SkyHistory
{
    public:
	std::vector<SkyHist> list;

	void start (void);		/* svh_create: from the file, if there is one; once */
	void add (const SkyScene &s);	/* svh_add_current */
	void save (void) const;		/* svh_save_cb */
	void load (void);		/* svh_load_cb */

    private:
	bool up = false;
	int autonum = 0;		/* for building a unique label */
	int read (FILE *fp, const char *fn, std::string &msg);	/* loadhist */
};

#endif /* SKYHIST_W_H */
