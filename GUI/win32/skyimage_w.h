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
/* skyimage_w.h: the image under the Sky View of the Windows interface (62, requested by Forrest Cowcat):
 * the state GUI/xephem/skyip.cpp, skyfits.cpp and imregmenu.cpp keep in their statics and widgets -- the
 * FITS image, its picture, contrast, the magnifying glass, the slice, star measuring, the WCS solver's
 * fields, registration -- and what they compute and draw.  What also needs the map is in SkyScene
 * (im_*, in skyimage_w.cpp too).  Names are the Motif program's.  No Windows headers.
 */
#ifndef SKYIMAGE_W_H
#define SKYIMAGE_W_H

#include <string>
#include <vector>

#include "imtools.h"
#include "xcanvas.h"

struct SkyImage {
    SkyImage (void);
    ~SkyImage ();
    void colors (void);		/* 66 */
    SkyImage (const SkyImage &) = delete;
    SkyImage &operator= (const SkyImage &) = delete;

    bool ok = false;			/* fimok */
    FImage fim;
    SVImage im;				/* where it is on the map: fmag, fximoff, fyimoff, nup, elf */
    SIContrast C;			/* C.gamma and C.want_inv are the gamma scale and Reverse */
    XCanvas pm;				/* fpm: the image as the map shows it */
    std::string name;			/* the file's, without directories */
    int monument = 0;			/* svtb_monumentIsOn */
    double obsmjd = 0;			/* the time of observation, if hasobs */
    bool hasobs = false;
    int serial = 0;			/* another one each time an image comes or goes */

    void off (void);			/* si_off */
    void newPixmap (int w, int h, int lr, int tb, ZM_Undo *zp, int nz);
    void install (FImage *fip, const std::string &name, int autocon);	/* si_newfim, up to showing it */
    void ne (void);			/* si_ne */
    void setContrast (void);		/* si_setContrast: into the FITS header */
    std::string header (void) const;	/* sf_showHeader's text */
    std::string stats (int columns) const;	/* printImageStats */
    void contrast (void (*step) (SIContrast &));	/* si_contrast_cb, without the map */
    void recolor (void) { sic_build_colormap (C); }
    void drawHistogram (XCanvas &cv) const;
    int histPixel (int x, int wid) const { return (C.h_mini + x*(C.h_maxi - C.h_mini)/wid); }

    /* the magnifying glass */
    int glassmag, glasssz;		/* magnification; edge, screen pixels */
    int glrow, glcol;			/* whether to plot its central row, column */
    std::vector<uint32_t> glass;	/* its picture */
    void fillGlass (int xc, int yc);
    int glimsz (void) const;		/* its size in image pixels */
    void drawGlassRow (XCanvas &cv, const ImRegion &r, int rx, int rw) const;
    void drawGlassCol (XCanvas &cv, const ImRegion &r, int ry, int rh) const;

    /* what the tools window tells of the last use, and its plots; ntxt counts the changes */
    std::string glasstxt, roitxt, phtxt;
    XCanvas glrowcv, glcolcv, slicecv;
    int ntxt = 0;
    int slmax;				/* Full pixel range */

    /* star measuring */
    Star newstar, refstar;
    bool newstarok = false, refstarok = false;
    std::string refmag;			/* Reference Mag */

    /* the WCS solver's fields */
    struct Seed {
	const char *label, *kwtip, *vtip, *res;
	std::string kw, v;		/* FITS keyword, value */
    };
    enum { WCS_RA, WCS_DEC, WCS_RSCALE, WCS_USCALE, WCS_ROT, WCS_N };
    Seed seed[WCS_N];
    std::string burnt, snr, bsep, wsep;
    int setWCSField (int i, std::string &msg);	/* 0 or -1 */
    int getWCSSeed (int i, double *vp) const;	/* 0, or -1 and it has said why */
    int initSolverFields (void);		/* whether all are found */

    /* registration */
    enum { S_NONE, S11, S12, S21, S22 } step = S_NONE;
    StarPair s0, s1;
    std::string regtxt[4];		/* "Star 1 at ..." for the reference, and for the other image */

    uint32_t imbg_p, img_p, imc1_p, imc2_p, imc3_p, glass_p;	/* colours */

    private:
	std::vector<uint32_t> gray;
	void grid (XCanvas &cv, double xmin, double xmax, double ymin, double ymax) const;
	friend class SkyScene;
};

/* what to call an image from the DSS: where it is (fits_read_done) */
extern std::string im_dssname (FImage *fip);
/* the file name part of a path */
extern std::string im_base (const std::string &path);

#endif /* SKYIMAGE_W_H */
