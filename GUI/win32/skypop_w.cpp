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
/* skypop_w.cpp: what button 3 shows in the Sky View of the Windows interface (sv_popup, sv_pu_*_cb of
 * GUI/xephem/skyviewmenu3.cpp) and the binary system's window (skybinary.cpp).  57, requested by
 * Forrest Cowcat.
 */

#include "w32.h"	/* first: see there */
#include "net.h"
#include "telwin_w.h"	/* 68 */

#include <string.h>

#include <algorithm>

#include "datatable.h"
#include "datawins_w.h"
#include "db.h"
#include "egg_w.h"
#include "eyeps_w.h"
#include "favs_w.h"
#include "host.h"
#include "mainmodel.h"
#include "preferences.h"
#include "skybin_w.h"
#include "skyview.h"
#include "xedata.h"
#include "printwin_w.h"
#include "skywin_w.h"
#include "toolwin_w.h"

using namespace cowkit::motif;

namespace {

enum { PU_AIM = 1, PU_LLABEL, PU_RLABEL, PU_PEYEP, PU_DEYEP, PU_FAV, PU_LOG, PU_GAL, PU_ORBIT, PU_EGG, PU_NEWTRAIL, PU_TRAIL, PU_TRACK, PU_REFMAG, PU_GOTO,
    PU_ZOOM = 100 };

/* the zoom-in ratios, in tenths */
const int zooms[] = {20, 50, 100, 5, 2, 1};

template <class... A> std::string
str (const char *fmt, A... a)
{
	char buf[256];

	snprintf (buf, sizeof(buf), fmt, a...);
	return (buf);
}

enum { BS_CLOSE = 10, BS_PRINT, BS_HELP };

} // namespace

/* sv_pick */
void
SkyWin::pick (int wx, int wy)
{
	SkyScene::Pick p = s->pick (wx, wy);

	skyPopup (wx, wy, p.op, p.op ? NULL : p.tsp);
}

/* sv_popup, and what the choice does */
void
SkyWin::skyPopup (int wx, int wy, Obj *op, TSky *tsp)
{
	Now *np = &mainmodel().now;
	SkyScene::TrailObj *top = NULL;
	Obj *base;			/* pu.op: the database's */
	Obj anon;
	double jd = np->n_mjd;
	bool noobj = false, llabel = false, rlabel = false, track = false, trailon = false;
	char buf[128];
	std::vector<ViewPopLine> l;

	if (tsp) {
	    op = &tsp->o;
	    top = s->tobj_find (op);
	    if (!top)
		return;
	    jd = tsp->trts.t;
	    llabel = (tsp->flags & OBJF_LLABEL) != 0;
	    rlabel = (tsp->flags & OBJF_RLABEL) != 0;
	    track = top->op == s->track_op;
	    trailon = true;
	    base = top->op;
	} else if (op) {
	    top = s->tobj_find (op);
	    llabel = (op->o_flags & OBJF_LLABEL) != 0;
	    rlabel = (op->o_flags & OBJF_RLABEL) != 0;
	    track = op == s->track_op;
	    trailon = top && top->on;
	    base = op;
	} else {
	    /* nothing: the place */
	    double altdec, azra, a, z, ra, dec;
	    if (!s->unloc (wx, wy, &altdec, &azra))
		return;	/* outside the window */
	    svv_fullwhere (np, altdec, azra, s->aa_mode, &a, &z, &ra, &dec);
	    memset (&anon, 0, sizeof(anon));
	    anon.o_type = FIXED;
	    strcpy (anon.o_name, "Anonymous");
	    anon.f_RA = (float)ra;
	    anon.f_dec = (float)dec;
	    anon.f_epoch = (float)(np->n_epoch == EOD ? np->n_mjd : np->n_epoch);
	    anon.s_ra = (float)ra;
	    anon.s_dec = (float)dec;
	    anon.s_az = (float)z;
	    anon.s_alt = (float)a;
	    base = op = &anon;
	    noobj = true;
	}
	const bool binary = !noobj && is_type (op, BINARYSTARM);
	if (binary) {
	    op->b_2compute = 1;
	    obj_cir (np, op);
	}

	auto add = [&l] (const std::string &t, int id, const char *tip, int checked = -1) {
	    l.push_back (ViewPopLine {t, id, checked, {}, tip});
	};
	auto val = [] (const char *name, const std::string &v, const char *tip) {
	    return (ViewPopLine {std::string (name) + ":\t" + v, 0, -1, {}, tip});
	};

	/* the names (sv_punames), what it is */
	if (!noobj) {
	    DupName *dnp;
	    int ndn = db_dups (&dnp), nn = 0;
	    std::vector<ViewPopLine> alt;
	    for (int i = 0; i < ndn; i++)
		if (dnp[i].op == op) {
		    nn++;
		    if (strcmp (dnp[i].nm, op->o_name))
			alt.push_back (ViewPopLine {dnp[i].nm, 0, -1, {}, "Object name and alternates"});
		}
	    if (nn <= 1)
		alt.clear();
	    l.push_back (ViewPopLine {op->o_name[0] ? op->o_name : " ", 0, -1, alt, "Object name"});
	    add (obj_description (op), 0, "Object classification");
	    add ("", 0, NULL);
	}

	add ("Center", PU_AIM, "Center the Sky View at this location");
	{
	    std::vector<ViewPopLine> z;
	    for (int f : zooms)
		z.push_back (ViewPopLine {f >= 10 ? str ("Zoom in %dX", f/10) : str ("Zoom out %dX", 10/f), PU_ZOOM + f, -1, {},
							"Center at this location and zoom in or out"});
	    l.push_back (ViewPopLine {"Center + Zoom", 0, -1, z, NULL});
	}
	if (!noobj)
	    l.push_back (ViewPopLine {"Persistent Label", 0, -1, {
		{"on Left", PU_LLABEL, llabel, {}, "Label with name to the left of the symbol"},
		{"on Right", PU_RLABEL, rlabel, {}, "Label with name to the right of the symbol"}}, NULL});
	add ("Place eyepiece", PU_PEYEP, "Drop an eyepiece centered at this location");
	const double eaz = s->aa_mode ? op->s_az : op->s_ra, ealt = s->aa_mode ? op->s_alt : op->s_dec;
	if (eyepieces().isOneHere (s->aa_mode != 0, eaz, ealt))
	    add ("Delete eyepiece", PU_DEYEP, "Delete the eyepiece covering this location");
	if (tel_on())				/* 68 */
	    add ("Telescope GoTo", PU_GOTO, "Inform telescope to slew to this location");
	if (!noobj && obslog_up() && !top)	/* 67; "!tsp" */
	    add ("Add to logbook", PU_LOG, "Set logbook to info about this object");
	if (!noobj && fav_already (op->o_name) < 0)
	    add ("Add to Favorites", PU_FAV, "Add this object to list of Favorites");
	if (!noobj && gallery_has (op))		/* 64 */
	    add ("Show in gallery", PU_GAL, "Display the gallery image of this object");
	if (binary)
	    add ("Show orbit...", PU_ORBIT, "Open window to display orbit of this binary system");
	/* the easter egg: see egg_w.cpp */
	if (!noobj && is_planet (base, SUN) && egg_available_w())
	    add ("Play Endless Sun - Forrest Cowcat", PU_EGG, "Easter egg: a trance track about the Sun");
	if (!noobj) {
	    add (top ? "Change Trail..." : "Create Trail...", PU_NEWTRAIL, "Create (or change) a time-sequence trail for this object");
	    if (top)
		add ("Trail", PU_TRAIL, "Whether to display an existing trail for this object", trailon);
	    add ("Track", PU_TRACK, "Keep this object centered after each Main Update", track);
	}
	add ("", 0, NULL);

	if (!noobj) {
	    /* show in preferred zone to match rise/set */
	    double tzjd = pref_get(PREF_ZONE) == PREF_UTCTZ ? jd : jd - np->n_tz/24;
	    fs_date (buf, pref_get(PREF_DATE_FORMAT), mjd_day(tzjd));
	    l.push_back (val ("Date", buf, "Date of this information, as per time zone Pref"));
	    fs_time (buf, mjd_hr(tzjd));
	    l.push_back (val ("Time", buf, "Time of this information, as per time zone Pref"));
	}
	fs_ra (buf, op->s_ra);
	l.push_back (val ("RA", buf, "RA of this location or object"));
	fs_prdec (buf, op->s_dec);
	l.push_back (val ("Dec", buf, "Declination of this location or object"));
	if (!noobj)
	    l.push_back (val ("Mag", str ("%.2f", get_mag(op)) + (binary ? str (",%.2f", op->b_2mag/MAGSCALE) : ""),
									"Nominal brightness"));
	if (!noobj && s->imon && tgauss && imtools && IsWindowVisible (imtools))
	    l.push_back (ViewPopLine {"New Photom ref", PU_REFMAG, -1, {}, "Define this object as the photometric reference"});

	/* sv_riset */
	{
	    static const struct { const char *name; int id; const char *tip; } rst[] = {
		{"Rise at", RSTIME_ID, "Rise time today, as per time zone Preference"},
		{"Trans at", TRTIME_ID, "Transit time today, as per time zone Preference"},
		{"Trans alt", TRALT_ID, "Transit altitude today"},
		{"Trans az", TRAZ_ID, "Transit azimuth today"},
		{"Set at", SETTIME_ID, "Set time today, as per time zone Preference"}};
	    Now n = *np;
	    n.n_mjd = jd;
	    RiseSet rs;
	    w_riset (&n, op, &rs);
	    std::vector<ViewPopLine> r;
	    for (const auto &c : rst) {
		DtCell o;
		dt_format (&n, op, &rs, c.id, db_basic (SUN), o);
		std::string v = o.s;
		v.erase (0, v.find_first_not_of (' ') == std::string::npos ? v.size() : v.find_first_not_of (' '));
		r.push_back (val (c.name, v, c.tip));
	    }
	    l.push_back (ViewPopLine {"Rise-Set", 0, -1, r, NULL});
	}

	if (!noobj) {
	    std::vector<ViewPopLine> m;
	    fs_pangle (buf, op->s_alt);
	    m.push_back (val ("Alt", buf, "Local altitude: angle above horizon"));
	    fs_pangle (buf, op->s_az);
	    m.push_back (val ("Az", buf, "Local azimuth: angle E of N"));
	    if (is_type (op, FIXEDM|BINARYSTARM) && op->f_spect[0]) {
		bool star = binary || strchr ("TBDMSV", op->f_class);
		std::string v = str ("%.*s", (int)sizeof(op->f_spect), op->f_spect);
		if (binary && op->b_2spect[0])
		    v += str (", %.*s", (int)sizeof(op->b_2spect), op->b_2spect);
		m.push_back (val (star ? "Spect" : "Type", v, "Spectral classification"));
	    }
	    const bool orbit = binary && op->b_nbp == 0;
	    if (orbit || (is_type (op, FIXEDM|PLANETM) && op->s_size > 0)) {
		double v = orbit ? op->b_bo.bo_sep : op->s_size;
		m.push_back (val (orbit ? "Sep" : "Size", v < 60 ? str ("%.1f\"", v) : v < 3600 ? str ("%.1f'", v/60.0) :
						str ("%.2f\260", v/3600.0), "Angular diameter or separation"));
	    }
	    if (orbit || (is_type (op, FIXEDM) && op->f_pa > 0))
		m.push_back (val ("PA", str ("%.0f\260 EofN", raddeg(orbit ? op->b_bo.bo_pa : get_pa(op))),
									"Position angle, degs E of N"));
	    if (is_type (op, EARTHSATM))
		m.push_back (val ("Sunlit", op->s_eclipsed ? "No" : "Yes", "Whether satellite is eclipsed or sunlit"));
	    l.push_back (ViewPopLine {"More info", 0, -1, m, NULL});
	}

	/* what op points to must stay: updates (new field stars, trails that go) wait */
	const int d = dbs;
	popping = true;
	missed = false;
	int id = popup (area, wx, wy, l);
	popping = false;
	struct Later {				/* an update that came meanwhile, after what was chosen */
	    SkyWin *w;
	    ~Later () { if (w->missed) w->update (NULL, 1); }
	} after {this};
	if (d != dbs)
	    return;		/* another database: the object is gone */

	/* sv_pu_activate_cb, sv_pu_zoom_cb, sv_pu_label_cb, sv_pu_trail_cb, sv_pu_track_cb */
	if (id >= PU_ZOOM) {
	    s->want_keeptelvis = 0;	/* turn off following remote inputs when told explicitly to point */
	    double fov = s->sv_vfov*10.0/(id - PU_ZOOM);
	    busy ([&] () { (void) s->mark (op, 1, 1, 0, 1, 0, fov); });
	    return;
	}
	switch (id) {
	case PU_AIM:
	    s->want_keeptelvis = 0;
	    busy ([&] () { (void) s->mark (op, 1, 1, 0, 1, 0, 0.0); });
	    break;
	case PU_LLABEL:
	case PU_RLABEL:
	    {
		unsigned char *f = tsp ? &tsp->flags : &base->o_flags;
		int side = id == PU_LLABEL ? OBJF_LLABEL : OBJF_RLABEL, oside = OBJF_LLABEL + OBJF_RLABEL - side;
		if (id == PU_LLABEL ? llabel : rlabel)
		    *f = (unsigned char)(*f & ~(side|OBJF_PERSLB));
		else
		    *f = (unsigned char)((*f | side | OBJF_PERSLB) & ~oside);
		busy ([this] () { s->all(); });
	    }
	    break;
	case PU_PEYEP:
	    eyepieces().add (s->aa_mode != 0, eaz, ealt);
	    s->want_eyep = 1;
	    fillEyep();
	    busy ([this] () { s->all(); });
	    break;
	case PU_DEYEP:
	    eyepieces().del (s->aa_mode != 0, eaz, ealt);
	    fillEyep();
	    busy ([this] () { s->all(); });
	    break;
	case PU_GOTO:			/* 68: TGOTO */
	    tel_goto (op);
	    addTel (op);
	    break;
	case PU_GAL:			/* 64 */
	    gallery_show (op);
	    break;
	case PU_LOG:			/* 67 */
	    obslog_set (op);
	    break;
	case PU_FAV:
	    fav_add (op);
	    break;
	case PU_REFMAG:			/* SETPHOTOMREF */
	    {
		double ix, iy;
		svv_win2im (s->view(), wx, wy, &ix, &iy);
		s->im_setRef (ix, iy, get_mag(op));
		show();
		s->im_dot (ix, iy, 5, 0);
		win32::drawingAreaShow (area);
	    }
	    break;
	case PU_ORBIT:
	    showBinary (op);
	    break;
	case PU_EGG:
	    egg_play_w();
	    break;
	case PU_NEWTRAIL:
	    tr_setup_w (hwnd, "xephem Sky Trail setup", base->o_name, tsp ? top->trs : s->trstate,
		[this, base] (TrTS *ts, TrState *sp) {
		    bool ok = false;
		    busy ([&] () { ok = s->mktrail (base, ts, sp); });
		    return (ok ? 0 : -1);
		});
	    break;
	case PU_TRAIL:
	    /* off: it will get discarded at the next update if it's still off */
	    top->on = !trailon;
	    busy ([this] () { s->all(); });
	    break;
	case PU_TRACK:
	    s->track_op = track ? NULL : base;
	    if (track)
		show();
	    else
		busy ([this, base] () { (void) s->mark (base, 0, 0, 1, 1, 0, 0.0); });
	    break;
	}
}

/* svbs_manage: the binary system's window */
void
SkyWin::showBinary (Obj *op)
{
	binobj = *op;
	if (!bin) {
	    auto lay = [this] (int w, int h) {
		int bh = 26, m = 8, mh = h - bh - 3*m, hw = (w - 3*m)/2;
		int tw = 32*binchw + GetSystemMetrics (SM_CXVSCROLL);	/* the table's widest line */
		if (hw < tw)
		    hw = (std::max)(120, w - 3*m - tw);
		MoveWindow (binarea, m, m, hw, mh, TRUE);
		MoveWindow (bintext, 2*m + hw, m, w - hw - 3*m, mh, TRUE);
		for (int i = 0; i < 3; i++)
		    MoveWindow (GetDlgItem (bin, BS_CLOSE + i), w*(1 + i*4)/13, h - bh - m, w*3/13, bh, TRUE);
	    };
	    bin = dialog ("xephem Binary system map", "BinaryStar", vr_int ({"BinaryStar", "width"}, 700),
									vr_int ({"BinaryStar", "height"}, 380),
		[this, lay] (HWND, UINT m, WPARAM w, LPARAM l, bool &done) -> LRESULT {
		    if (m == WM_SIZE && bintext && w != SIZE_MINIMIZED)
			lay (LOWORD (l), HIWORD (l));
		    else if (m == WM_COMMAND && HIWORD (w) == BN_CLICKED) {
			done = true;
			switch (LOWORD (w)) {
			case BS_CLOSE: case IDCANCEL: ShowWindow (bin, SW_HIDE); break;
			case BS_PRINT:		/* 67 */
			    print_ask ("Binary system map", [this] (PSOut &out) {
				Now now = mainmodel().now;
				skb_print (&now, binobj, bincv, out);
			    }, [this] () { return (IsWindowVisible (bin) != 0); }, "Binary system map must be open to print.");
			    break;
			}
		    }
		    return (0);
		});
	    SetWindowLongPtrW (bin, GWL_STYLE, GetWindowLongPtrW (bin, GWL_STYLE) | WS_THICKFRAME);
	    win32::DrawingAreaCallbacks cb;
	    cb.resize = [this] (int, int) { drawBinary(); };
	    binarea = win32::createDrawingArea (bin, 9, &bincv, cb);
	    bintext = vw_control (bin, L"EDIT", "", WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL, 0, 0, 0, 0, 8, NULL);
	    SendMessageW (bintext, WM_SETFONT, (WPARAM)GetStockObject (ANSI_FIXED_FONT), FALSE);	/* a table */
	    HDC dc = GetDC (bintext);
	    TEXTMETRICW tm;
	    HGDIOBJ old = SelectObject (dc, GetStockObject (ANSI_FIXED_FONT));
	    if (GetTextMetricsW (dc, &tm))
		binchw = tm.tmAveCharWidth;
	    SelectObject (dc, old);
	    ReleaseDC (bintext, dc);
	    vw_control (bin, L"BUTTON", "Close", WS_TABSTOP, 0, 0, 0, 0, BS_CLOSE, "Close this window");
	    vw_control (bin, L"BUTTON", "Print", WS_TABSTOP, 0, 0, 0, 0, BS_PRINT, "Print this window");
	    vw_control (bin, L"BUTTON", "Help", WS_TABSTOP, 0, 0, 0, 0, BS_HELP, "More info about this window");
	    vw_help (bin, BS_HELP, "SkyView_binary");
	    RECT r;
	    GetClientRect (bin, &r);
	    lay (r.right, r.bottom);
	}
	drawBinary();
	up (bin);
}

/* bs_update */
void
SkyWin::drawBinary ()
{
	if (!bintext)
	    return;
	Now now = mainmodel().now;
	std::string t = skb_draw (&now, binobj, bincv), e;
	for (char c : t)
	    e += c == '\n' ? std::string ("\r\n") : std::string (1, c);
	vw_settext (bintext, e);
	win32::drawingAreaShow (binarea);
}

/* ---- 63: for the other windows ---- */

/* sv_point */
void
SkyWin::pointAt (Obj *op)
{
	if (!isUp() || !op || op->o_type == UNDEFOBJ)
	    return;
	/* turn off following remote inputs when told explicitly to point */
	s->want_keeptelvis = 0;
	busy ([this, op] () { (void) s->mark (op, 0, 1, 1, 1, 0, 0.0); });
}

/* sv_getcenter */
bool
SkyWin::center (int *aa, double *alt, double *az, double *ra, double *dec)
{
	if (!s)
	    return (false);
	svv_fullwhere (&mainmodel().now, s->sv_altdec, s->sv_azra, s->aa_mode, alt, az, ra, dec);
	*aa = s->aa_mode;
	return (true);
}

/* se_add, sv_all */
void
SkyWin::placeEyep (double azra, double altdec)
{
	eyepieces().add (s->aa_mode != 0, azra, altdec);
	s->want_eyep = 1;
	fillEyep();
	busy ([this] () { s->all(); });
}
