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
/* skytools_w.cpp: the Sky View's tool bars in the Windows interface, from GUI/xephem/skytoolbar.cpp:
 * "what" on top, "how" at the left, "where" at the right.  57, requested by Forrest Cowcat.
 */

#include "w32.h"	/* first: see there */

#include <string.h>

#include <algorithm>

#include <cowkit_motif/Xm/PushB_win32.h>
#include "skyicons_w.h"
#include "skywin_w.h"

using namespace cowkit::motif;

namespace {

enum Where { TTB, LTB, RTB };
enum What { T_NONE, T_DSS, T_GRID, T_HORIZON, T_CONSTEL, T_NAMES, T_MAGSCALE, T_PLANES, T_TYPES, T_CLASSES, T_FSTARS, T_BRIGHTER, T_DIMMER, T_AUTOMAG,
    T_MONUMENT, T_CONTRAST, T_ORIENT, T_SPH, T_CYL, T_FLIPLR, T_FLIPTB, T_REPORT, T_ZOOMIN, T_UNZOOM, T_ROI, T_GLASS, T_SNAP, T_SLICE, T_GAUSS };

struct Item {
    Where where;
    win32::PixmapButtonArgs::Kind kind;
    int igonly;			/* 1: for images only, 2: graphics only, 3: either */
    const wchar_t *tip;
    const unsigned char *bits, *insbits;
    int w, h;
    What what;
    const char *ct;		/* the classes it turns on and off */
};

const auto PB = win32::PixmapButtonArgs::Push, TB = win32::PixmapButtonArgs::Toggle, LB = win32::PixmapButtonArgs::Label;
#define	ICON(n)		n##_bits, NULL, n##_w, n##_h
#define	ICON2(n)	n##_bits, n##_ins_bits, n##_w, n##_h
#define	GAP(where)	{where, LB, 0, NULL, ICON(smallgap), T_NONE, NULL}

/* svtb[] */
const Item items[] = {
    /* corner is DSS */
    {TTB, PB, 3, L"Fetch and display DSS image", ICON(dss), T_DSS, NULL},

    /* top bar is for "what" */
    GAP(TTB),
    {TTB, TB, 3, L"Toggle coordinate grid underlay matching display mode, or Off", ICON(grid), T_GRID, NULL},
    {TTB, TB, 3, L"Toggle horizon line and cutoff (if Alt/Az mode) off or restore", ICON(horizon), T_HORIZON, NULL},
    {TTB, TB, 3, L"Toggle constellations graphics and names off or restore", ICON(constel), T_CONSTEL, NULL},
    {TTB, TB, 3, L"Toggle object names off or restore", ICON(names), T_NAMES, NULL},
    {TTB, TB, 3, L"Toggle magnitude key on or off", ICON(magscale), T_MAGSCALE, NULL},
    {TTB, TB, 3, L"Turn Equatorial, Ecliptic and Galactic planes on or off", ICON(planes), T_PLANES, NULL},
    GAP(TTB),
    {TTB, TB, 3, L"Toggle Solar System objects on or off", ICON(solsys), T_TYPES, NULL},
    {TTB, TB, 3, L"Toggle Clusters on or off", ICON(clusters), T_CLASSES, "COU"},
    {TTB, TB, 3, L"Toggle Galaxies on or off", ICON(galaxies), T_CLASSES, "GHA"},
    {TTB, TB, 3, L"Toggle Nebulae on or off", ICON(nebulae), T_CLASSES, "NFKP"},
    {TTB, TB, 3, L"Toggle Other types on or off", ICON(other), T_CLASSES, "QLJYR"},
    {TTB, TB, 3, L"Toggle Stars on or off", ICON(stars), T_CLASSES, "SBDMVT"},
    {TTB, TB, 3, L"Toggle automatic Field Star loading and display on or off", ICON(fstars), T_FSTARS, NULL},
    {TTB, LB, 0, NULL, ICON(what), T_NONE, NULL},

    /* left bar is for "how" */
    GAP(LTB),
    {LTB, PB, 3, L"Set all magnitude limits one fainter", ICON(brighter), T_BRIGHTER, NULL},
    {LTB, PB, 3, L"Set all magnitude limits one brighter", ICON(dimmer), T_DIMMER, NULL},
    {LTB, TB, 3, L"Toggle automatic magnitude control on or off", ICON(automag), T_AUTOMAG, NULL},
    {LTB, TB, 1, L"3d Monument image view", ICON2(monument), T_MONUMENT, NULL},
    {LTB, TB, 1, L"Brightness and Contrast control", ICON2(contrast), T_CONTRAST, NULL},
    GAP(LTB),
    {LTB, PB, 2, L"Toggle between Alt-Az and RA-Dec orientation", ICON2(orient), T_ORIENT, NULL},
    {LTB, TB, 2, L"Set Spherical projection mode", ICON2(sph), T_SPH, NULL},
    {LTB, TB, 2, L"Set Cylindrical projection mode", ICON2(cyl), T_CYL, NULL},
    {LTB, TB, 3, L"Flip Left/Right", ICON(fliplr), T_FLIPLR, NULL},
    {LTB, TB, 3, L"Flip Top/Bottom", ICON(fliptb), T_FLIPTB, NULL},
    {LTB, LB, 0, NULL, ICON(how), T_NONE, NULL},

    /* right bar is "where" */
    {RTB, TB, 3, L"Toggle live report in corners", ICON(report), T_REPORT, NULL},
    GAP(RTB),
    {RTB, PB, 0, L"Zoom in so selected region expands to fill the window", ICON2(zoomin), T_ZOOMIN, NULL},
    {RTB, PB, 0, L"Undo last Zoom", ICON2(unzoom), T_UNZOOM, NULL},
    {RTB, TB, 3, L"Draw region of interest", ICON2(roi), T_ROI, NULL},
    GAP(RTB),
    {RTB, TB, 1, L"Enable magnifying glass", ICON2(glass), T_GLASS, NULL},
    {RTB, TB, 1, L"Climb gradient to max", ICON2(snap), T_SNAP, NULL},
    {RTB, TB, 1, L"Plot along a cross-sectional slice", ICON2(slice), T_SLICE, NULL},
    {RTB, TB, 1, L"Measure and compare star brightness", ICON2(gauss), T_GAUSS, NULL},
    {RTB, LB, 0, NULL, ICON(where), T_NONE, NULL},
};
const int NITEMS = (int)(sizeof(items)/sizeof(items[0]));

const ObjType_t sstypes[] = {ELLIPTICAL, HYPERBOLIC, PARABOLIC, PLANET, EARTHSAT};

} // namespace

/* svtb_create */
void
SkyWin::makeTools ()
{
	int len[3] = {0, 0, 0};

	for (int i = 0; i < NITEMS; i++) {
	    const Item &it = items[i];
	    win32::PixmapButtonArgs a;
	    a.kind = it.kind;
	    a.width = it.w;
	    a.height = it.h;
	    a.bits = it.bits;
	    a.insensitive = it.insbits;
	    a.tip = it.tip;
	    tools.push_back (win32::createPixmapButton (hwnd, SK_TOOL0 + i, a));
	    SIZE z = win32::pixmapButtonSize (tools.back());
	    int &across = it.where == TTB ? tbh : it.where == LTB ? lbw : rbw;
	    across = std::max (across, (int)(it.where == TTB ? z.cy : z.cx));
	    len[it.where] += (int)(it.where == TTB ? z.cx : z.cy);
	}
	minh = std::max (len[LTB], len[RTB]);
}

/* the bars around what is between them; h: where the left and the right one end */
void
SkyWin::layTools (int w, int h)
{
	int at[3] = {0, tbh, tbh};
	HDWP d = BeginDeferWindowPos (NITEMS);

	for (int i = 0; i < NITEMS && d; i++) {
	    const Item &it = items[i];
	    SIZE z = win32::pixmapButtonSize (tools[(size_t)i]);
	    int x, y;
	    if (it.where == TTB) {
		x = at[TTB];
		y = (tbh - (int)z.cy)/2;
	    } else {
		int bw = it.where == LTB ? lbw : rbw;
		x = (it.where == LTB ? 0 : w - rbw) + (bw - (int)z.cx)/2;
		y = at[it.where];
	    }
	    at[it.where] += (int)(it.where == TTB ? z.cx : z.cy);
	    /* one that would reach into the scales' labels is left out: the window is too small */
	    UINT f = it.where != TTB && at[it.where] > h ? SWP_HIDEWINDOW : SWP_SHOWWINDOW;
	    d = DeferWindowPos (d, tools[(size_t)i], NULL, x, y, z.cx, z.cy, SWP_NOZORDER | SWP_NOACTIVATE | f);
	}
	if (d)
	    EndDeferWindowPos (d);
}

/* svtb_sync, svtb_updateCTTT, svtb_imMode, svtb_zoomok, svtb_unzoomok */
void
SkyWin::fillTools ()
{
	for (int i = 0; i < NITEMS; i++) {
	    const Item &it = items[i];
	    HWND b = tools[(size_t)i];
	    bool on = false;
	    switch (it.what) {
	    case T_GRID: on = s->want_grid; break;
	    case T_HORIZON: on = s->want_hznmap; break;
	    case T_CONSTEL: on = s->want_conb || s->want_conf || s->want_conn || s->want_cona; break;
	    case T_NAMES: on = s->lblflags[SVL_ST] || s->lblflags[SVL_FS] || s->lblflags[SVL_SS] || s->lblflags[SVL_DS]; break;
	    case T_MAGSCALE: on = s->want_magscale; break;
	    case T_PLANES: on = s->want_eq || s->want_ec || s->want_ga; break;
	    case T_TYPES:			/* set if any are */
		for (ObjType_t t : sstypes)
		    on = on || s->F.type_table[(int)t];
		break;
	    case T_CLASSES:
		for (const char *c = it.ct; *c; c++)
		    on = on || s->F.fclass_table[(int)*c];
		break;
	    case T_FSTARS: on = s->want_fs; break;
	    case T_AUTOMAG: on = s->want_automag; break;
	    case T_SPH: on = !s->cyl_proj; break;
	    case T_CYL: on = s->cyl_proj; break;
	    case T_FLIPLR: on = s->flip_lr; break;
	    case T_FLIPTB: on = s->flip_tb; break;
	    case T_REPORT: on = s->want_report; break;
	    case T_ROI: on = roi; break;
	    case T_MONUMENT: on = s->img.monument; break;
	    case T_CONTRAST: on = tcontrast; break;
	    case T_GLASS: on = tglass; break;
	    case T_SNAP: on = tsnap; break;
	    case T_SLICE: on = tslice; break;
	    case T_GAUSS: on = tgauss; break;
	    default: break;
	    }
	    if (it.kind == TB && win32::pixmapButtonIsSet (b) != on)
		win32::pixmapButtonSet (b, on);
	    if (it.kind != LB) {
		bool en = it.what == T_ZOOMIN ? s->zoomok : it.what == T_UNZOOM ? s->unzoomok() : (it.igonly & (s->imon ? 1 : 2)) != 0;
		if ((IsWindowEnabled (b) != FALSE) != en)
		    EnableWindow (b, en);
	    }
	}
}

/* a button was used: their callbacks */
void
SkyWin::tool (int i)
{
	if (i < 0 || i >= NITEMS)
	    return;
	const Item &it = items[i];
	const bool set = it.kind == TB && win32::pixmapButtonIsSet (tools[(size_t)i]);
	auto option = [this] (int *p, int v) {
	    *p = v;
	    busy ([this, p] () { s->option (p); });
	};

	switch (it.what) {
	case T_DSS:
	    dssGet();
	    break;
	case T_GRID: busy ([this] () { s->tb_grid(); }); break;
	case T_HORIZON: option (&s->want_hznmap, set); break;
	case T_CONSTEL: busy ([this, set] () { s->tb_constel (set); }); break;
	case T_NAMES: busy ([this, set] () { s->tb_names (set); }); break;
	case T_MAGSCALE: option (&s->want_magscale, set); break;
	case T_PLANES: busy ([this, set] () { s->tb_planes (set); }); break;
	case T_TYPES:			/* svtb_tt_cb */
	    for (ObjType_t t : sstypes)
		s->F.type_table[(int)t] = set;
	    busy ([this] () { s->all(); });
	    break;
	case T_CLASSES:			/* svtb_ct_cb */
	    for (const char *c = it.ct; *c; c++) {
		s->F.fclass_table[(int)*c] = set;
		if (*c == 'B')
		    s->F.type_table[BINARYSTAR] = set;
	    }
	    busy ([this] () { s->all(); });
	    break;
	case T_FSTARS: option (&s->want_fs, set); break;
	case T_BRIGHTER: busy ([this] () { s->dimmer (1); }); break;
	case T_DIMMER: busy ([this] () { s->dimmer (-1); }); break;
	case T_AUTOMAG: option (&s->want_automag, set); break;
	case T_ORIENT: busy ([this] () { s->set_aa (!s->aa_mode); }); break;
	case T_SPH: busy ([this, set] () { s->set_cyl (!set); }); break;
	case T_CYL: busy ([this, set] () { s->set_cyl (set); }); break;
	case T_FLIPLR: option (&s->flip_lr, set); break;
	case T_FLIPTB: option (&s->flip_tb, set); break;
	case T_REPORT: option (&s->want_report, set); break;
	case T_ZOOMIN: busy ([this] () { (void) s->zoomin(); }); break;
	case T_UNZOOM: busy ([this] () { s->unzoom(); }); break;
	case T_ROI: imToolbar (S_ROI, set); break;
	case T_MONUMENT:
	    s->img.monument = set;
	    if (s->imon)
		busy ([this] () { s->im_show(); });
	    break;
	case T_CONTRAST: imToolbar (S_CONTRAST, set); break;
	case T_GLASS: imToolbar (S_GLASS, set); break;
	case T_SNAP: tsnap = set; break;
	case T_SLICE: imToolbar (S_SLICE, set); break;
	case T_GAUSS: imToolbar (S_GAUSS, set); break;
	default: break;
	}
}
