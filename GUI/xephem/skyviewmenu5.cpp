/* skyviewmenu5.cpp, part 5/5 of the original skyviewmenu.c:
 * background: grid, horizon, ecliptic, umbra, galactic, milky way, constellations, eyepieces
 */

#include "skyviewmenu_p.h"

/* [patched] 32: the background strokes are data/skydraw.cpp's drawing lists; sv_render plays one
 * back, doing the GC changes (hooks) on sv_gc, sv_strgc and sv_cnsgc.
 */
static void
sv_extents (void *arg, int font, int query, const char *str, int l, SVExtents &e)
{
	XFontStruct *fs = font == SVF_PF ? sv_pf : font == SVF_CF ? sv_cf : sv_gf;
	XCharStruct all;

	if (query)
	    XQueryTextExtents (XtD, fs->fid, str, l, &e.dir, &e.font_ascent, &e.font_descent,
									&all);
	else
	    XTextExtents (fs, str, l, &e.dir, &e.font_ascent, &e.font_descent, &all);
	e.lbearing = all.lbearing;
	e.rbearing = all.rbearing;
	e.width = all.width;
	e.ascent = all.ascent;
	e.descent = all.descent;
}

void
sv_drawinit (SVDraw &D, DrawList &dl)
{
	D.dl = &dl;
	D.extents = sv_extents;
	D.arg = NULL;
	D.want_conn = want_conn;
	D.want_cona = want_cona;
	D.want_conf = want_conf;
	for (int i = 0; i < SVG_NGCS; i++)
	    D.gcfont[i] = -1;
	/* [patched] 33 */
	D.want_aagrid = want_aagrid;
	D.want_gridlbl = want_gridlbl;
	D.want_autogrid = want_autogrid;
	D.want_clipping = want_clipping;
	D.si_on = si_ison();
	D.ps_drawing = XPSDrawing();
	D.eyep_is_sky = eyep_p == sky_p;
	D.grid_h[0] = D.grid_v[0] = '\0';
	D.grid_set = 0;
	D.hzn_n = hznNProfile;
	D.hzn_profile = hznProfile;
	D.hzn_alt = hznAlt;
	D.eyep = NULL;
	D.neyep = 0;
	D.largeyepr = NULL;
	D.neyepr = 0;
	D.have_ggc = sv_ggc != 0;	/* [patched] 36 */
	/* [patched] 39 */
	D.want_hznmap = want_hznmap;
	D.dateok = dateOK;
}

/* [patched] 33: the grid step text fields in and out of svd_grid */
static void
sv_gridin (SVDraw &D)
{
	char *str;

	str = XmTextFieldGetString (hgrid_w);
	snprintf (D.grid_h, sizeof(D.grid_h), "%s", str);
	XtFree (str);
	str = XmTextFieldGetString (vgrid_w);
	snprintf (D.grid_v, sizeof(D.grid_v), "%s", str);
	XtFree (str);
}

static void
sv_gridout (SVDraw &D)
{
	if (D.grid_set) {
	    XmTextFieldSetString (vgrid_w, D.grid_v);
	    XmTextFieldSetString (hgrid_w, D.grid_h);
	    gridStepLabel();
	}
}

static void
sv_draw_hook (const DLOp &op, Drawable win, void *arg)
{
	GC *gcs = (GC *)arg;
	GC gc = gcs[(int)op.d[0]];
	static const Pixel *pens[] = {&eq_p, &cnsbnd_p, &cnsfig_p, &cnsnam_p, &hzn_p, &annot_p,
								&eyep_p, &sky_p};

	switch (op.hook) {
	case SVH_FONT:
	    XSetFont (XtD, gc, ((int)op.d[1] == SVF_PF ? sv_pf : (int)op.d[1] == SVF_CF ? sv_cf :
								    sv_gf)->fid);
	    break;
	case SVH_FG:
	    if ((int)op.d[1] == SVP_WHITE)	/* [patched] 33 */
		XSetForeground (XtD, gc, WhitePixel(XtD, DefaultScreen(XtD)));
	    else if ((int)op.d[1] == SVP_BLACK)
		XSetForeground (XtD, gc, BlackPixel(XtD, DefaultScreen(XtD)));
	    else
		XSetForeground (XtD, gc, *pens[(int)op.d[1]]);
	    break;
	case SVH_LINE:
	    XSetLineAttributes (XtD, gc, (int)op.d[1],
			(int)op.d[2] == SV_DASHED ? LineOnOffDash : LineSolid, CapButt, JoinMiter);
	    break;
	case SVH_CNSDASH:
	    sv_set_dashed_cnsgc (XtD, (int)op.d[0]);
	    break;
	case SVH_ROTSTR: {	/* [patched] 33 */
	    std::string buf = op.text;
	    XPSRotDrawAlignedString (XtD, sv_rf, op.d[1], 1.0, win, gc, (int)op.d[2],
						(int)op.d[3], &buf[0], BCENTRE);
	    break;
	    }
	case SVH_GCFG: {	/* [patched] 36 */
	    XGCValues gcv;
	    (void) XGetGCValues (XtD, gcs[(int)op.d[1]], GCForeground, &gcv);
	    XSetForeground (XtD, gc, gcv.foreground);
	    break;
	    }
	case SVH_ELLIPSE: {
	    const std::vector<int> &e = op.pts;
	    if (op.d[1])
		XPSFillEllipse (XtD, win, gc, e[0], e[1], e[2], e[3], e[4], e[5], e[6]);
	    else
		XPSDrawEllipse (XtD, win, gc, e[0], e[1], e[2], e[3], e[4], e[5], e[6]);
	    break;
	    }
	case SVH_TRDRAW: {	/* [patched] 39: tobj_display_all's tr_draw() */
	    TrailObj *top = sv_trtop;
	    int i = (int)op.d[1] / 8, f = (int)op.d[1] % 8;
	    TrTS *tp = (f & 2) ? &top->sky[i].trts : NULL;
	    TrTS *ltp = (f & 4) ? &top->sky[0].trts : NULL;
	    tr_draw (XtD, win, gc, f & 1, TICKLEN, tp, ltp, &top->trs, (int)op.d[2], (int)op.d[3],
						(int)op.d[4], (int)op.d[5]);
	    break;
	    }
	}
}

/* [patched] 39: the TrailObj whose trail is being played back (SVH_TRDRAW) */
TrailObj *sv_trtop;

/* [patched] 35: sv_draw_obj's symbol cache, and the GCs it is given as numbers: SVG_GC,
 * SVG_STR and SVG_CNS are sv_gc, sv_strgc and sv_cnsgc, then each other GC seen gets the next
 * number (the per-colour object GCs); (GC)0 (just flushing) is -1.
 */
SVObjCache sv_objcache;
static std::vector<GC> sv_gctab;

int
sv_gcnum (GC gc)
{
	if (!gc)
	    return (-1);
	if (gc == sv_gc)
	    return (SVG_GC);
	if (gc == sv_strgc)
	    return (SVG_STR);
	if (gc == sv_cnsgc)
	    return (SVG_CNS);
	if (gc == sv_ggc)
	    return (SVG_GGC);	/* [patched] 36 */
	for (size_t i = 0; i < sv_gctab.size(); i++)
	    if (sv_gctab[i] == gc)
		return (SVG_NGCS + (int)i);
	sv_gctab.push_back (gc);
	return (SVG_NGCS + (int)sv_gctab.size() - 1);
}

/* play dl back on win with all the GCs sv_gcnum knows */
void
sv_render_objs (const DrawList &dl, Drawable win)
{
	std::vector<GC> gcs = {sv_gc, sv_strgc, sv_cnsgc, sv_ggc};
	DLXTarget t;

	gcs.insert (gcs.end(), sv_gctab.begin(), sv_gctab.end());
	t.dsp = XtD;
	t.win = win;
	t.gcs = gcs.data();
	t.lists = NULL;
	t.depth_w = svda_w;
	t.imgpix = NULL;
	t.imgbg = 0;
	t.hook = sv_draw_hook;
	t.hookarg = gcs.data();
	dl_render (dl, t);
}

/* play dl back on win; gc is SVG_GC's */
void
sv_render (const DrawList &dl, Drawable win, GC gc)
{
	GC gcs[SVG_NGCS] = {gc, sv_strgc, sv_cnsgc, sv_ggc};
	DLXTarget t;

	t.dsp = XtD;
	t.win = win;
	t.gcs = gcs;
	t.lists = NULL;
	t.depth_w = svda_w;
	t.imgpix = NULL;
	t.imgbg = 0;
	t.hook = sv_draw_hook;
	t.hookarg = gcs;
	dl_render (dl, t);
}

/* draw a nice grid, with labels */
void
draw_grid(Display * dsp, Window win, GC gc)
{
	/* [patched] 33: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	sv_gridin (D);
	svd_grid (sv_view(), mm_get_now(), D, SVG_GC);
	sv_gridout (D);
	sv_render (dl, win, gc);
}

/* draw the horizon map.
 */
void
draw_hznmap (Now * np, Display * dsp, Window win, GC gc)
{
	/* [patched] 33: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	svd_hznmap (sv_view(), mm_get_now(), D, SVG_GC);
	sv_render (dl, win, gc);
}

/* draw the horizon profile in any mode */
void
draw_hznProfile (Display * dsp, Window win, GC gc)
{
	/* [patched] 33: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	svd_hznProfile (sv_view(), mm_get_now(), D, SVG_GC);
	sv_render (dl, win, gc);
}

/* return whether op is visible with respect to horizon choices */
int
sv_hznOpOk (Obj *op)
{
	/* [patched] 39: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	return (svd_hznOpOk (D, op));
}

/* draw compass */
void
draw_compass (Display * dsp, Drawable win)
{
	/* [patched] 33: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	svd_compass (sv_view(), mm_get_now(), D);
	sv_render (dl, win, sv_gc);
}


/* draw the ecliptic */
void
draw_ecliptic(Now * np, Display * dsp, Window win, GC gc)
{
	/* [patched] 32: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	svd_ecliptic (sv_view(), np, D, SVG_GC);
	sv_render (dl, win, gc);
}

/* draw the [pe]numbra, and throw in the anti-solar point too */
void
draw_umbra(Now * np, Display * dsp, Window win, GC gc)
{
	/* [patched] 32: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	svd_umbra (sv_view(), np, D, SVG_GC);
	sv_render (dl, win, gc);
}

/* draw the equator */
void
draw_equator(Now * np, Display * dsp, Window win, GC gc)
{
	/* [patched] 32: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	svd_equator (sv_view(), np, D, SVG_GC);
	sv_render (dl, win, gc);
}

/* draw the galactic plane and poles */
void
draw_galactic(Now * np, Display * dsp, Window win, GC gc)
{
	/* [patched] 32: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	svd_galactic (sv_view(), np, D, SVG_GC);
	sv_render (dl, win, gc);
}

/* draw the Milky Way */
/* Pertti Paakkonen, Nov. 24, 2003 */
void
draw_milkyway(Now * np, Display * dsp, Window win, GC gc)
{
	/* [patched] 32: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	svd_milkyway (sv_view(), np, D, SVG_GC);
	sv_render (dl, win, gc);
}

/* draw the constellation lines */
void
draw_cnsbounds(Now * np, Display * dsp, Window win)
{
	/* [patched] 32: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	svd_cnsbounds (sv_view(), np, D);
	sv_render (dl, win, sv_gc);
}

/* given a segment, determine if wraps around in the cyl projection.
 * if so, return how far to wrap in each direction, or 0 if none.
 */
void
split_wrap (XSegment * sp, int * xwp, int * ywp)
{
	double scale = sv_h/sv_vfov;
	int diff;

	if (abs(diff = sp->x2 - sp->x1) > PI*scale)
	    *xwp = (int)floor((2*PI)*scale * (diff > 1 ? -1 : 1) + .5);
	else
	    *xwp = 0;

	if (abs(diff = sp->y2 - sp->y1) > 2*scale)
	    *ywp = (int)floor(PI*scale * (diff > 1 ? -1 : 1) + .5);
	else
	    *ywp = 0;
}

/* draw the constellation figures and/or names */
void
draw_cns(Now * np, Display * dsp, Window win)
{
	/* [patched] 32: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	svd_cns (sv_view(), np, D);
	sv_render (dl, win, sv_gc);
}

/* draw a label for an object that is located at [x,y] with symbol diam d.
 * the label consists OBJF_* in flags.
 * label may contain greek names with superscripts.
@param flags;	 mask of OBJF_{L,R,N,M,PERSLB}LABEL set 
@param x, y;	 center of object we are labeling, pixels 
@param d;		 diam of object we are labeling, pixels 
 */
void
draw_label (Window win, GC gc, Obj * op, int flags, int x, int y, int d)
{
	/* [patched] 36: data/skydraw.cpp (svd_label) */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	svd_label (D, sv_gcnum (gc), op, flags, x, y, d);
	sv_render_objs (dl, win);
}

/* draw all visible eyepieces */
void
draw_eyep (Display * dsp, Window win, GC gc)
{
	/* [patched] 33: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	D.neyep = se_getlist (&D.eyep);
	svd_eyep (sv_view(), mm_get_now(), D, SVG_GC);
	if (D.neyep) {
	    largeyepr = D.largeyepr;
	    neyepr = D.neyepr;
	}
	sv_render (dl, win, gc);
}

/* if a circular edge is showing clip, else just copy.
 * return 1 if any part MAY be visible, else 0.
@param x1, y1, x2, y2;		 original segment 
@param *cx1, *cy1, *cx2, *cy2;	 clipped segment 
 */ 
int
segisvis (int x1, int y1, int x2, int y2, int * cx1, int * cy1, int * cx2, int * cy2)
{
	/* [patched] 31: data/skyview.cpp */
	return (svv_segisvis (sv_view(), x1, y1, x2, y2, cx1, cy1, cx2, cy2));
}
