/* skyviewmenu_p.h: private declarations shared by skyviewmenu*.cpp. Nothing else should include this.
 * File-scope statics of the original skyviewmenu.c became C++17 inline variables in
 * namespace skyview, so same-named variables of other views stay separate.
 * Requested by Forrest Cowcat.
 */
#ifndef SKYVIEWMENU_P_H
#define SKYVIEWMENU_P_H

/* code code to manage the stuff on the sky view display.
 */

#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include <limits.h>
#include <unistd.h>

#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/cursorfont.h>
#include <Xm/Xm.h>
#include <Xm/Form.h>
#include <Xm/Frame.h>
#include <Xm/DrawingA.h>
#include <Xm/Label.h>
#include <Xm/PushB.h>
#include <Xm/CascadeB.h>
#include <Xm/RowColumn.h>
#include <Xm/ToggleB.h>
#include <Xm/Text.h>
#include <Xm/TextF.h>
#include <Xm/Scale.h>
#include <Xm/Separator.h>

#include "xephem.h"
#include "skyview.h"
#include "skydraw.h"
#include "drawlist_x.h"

namespace skyview {}
using namespace skyview;

namespace skyview {

/* we keep a linked-list of TrailObj's we want trails for. these in turn
 *   contain an array of TSky's for each location in the trail.
 * objects are added and controlled from the popup; we only ever actually
 *   discard an object if the whole db changes or it is off when we get an
 *   update.
 */
/* TSky: one point of a trail, in data/skydraw.h since 39 */
typedef struct _trailObj {
    struct _trailObj *ntop;	/* pointer to next, or NULL */
    int on;		/* turn trail on/off (discarded if off during update) */
    TrState trs;	/* general details of the trail setup */
    Obj *op;		/* pointer to actual db object being trailed */
    int nsky;		/* number of items in use within sky[] */
    TSky sky[1];	/* array of Objs (gotta love C :-) */
} TrailObj;
} // namespace

double x_angle (double ra, double dec, double pa);
SVView sv_view (void);	/* [patched] 31 */
void sv_drawinit (SVDraw &D, DrawList &dl);	/* [patched] 32 */
void sv_render (const DrawList &dl, Drawable win, GC gc);
extern SVObjCache sv_objcache;	/* [patched] 35 */
int sv_gcnum (GC gc);
void sv_render_objs (const DrawList &dl, Drawable win);
int sv_ano (double *ap, double *bp, int *xp, int *yp, int w2x, int arg);
int objdiam (Obj *op);
void sv_copy_sky (void);
void sv_create_svshell (void);
void sv_create_favmenu (Widget parent);
void sv_create_options (void);
void sv_create_op_lbl (Widget rc_w);
void sv_create_grid_option (Widget f_w);
void sv_closeopdialog_cb (Widget w, XtPointer client,XtPointer call);
void sv_opdialog_cb (Widget w, XtPointer client, XtPointer call);
void sv_close_cb (Widget w, XtPointer client, XtPointer call);
void sv_popdown_cb (Widget w, XtPointer client, XtPointer call);
void sv_help_cb (Widget w, XtPointer client, XtPointer call);
void sv_helpon_cb (Widget w, XtPointer client, XtPointer call);
void sv_aa_cb (Widget w, XtPointer client, XtPointer call);
void sv_cyl_cb (Widget w, XtPointer client, XtPointer call);
void sv_filter_cb (Widget w, XtPointer client, XtPointer call);
void sv_fits_cb (Widget w, XtPointer client, XtPointer call);
void sv_image_cb (Widget w, XtPointer client, XtPointer call);
void sv_registration_cb (Widget w, XtPointer client, XtPointer call);
void sv_wcs_cb (Widget w, XtPointer client, XtPointer call);
void sv_addframe_cb (Widget w, XtPointer client, XtPointer call);
void sv_gt_cb (Widget w, XtPointer client, XtPointer call);
void sv_tcp_cb (Widget w, XtPointer client, XtPointer call);
void sv_indi_cb (Widget w, XtPointer client, XtPointer call);
void sv_grid_cb (Widget w, XtPointer client, XtPointer call);
void sv_brs_cb (Widget w, XtPointer client, XtPointer call);
void sv_gridtf_cb (Widget w, XtPointer client, XtPointer call);
void sv_list_cb (Widget w, XtPointer client, XtPointer call);
void sv_mancoord_cb (Widget w, XtPointer client, XtPointer call);
void sv_print_cb (Widget w, XtPointer client, XtPointer call);
void sv_print (void);
void sv_ps_annotate (Now *np);
void sv_track_cb (Widget w, XtPointer client, XtPointer call);
void sv_set_fov (double fov);
void sv_da_exp_cb (Widget w, XtPointer client, XtPointer call);
void sv_resize (int neww, int newh);
void sv_pick (XEvent *ev, int wx, int wy);
void sv_da_ptr_eh (Widget w, XtPointer client, XEvent *ev,
    Boolean *continue_to_dispatch);
void sv_scale_cb (Widget w, XtPointer client, XtPointer call);
void sv_lbln_cb (Widget w, XtPointer client, XtPointer call);
void sv_lblm_cb (Widget w, XtPointer client, XtPointer call);
void sv_option_cb (Widget w, XtPointer client, XtPointer call);
void sv_eyep_cb (Widget w, XtPointer client, XtPointer call);
void sv_altdecsc_cb (Widget w, XtPointer client, XtPointer call);
void sv_fovsc_cb (Widget w, XtPointer client, XtPointer call);
void sv_faving_cb (Widget wid, XtPointer client, XtPointer call);
void sv_fav_cb (Widget w, XtPointer client, XtPointer call);
void sv_bsmap_cb (Widget w, XtPointer client, XtPointer call);
void sv_loadcnsfigs_cb (Widget w, XtPointer client, XtPointer call);
void sv_popup (XEvent *ev, Obj *op, TSky *tsp);
void sv_punames (Obj *op);
void sv_riset (Now *np, Obj *op);
void sv_create_popup (void);
void sv_magscale (Display *dsp, Window win);
void sv_create_zoomcascade (Widget pd_w);
void sv_create_labellr (Widget pd_w);
void sv_pu_activate_cb (Widget w, XtPointer client, XtPointer call);
void sv_pu_zoom_cb (Widget w, XtPointer client, XtPointer call);
void sv_pu_trail_cb (Widget wid, XtPointer client, XtPointer call);
void sv_pu_label_cb (Widget wid, XtPointer client, XtPointer call);
void sv_pu_track_cb (Widget wid, XtPointer client, XtPointer call);
void sv_telpd_cb (Widget wid, XtPointer client, XtPointer call);
void sv_dtelpd_cb (Widget wid, XtPointer client, XtPointer call);
void sv_etelpd_cb (Widget wid, XtPointer client, XtPointer call);
void sv_addtelpd (Obj *op);
void sv_erasetelpd (void);
void sv_read_scale (int which);
void sv_set_scale (int which, int cutzoom);
void sv_erase_report_coords (void);
void sv_draw_report_coords (int new_, int sep, int winx, int winy,
    double altdec, double azra);
void sv_drawtm (Display *dsp, Window win, int x, int y);
void sv_drawm (Display *dsp, Window win, int x, int y);
int sv_mark (Obj *op, int in_center, int out_center, int mark,
    int msg, int use_window, double newfov);
void sv_set_dashed_cnsgc (Display *dsp, int dashed);
void sv_win2im (int wx, int wy, double *ix, double *yp);
void svtb_sync (void);
void tobj_rmoff (void);
void tobj_rmobj (Obj *op);
TrailObj *tobj_addobj (Obj *op, int nsky);
void tobj_newdb (void);
TrailObj *tobj_find (Obj *op);
void tobj_display_all (void);
void aatwarn_msg (void);
int sv_mktrail (TrTS ts[], TrState *statep, XtPointer client);
int sv_dbobjloc (Obj *op, int *xp, int *yp, int *dp);
int sv_trailobjloc (TSky *tsp, int *xp, int *yp);
int sv_precheck (Obj *op);
extern TrailObj *sv_trtop;	/* [patched] 39 */
int sv_onscrn (Now *np, Obj *op);
int sv_loc (double altdec, double azra, int *xp, int *yp);
int sv_unloc (int x, int y, double *altdecp, double *azrap);
void sv_fullwhere (Now *np, double altdec, double azra, int aa,
    double *altp, double *azp, double *rap, double *decp);
void draw_hznmap (Now *np, Display *dsp, Window win, GC gc);
void draw_hznProfile (Display *dsp, Window win, GC gc);
void draw_compass (Display *dsp, Drawable win);
void draw_ecliptic (Now *np, Display *dsp, Window win, GC gc);
void draw_umbra (Now *np, Display *dsp, Window win, GC gc);
void draw_equator (Now *np, Display *dsp, Window win, GC gc);
void draw_galactic (Now *np, Display *dsp, Window win, GC gc);
void split_wrap (XSegment *sp, int *xwp, int *ywp);
void draw_milkyway (Now *np, Display *dsp, Window win, GC gc);
void draw_cnsbounds (Now *np, Display *dsp, Window win);
void draw_cns (Now *np, Display *dsp, Window win);
void draw_grid (Display *dsp, Window win, GC gc);
void draw_allobjs (Display *dsp, Drawable win);
void draw_label (Window win, GC gc, Obj *op, int flags, int x, int y,
    int d);
void load_deffig (Widget om);
void gridStepLabel (void);
void draw_eyep (Display *dsp, Window win, GC gc);
void setImFOVScales (FImage *fip);
void objGC(Obj *op, int d, GC *gcp);
void sv_mk_gcs (void);
int segisvis (int x1, int y1, int x2, int y2,
    int *cx1, int *cy1, int *cx2, int *cy2);
void chkFS_to (XtPointer client, XtIntervalId *id);

#define	MAXGRID		20	/* max grid lines each dimension */
#define	GMARG		20	/* min margin of grid label from edge */
#define	NGSEGS		3	/* piecewise segments per grid arc */
#define	NHZNSEG		360	/* number of horizon map segments */
#define	EQ_NON		3	/* dots on in equator line pattern */
#define	EQ_NOFF		6	/* dots off in equator line pattern */
#define	ECL_NON		2	/* dots on in ecliptic line pattern */
#define	ECL_NOFF	2	/* dots off in ecliptic line pattern */
#define	GAL_NON		1	/* dots on in galaxy plane line pattern */
#define	GAL_NOFF	4	/* dots off in galaxy plane line pattern */
#define	GAL_W		5	/* half-width of galactic pole X */
#define	MARKR		20	/* pointer marker half-width, pixels */
#define	TICKLEN		2	/* length of trail tickmarks, pixels */
#define	MINEPR		1	/* minimum eyepiece radius we'll draw, pixels */
#define	MIND		5	/* min diam for non-star non-planet symbols*/
#define MAXBRLBLS       100	/* max number of brightest objects we label */
#define	MAGBOXN		6	/* number of mag steps to show in box */
#define	FOV_STEP	5	/* FOV min and step size, arc mins */
#define	MAXPMOK		30	/* min days for fs reload (Barnard's ~ 1"/mo) */
#define	FSTO		1000	/* field star load timer, ms */
#define	MAXFSFOV	30.0	/* max fov we ever load field stars, degs */
#define	ASR		4	/* anti-solar marker radius, pixels */
#define	TBORD		4	/* tracking border from edge, pixels */
#define	UDLRF		8	/* up/dn/lf/rt toolbar motion fraction */
#define	LOSTBSZ		10	/* Label option TB and Scale size */
#define	MAXXW		16000	/* max X Win pos (SHRT_MAX broke XFree 4.2.0) */
#define	PUTW		10	/* popup line title width */
#define SCROLL_WHEEL_ZOOM 1.1   /* factor by which scrollwheel affects FOV */
namespace skyview {

inline char telAnon[] = "Anonymous";	/* name used for anon (pure loc) objs */
inline char cns_suffix[] = ".csf";	/* constellation figure file suffix */
inline char cns_ffres[] = "CnsFigFile";
} // namespace	/* resource with default cons figures */

extern Widget svshell_w;
namespace skyview {		/* main sky view shell */
inline Widget svda_w;		/* sky view drawing area */
inline Widget svops_w;		/* main options dialog */
inline Widget fov_w, altdec_w, azra_w;	/* scale widgets ... */
inline Widget fovl_w, altdecl_w, azral_w; /*   ... and their labels */
inline Widget hgrid_w, vgrid_w;	/* h and v grid spacing TF */
inline Widget hgridl_w, vgridl_w;	/* h and v grid spacing labels */
inline Widget grid_w;		/* want grid TB */
inline Widget autogrid_w;	/* want auto grid spacing TB */
inline Widget gridlbl_w;	/* want grid labels TB */
inline Widget aagrid_w;		/* want AA grid TB */
inline Widget naagrid_w;	/* notwant AA grid TB */
inline Widget aa_w, rad_w;	/* altaz/radec toggle buttons */
inline Widget sph_w, cyl_w;	/* spherical/cylindrical toggle buttons */
inline Widget fliplr_w, fliptb_w;	/* orientation TBs */
inline Widget conn_w;		/* constellation name TB */
inline Widget conf_w;		/* constellation fig TB */
inline Widget conb_w, cona_w;	/* constellation boundry and abbr TBs */
inline Widget justd_w;		/* justdots TB */
inline Widget eclip_w, galac_w, eq_w;	/* eclip, galactic, equator TBs */
inline Widget dt_w;		/* the date/time stamp label widget */
inline Widget fovimg_w;		/* image aspect PB */
inline Widget keeptelvis_w;	/* TB whether to keep tel marker visible */
inline Pixmap sv_pm;		/* off-screen pixmap we *really* draw */
inline XFontStruct *sv_tf;	/* font for the tracking coord display*/
inline XFontStruct *sv_pf;	/* font for all object labels */
inline XFontStruct *sv_gf;	/* greek font */
inline XFontStruct *sv_cf;	/* constellation names font */
inline XFontStruct *sv_rf;	/* grid font */
inline GC sv_ggc;		/* greek gc */
inline Pixmap trk_pm;		/* used to draw track info smoothly */
inline unsigned int trk_w, trk_h;	/* size of trk_pm, iff trk_pm */

/* pixels and GCs
 */
inline Pixel annot_p;		/* annotation color */
inline Pixel bg_p;		/* background color */
inline Pixel cnsfig_p;		/* constellation figures color */
inline Pixel cnsbnd_p;		/* constellation boundaries color */
inline Pixel cnsnam_p;		/* constellation name color */
inline Pixel sky_p;		/* sky background color */
inline Pixel hzn_p;		/* horizon profile color */
inline Pixel grid_p;		/* grid color */
inline Pixel eq_p;		/* equator color */
inline Pixel mw_p;		/* milky way color */
inline GC sv_gc;		/* the default GC */
inline GC sv_tmgc;		/* gc for transient window marker */
inline GC sv_cnsgc;		/* the GC for constellations */
inline GC sv_strgc;		/* gc for use in drawing text */
inline GC zm_xorgc;		/* gc for zoom box */
inline GC dimgc;		/* gray for small tiny stars */

inline int aa_mode = -1;	/* 1 for alt/az or 0 for ra/dec */
inline int cyl_proj = -1;	/* 1 for cylindrical proj or 0 for spherical */
inline double sv_altdec;	/* view center alt or dec, rads */
inline double sv_azra;		/* view center az or ra, rads */
inline double sv_vfov;		/* vertical field of view, rads */
inline double sv_hfov;		/* horizontal field of view, rads */
inline double sv_dfov;		/* diagonal field of view, rads */
inline int sv_w, sv_h;		/* size of svda_w, pixels */
inline int justdots;		/* set when only want to use dots on the map */
inline int want_livedrag;	/* set when want live dragging */
inline int flip_lr;		/* set when want to flip left/right */
inline int flip_tb;		/* set when want to flip top/bottom */
inline int want_ec;		/* set when want to see the ecliptic */
inline int want_eq;		/* set when want to see the equator */
inline int want_ga;		/* set when want to see galactic poles and eq*/
inline int want_hznmap;		/* set when want to see horizon map */
inline int want_clipping;	/* set when not want to see objects below horizon */
inline int want_conb;		/* set when want to see the constel boundaries*/
inline int want_conf;		/* set when want to see the constel figures */
inline int want_conn;		/* set when want to see the constel names */
inline int want_cona;		/* set when want to see the constel abbrevs */
inline int want_eyep;		/* set when want to see eyepieces */
inline int want_grid;		/* set when we want to draw the coord grid */
inline int want_aagrid;		/* set when we want an AA grid */
inline int want_gridlbl;	/* set when we want grid labeling */
inline int want_autogrid;	/* set when we want auto coord spacing */
inline int want_fs;		/* set when we want to see field stars */
inline int want_magscale;	/* set when we want to see the mag scale */
inline int want_compass;	/* set when we want to see the compass rose */
inline int want_automag;	/* set when we want to automatically set mags */
inline int user_automagoff;	/* set when user manually turns off automag */
inline int anytrails;		/* set to add postscript trail time comment */
inline int want_report;         /* set when we want live report */

inline ObjF *fldstars;		/* malloced list of field stars, or NULL */
inline int nfldstars;		/* number of entries in fldstars[] */

inline TrailObj *trailobj;	/* head of a malloced linked-list -- 0 when
				 * empty
				 */
inline TrState trstate = {	/* trail setup state */
    TRLR_FL, TRI_DAY, TRF_DATE, TRR_NONE, TRO_PATHL, TRS_MEDIUM, 10
};
inline Obj *track_op;		/* object to track, when not NULL */
inline Widget tracktb_w;	/* toggle button indicating tracking is on */
inline Widget wanteyep_w;	/* TB for whether to show eyepieces */
inline Widget wantfs_w;		/* TB for whether to show field stars */
inline Widget wantmag_w;	/* TB for whether to show mag scale */
inline Widget wantcompass_w;	/* TB for whether to show compass rose */
inline Widget wantamag_w;	/* TB for whether to automatically set mag */
inline Widget hznmap_w;		/* TB for whether to show horizon map */
inline Widget ttbar_w;		/* top toolbar RC */
inline Widget ltbar_w;		/* left toolbar RC */
inline Widget rtbar_w;		/* right toolbar RC */
inline Widget telpd_w;		/* Telescope pulldown, for adding histories */
inline Widget wantreport_w;     /* TB for whether to show live report */

inline int lbl_lst;		/* catalog star name/mag label options */
inline int lbl_lfs;		/* field star name/mag label options */
inline int lbl_lss;		/* sol sys name/mag label options */
inline int lbl_lds;		/* deep sky name/mag label options */
inline Widget lbl_nst_w;	/* TB for star name label */
inline Widget lbl_mst_w;	/* TB for star mag label */
inline Widget lbl_nfs_w;	/* TB for field star name label */
inline Widget lbl_mfs_w;	/* TB for field star mag label */
inline Widget lbl_nss_w;	/* TB for sol sys name label */
inline Widget lbl_mss_w;	/* TB for sol sys mag label */
inline Widget lbl_nds_w;	/* TB for deep sky name label */
inline Widget lbl_mds_w;	/* TB for deep sky mag label */
inline Widget lbl_bst_w;	/* Scale for brightest stars */
inline Widget lbl_bfs_w;	/* Scale for brightest stars */
inline Widget lbl_bss_w;	/* Scale for brightest sol sys */
inline Widget lbl_bds_w;	/* Scale for brightest deep sky */

inline Pixel eyep_p;		/* eyepiece color */
inline EyePiece *largeyepr;	/* largest eyepiece printed, for print label */
inline int neyepr;		/* number of eyepieces printed, " */

inline int sv_tmx;		/* last transient marker x coord */
inline int sv_tmy;		/* last transient marker y coord */
inline int sv_tmon;		/* whether transient marker is on screen now */

/* info for the popup widget.
 * we make one once and keep reusing it -- seems to be a bit faster that way.
 * but see sv_popup() for all the work to get it customized for each object.
 */
typedef struct {
    int wx, wy;			/* screen coords of cursor at moment of click */
    Widget pu_w;		/* the overall PopupMenu */
    Widget name_w;		/* label for object name */
    Widget altnm_w;		/* cascade button for alternate names */
    Widget desc_w;		/* label for object description */
    Widget infocb_w;		/* CB for misc object info */
    Widget spect_w;		/* label for object spectral class */
    Widget size_w;		/* label for object size */
    Widget pa_w;		/* label for object position angle */
    Widget eclipsed_w;		/* label for whether esat is eclipsed */
    Widget ud_w;		/* label for object date */
    Widget ut_w;		/* label for object time */
    Widget rise_w;      	/* label for object rise time */
    Widget trans_w;     	/* label for object transit time */
    Widget transalt_w;     	/* label for object transit altitude */
    Widget transaz_w;     	/* label for object transit azimuth */
    Widget set_w;       	/* label for object set time */
    Widget ra_w;		/* label for object RA */
    Widget dec_w;		/* label for object Dec */
    Widget alt_w;		/* label for object Alt */
    Widget az_w;		/* label for object Az */
    Widget nmsep_w;		/* separator under obj name */
    Widget mag_w;		/* label for object mag */
    Widget refmag_w;		/* PB to set mag as photom ref */
    Widget deleyep_w;		/* PB to delete an eyepiece */
    Widget goto_w;		/* PB to send coords to telescope */
    Widget gal_w;		/* PB to show gallery image */
    Widget av_w;		/* PB to load nearest AAVSO */
    Widget label_w;		/* CB to select left/label */
    Widget llabel_w;		/* TB to select left label be drawn */
    Widget rlabel_w;		/* TB to select right label be drawn */
    Widget fav_w;		/* PB to add this obj to favs list */
    Widget obslog_w;		/* PB to add this obj to observer's log */
    Widget track_w;		/* TB to track this object */
    Widget trail_w;		/* TB to let existing trail be turned on/off */
    Widget newtrail_w;		/* PB to create new trail */
    Widget bsmap_w;		/* PB to bring up binary star orbit */
    Widget egg_w;		/* PB to play Endless Sun (Sun only, easter egg) */
    Obj *op;			/* real database pointer, or possibly svobj */
    TSky *tsp;			/* used iff we are displaying a trailed object*/
} Popup;
inline Popup pu;
inline Obj svobj;		/* used to point when far from any real object*/

/* popup button activate codes */
enum PUB {
    AIM, SETPHOTOMREF, PEYEPIECE, DEYEPIECE, TGOTO, OBSLOG,
    GALLERY, LOADAV, ADD2FAV, NEWTRAIL, PLAYSUN
};

enum SCALES {			/* scale changed codes */
    FOV_S, ALTDEC_S, AZRA_S
};

/* zoom support */
inline ZM_Undo *zm_undo;	/* malloced list of zoom undo info */
inline int zm_nundo;		/* n valid entries in zm_undo */
inline int zm_cundo;		/* current depth on zm_undo */
inline ZM_Undo wzm;
} // namespace		/* working zoom while drawing */
void zm_noundo (void);
int zm_addundo (void);
void zm_flip (int lr);
void zm_installundo (void);
void zm_cutundo (void);
void zm_draw (void);

/* connect handler for some fun kb shortcuts */
void sv_shortcuts (Widget w, XEvent *e,String *args,Cardinal *nargs);
namespace skyview {
inline XtActionsRec scuts[] = {
    {"SVScut", sv_shortcuts}
};

inline char skyocategory[] = "Sky View -- Options";
} // namespace	/* Save category */
extern char skycategory[];
namespace skyview {			/* Save category */
inline char svtrres[] = "SkyViewTrailState";		/* trail resource */

/* used for creating the Options menu */
typedef struct {
    const char *label;	/* toggle button label */
    char oneofmany;	/* 1 for ONE_OF_MANY, 0 for N_OF_MANY */
    const char *name;		/* instance name */
    int *flagp;		/* address of flag it controls */
    Widget *wp;		/* controlling widget, or NULL */
    const char *tip;		/* tip text */
} ViewOpt;

/* cursor used while mag glass is on */
inline Cursor magglass_cursor;

inline XtIntervalId fs_to;	/* set while checking field stars */

} // namespace

#endif /* SKYVIEWMENU_P_H */
