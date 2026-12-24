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
/* skywin_w.h: the Sky View's windows of the Windows interface (skyviewmenu*.cpp's widgets and
 * callbacks): SkyWin, in one piece for the several files its dialogs are in.  What is drawn and all
 * that needs no window is skyscene_w.cpp's.  56, requested by Forrest Cowcat.  After w32.h.
 * 57: skytools_w.cpp the tool bars, skypop_w.cpp the popup and the binary system's window, skydlg_w.cpp the
 * filter, horizon, eyepiece and history windows.  62: skyimg_w.cpp the image's windows.
 */
#ifndef SKYWIN_W_H
#define SKYWIN_W_H

#include <memory>

#include "dss.h"
#include "mainmodel.h"
#include "skyhist_w.h"
#include "skyscene_w.h"
#include "viewwin_w.h"

/* the menu entries */
enum {
    SK_OPTIONS = 100, SK_FILTER, SK_PRINT, SK_LIST, SK_HORIZON, SK_FSTARS, SK_FAVS, SK_EYEP, SK_COORDS, SK_ANNOT,
    SK_MLOOP, SK_TRACK, SK_CLOSE,
    SK_FITS = 120, SK_IPTOOLS, SK_IMREG, SK_WCS,
    SK_TELCONF = 130, SK_INDI, SK_KEEPTEL, SK_TELHIST, SK_TELERASE,
    SK_HISTORY = 140, SK_HELP = 150,
    /* the buttons under the map */
    SK_90H = 170, SK_1TO1, SK_2TO1, SK_IMSIZE, SK_ALT_N45, SK_ALT_0, SK_ALT_P45,
    SK_TOOL0 = 210,			/* the tool bars' buttons, in their order */
    /* the menus that are filled when they open */
    SK_NOFAVS = 199, SK_FAV0 = 2000, SK_HIST0 = 4000, SK_DYNEND = 6000,
    SK_TEL0 = 6000, SK_TELEND = 6200		/* 68: the GoTo History */
};

class SkyWin : public ViewWin
{
    public:
	SkyWin () : ViewWin("SkyView", "SkyViewUp") {}

	void pointAt (Obj *op);			/* 63: sv_point */
	void loadFieldStars (void) { if (isUp() && s->loadfs (1)) update (&mainmodel().now, 1); }	/* 64: sv_loadfs (1) */
	bool center (int *aa, double *alt, double *az, double *ra, double *dec);	/* sv_getcenter; false: not up */
	const std::vector<ObjF> &fieldStars (void) const { static const std::vector<ObjF> none; return (s ? s->fieldstars() : none); }	/* 67 */
	void placeEyep (double azra, double altdec);	/* se_add */
	void scopeMark (Obj *op);		/* 68: sv_scopeMark */
	bool hznOk (Obj *op) const;		/* sv_hznOpOk */
	void keepTel (bool on);			/* sv_showkeeptelvis: grey, not hidden, when off */
	void showImage (FImage *fip, const std::string &name);	/* sf_newFITS */

	void update (Now *np, int how_much) override;
	void newres (void) override;
	void newdb (int appended) override;
	bool centerDisplay (void) const override {return (true);} /* 58: its corners are taken */
	void restyle (void) override;

    protected:
	void create (void) override;
	void command (int id) override;
	void layout (int w, int h) override;
	void popdown (void) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;

    private:
	std::unique_ptr<SkyScene> s;
	int lastx = 0, lasty = 0;		/* button 2 */
	int tracking = 0;			/* the Tracking entry's */
	HWND scalel[3] = {};			/* the labels under the map, by SkyScene::Scale */
	std::vector<HWND> under;		/* the buttons there: SK_90H on */

	void busy (const std::function<void ()> &f);	/* with the watch cursor, then show () */
	void show (void);			/* the picture and all the controls that follow it */
	void showScales (void);
	void background (void);			/* the borders in the picture, as the theme says */
	void input (const cowkit::motif::win32::DrawingInput &e);
	void resizeTo (int w, int h);		/* sv_resize */
	void favorite (int i);			/* sv_fav_cb */
	void fillFavs (HMENU m);
	std::vector<Obj> telhist;		/* 68: where the telescope was sent; its names */
	std::vector<std::string> telnames;
	void fillTel (HMENU m);
	void addTel (const Obj *op);		/* sv_addtelpd */
	std::vector<HWND> dialogs;		/* what popdown() hides */
	HWND dialog (const char *title, const char *res, int cw, int ch, const VWProc &fn);
	void up (HWND dialog);			/* show it, in front */
	bool drawing = false;			/* the horizon, with button 1 */
	bool popping = false, missed = false;	/* the popup shows; an update came meanwhile */
	int dbs = 0;				/* newdb()s so far */

	/* the tool bars (skytools_w.cpp) */
	std::vector<HWND> tools;
	int tbh = 0, lbw = 0, rbw = 0, minh = 0;	/* the bars' sizes */
	bool roi = false;			/* Draw region of interest */
	void makeTools (void);
	void layTools (int w, int h);
	void fillTools (void);
	void tool (int i);

	/* the popup (skypop_w.cpp) */
	void pick (int x, int y);		/* button 3 */
	void skyPopup (int x, int y, Obj *op, TSky *tsp);	/* sv_popup */
	HWND bin = NULL, binarea = NULL, bintext = NULL;	/* the binary system's window (skybinary.cpp) */
	int binchw = 8;			/* width of a character of its table */
	XCanvas bincv;
	Obj binobj;
	void showBinary (Obj *op);
	void drawBinary (void);

	/* the other windows (skydlg_w.cpp) */
	HWND filt = NULL, fscale[4] = {};	/* limits: stars, solar system, deep sky; the step */
	std::vector<HWND> fsyms;		/* the kinds' pictures */
	SVFilter Fshown;			/* what the filter window was last filled from */
	void filterSymbols (void);
	void makeFilter (void);
	void fillFilter (bool always);
	void filterCmd (int id);
	HWND hzn = NULL;
	void makeHorizon (void);
	void fillHorizon (void);
	void horizonCmd (int id, int code);
	HWND eyep = NULL, eyew = NULL, eyeh = NULL, eyea = NULL;
	HWND eyefavs = NULL;			/* the definitions' rows */
	void makeEyep (void);
	void fillEyep (void);
	void eyepSizes (void);
	void eyepFavs (void);
	void eyepCmd (int id, int code);
	HWND histw = NULL;
	SkyHistory hist;
	HWND histrows = NULL;
	void fillHistMenu (HMENU m);
	void makeHist (void);
	void fillHist (void);
	void histCmd (int id, int code);
	void histGoto (size_t i);		/* svh_goto */
	bool ask (const std::string &question);	/* query, when confirmations are on */
	void later (const char *what, int round);	/* not here yet: say so */

	/* the image's windows (skyimg_w.cpp) */
	void image (const std::function<void ()> &f);	/* f loads or changes the image */
	void fillImage (void);			/* what they show of it */
	int imserial = -1;			/* the image they were filled for */
	/* Load and save */
	HWND fits = NULL;
	std::string fitsdir, fitspat;		/* the list's */
	void makeFits (void);
	void fitsDir (const std::string &dp);
	void fitsCmd (int id, int code);
	void fitsSave (void);
	void fitsWatch (void);
	/* the download */
	DssFetch fetch;
	HWND dssw = NULL;			/* shows while one is on */
	void dssGet (void);
	void dssPoll (void);
	void dssStop (void);
	/* Analysis tools: sections that open and close */
	enum { S_CONTRAST, S_SLICE, S_GLASS, S_ROI, S_GAUSS, NSECT };
	struct ImCtl { HWND w; int sec, x, y, cx, h; };	/* a control: its section (-1: top), its place there */
	HWND imtools = NULL, imda[4] = {};	/* the histogram, the slice, the glass' row and column */
	std::vector<ImCtl> imctl;
	bool sec[NSECT] = {};			/* it is open */
	bool tcontrast = false, tglass = false, tslice = false, tgauss = false, tsnap = false;	/* the tool bar's */
	bool movinglo = false;			/* in the histogram */
	int imntxt = -1;			/* SkyImage::ntxt when shown */
	XCanvas histcv;
	void makeImTools (void);
	void layImTools (void);
	int plotrowh (void) const;
	void imSection (int i, bool on);
	void imToolbar (int i, bool on);
	void fillTools2 (void);
	void fillMeasures (bool always);
	void imShow (void);
	void imGamma (int v, bool done);
	void imHist (const cowkit::motif::win32::DrawingInput &e);
	void imCmd (int id);
	void imNewRef (void);
	/* the WCS solver */
	HWND wcs = NULL;
	void makeWCS (void);
	void wcsFill (void);
	void wcsRead (void);
	void wcsCmd (int id);
	/* registration */
	HWND imreg = NULL;
	void makeReg (void);
	void regFill (void);

	/* the Options window (sv_create_options) */
	HWND ops = NULL;
	struct OpCheck { int id; int *flag; int bit; bool on; };	/* bit: 0: the flag is 1 or 0; on: else a radio's other */
	std::vector<OpCheck> opchecks;
	HWND opgrid[2] = {}, opgridl[2] = {}, opcns = NULL, opscale[SVL_N] = {};
	void makeOptions (void);
	void fillOptions (void);
	void option (int id);
	void chooseCns (void);
};

#endif /* SKYWIN_W_H */
