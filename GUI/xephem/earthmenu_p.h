/* earthmenu_p.h: private declarations shared by earthmenu*.cpp. Nothing else should include this.
 * File-scope statics of the original earthmenu.c became C++17 inline variables in
 * namespace earthview, so same-named variables of other views stay separate.
 * Requested by Forrest Cowcat.
 */
#ifndef EARTHMENU_P_H
#define EARTHMENU_P_H

/* code to manage the stuff on the "earth view" display.
 */

#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>

#include <X11/Xlib.h>
#include <X11/cursorfont.h>
#include <Xm/Xm.h>
#include <Xm/Form.h>
#include <Xm/Frame.h>
#include <Xm/Label.h>
#include <Xm/PushB.h>
#include <Xm/RowColumn.h>
#include <Xm/DrawingA.h>
#include <Xm/Separator.h>
#include <Xm/ToggleB.h>
#include <Xm/Scale.h>
#include <Xm/CascadeB.h>

#include "xephem.h"
#include "earthview.h"
#include "drawlist_x.h"

namespace earthview {}
using namespace earthview;


/* ereg[], nereg: data/earthmap.cpp, declared in data/earthview.h */

int e_ison (void);
namespace earthview {

/* info to keep track of object trails.
 */
typedef struct {
    Now t_now;			/* Now for object at a given time */
    Obj t_obj;			/* it's Obj at that time */
    double t_sublat, t_sublng;	/* sub lat/lng of object at that time */
    int t_lbl;			/* whether this tickmark gets labeled */
    short lvis, lx, ly;		/* if land mark visible: screen x and y */
} Trail;

/* one row -- one per object */
#define	PNL	(MAXNM+16)	/* size of room for userData pick name */
/* N.B. use malloced space for _pn because this struct gets realloced around */
typedef struct {
    Obj *op;			/* handy pointer from favs */
    TrState trstate;		/* initial and retaining trails options */
    Trail *trail;		/* malloced list, current pos always at [0] */
    int ntrail;			/* entries in trail[] */
    Widget name_w;		/* label to show current object */
    Widget show_w;		/* TB whether to show at all */
    Widget wantlbl_w;		/* TB whether to add label */
    Widget wantfoot_w;		/* TB whether to show footprint */
    Widget wantorb_w;		/* TB whether to show earth satellite orbit */
    Widget wantnoorb_w;		/* label spacer when orbit not appropriate */
    Widget showtr_w;		/* TB whether to show trail (if any) */
    Widget track_w;		/* TB whether to keep centered  */
    Widget pick_w;		/* TB mouse pick info refers to this object */
    Widget slat_w;		/* Label for Sub latitude */
    char *slat_pn;		/* persistent location for pick name userData */
    Widget slng_w;		/* Label for Sub longitude */
    char *slng_pn;		/* persistent location for pick name userData */
    Widget el_w;		/* Label for Elevation */
    char *el_pn;		/* persistent location for pick name userData */
    Widget range_w;		/* Label for Range */
    char *range_pn;		/* persistent location for pick name userData */
    Widget rrate_w;		/* Label for Range Rate */
    char *rrate_pn;		/* persistent location for pick name userData */
    Widget sun_w;		/* Label for whether sunlit */
    char *sun_pn;		/* persistent location for pick name userData */
    Widget age_w;		/* Label for TLE age */
    char *age_pn;		/* persistent location for pick name userData */
    Pixel pix;			/* color to draw */
    int shownbefore;		/* set after first shown */

    short ovis, ox, oy;		/* if orbit visible: screen x and y */
} EObj;


/* projection style: data/earthview.h */
typedef EVProj Proj;
} // namespace

void e_create_shell (void);
void e_create_ctrl (void);
void e_buildfavs (void);
void e_point_cb (Widget w, XtPointer client, XtPointer call);
void e_stat_cb (Widget w, XtPointer client, XtPointer call);
void e_popdown_cb (Widget w, XtPointer client, XtPointer call);
void e_close_cb (Widget w, XtPointer client, XtPointer call);
void e_webupdate_cb (Widget w, XtPointer client, XtPointer call);
void e_cclose_cb (Widget w, XtPointer client, XtPointer call);
void e_show_cb (Widget w, XtPointer client, XtPointer call);
void e_wantlbl_cb (Widget w, XtPointer client, XtPointer call);
void e_wantfoot_cb (Widget w, XtPointer client, XtPointer call);
void e_wantorb_cb (Widget w, XtPointer client, XtPointer call);
void e_anim_cb (Widget w, XtPointer client, XtPointer call);
void e_mloop_cb (Widget w, XtPointer client, XtPointer call);
void e_set_buttons (int whether);
void e_chelp_cb (Widget w, XtPointer client, XtPointer call);
void e_mhelp_cb (Widget w, XtPointer client, XtPointer call);
void e_helpon_cb (Widget w, XtPointer client, XtPointer call);
void e_print_cb (Widget w, XtPointer client, XtPointer call);
void e_print (void);
void e_ps_annotate (Now *np);
void e_ps_ll (const char *tag, double lt, double lg, int x, int y);
void e_exp_cb (Widget w, XtPointer client, XtPointer call);
void e_motion_eh (Widget w, XtPointer client, XEvent *ev,
    Boolean *continue_to_dispatch);
void e_copen_cb (Widget w, XtPointer client, XtPointer call);
void e_tb_cb (Widget w, XtPointer client, XtPointer call);
void e_ontrack_cb (Widget w, XtPointer client, XtPointer call);
void e_onpick_cb (Widget w, XtPointer client, XtPointer call);
void e_trail_cb (Widget w, XtPointer client, XtPointer call);
void e_showtgl_cb (Widget w, XtPointer client, XtPointer call);
void e_wantfoottgl_cb (Widget w, XtPointer client, XtPointer call);
void e_wantlbltgl_cb (Widget w, XtPointer client, XtPointer call);
void e_wantorbtgl_cb (Widget w, XtPointer client, XtPointer call);
void e_wxreload_cb (Widget w, XtPointer client, XtPointer call);
void e_proj_cb (Widget w, XtPointer client, XtPointer call);
void e_setmain_cb (Widget w, XtPointer client, XtPointer call);
void e_latlong_cb (Widget w, XtPointer client, XtPointer call);
void e_lat0_cb (Widget w, XtPointer client, XtPointer call);
void e_track_latlng (Widget w, int d, int xb, int yb, double lt,
    double lg);
void e_popup (Widget w, XEvent *ev, unsigned d, unsigned xb,
    unsigned yb, int x, int y);
void e_create_popup (void);
void e_init_gcs (void);
void e_copy_pm (void);
void e_setelatlng (double lt, double lg);
void e_subobject (Now *np, Obj *op, double *latp, double *longp);
void e_show_esat_stats (EObj *eop);
int e_coord (unsigned d, unsigned wb, unsigned hb, double pl,
    double pL, short *xp, short *yp);
void e_drawgrid (unsigned d, unsigned wb, unsigned hb);
void e_drawtrail (EObj *eop, int d, int wb, int hb);
void e_draworbit (EObj *eop, int d, int wb, int hb);
void e_drawname (EObj *eop, int d, int wb, int hb);
void e_draworbname (EObj *eop, int x, int y);
/* [patched] 27/28: the view for data/earthview.cpp, and playing back its drawing lists */
EVView e_view (void);
void e_render (const DrawList &dl, EObj *eop = NULL);
int e_drawcross (unsigned d, unsigned wb, unsigned hb, double lt,
    double lg, int style);
int e_drawobject (Now *np, EObj *eop, int d, int wb, int hb);
int e_drawfootprint (Now *np, EObj *eop, int d, int wb, int hb,
    double slat, double slng, double el);
int e_drawcircle (Pixel pix, unsigned d, unsigned wb, unsigned hb,
    double slat, double slng, double rad);
int e_set_dasize (void);
int e_uncoord (Proj proj, unsigned d, unsigned xb, unsigned yb,
    int x, int y, double *ltp, double *lgp);
void e_all (int statstoo);
void e_getcircle (int *wp, int *hp, int *rp, int *xbp, int *ybp);
void e_map (Now *np);
void e_mainmenuloc (Now *np, unsigned d, unsigned wb, unsigned hb);
void e_soleclipse (Now *np, unsigned d, unsigned wb, unsigned hb);
int e_ano (double *latp, double *longp, int *xp, int *yp, int w2x,
    int arg);
void e_sunlit (Now *np, unsigned int d, unsigned int wb,
    unsigned int hb);
void e_drawcontinents (unsigned d, unsigned wb, unsigned hb);
void e_drawsites (unsigned d, unsigned wb, unsigned hb);
void e_viewrad (Now *np, double height, double alt, double *radp);
void e_resettrail (EObj *eop, Now *np, int discard);
int e_mktrail (TrTS ts[], TrState *statep, XtPointer client);
Trail *e_growtrail (EObj *eop);
int e_setupwxpm (int reload, int rebuild);
int e_issunlit (Now *np, double l, double L);
void noTrack (void);
void mollweide_llxy (double l, double L, short *xp, short *yp);
int mollweide_xyll (int x, int y, double *lp, double *Lp);
void rd2ll (double ra, double dec, double *lp, double *Lp);
void ll2rd (double l, double L, double *rap, double *decp);
int loaddei (void);
int loadnei (void);
void drawei (unsigned int ww, unsigned int wh, unsigned int d,
    unsigned int xb, unsigned int yb);
void e_greatCircle (double lt, double lg, double *dp, double *bp);
void e_plotGreatCircle (unsigned d, unsigned wb, unsigned hb, double lt, double lg);
namespace earthview {

inline Widget eshell_w;		/* main shell */
inline Widget ectrl_w;		/* control shell */
inline Widget e_da_w;		/* map DrawingArea widget */
inline Widget e_dt_w;		/* main date/time stamp label widget */
inline Widget e_cdt_w;		/* ctrl menu date/time stamp label widget */
inline Pixmap e_pm;		/* use off screen pixmap for smoother drawing */
inline Widget lat_w;		/* latitude scale widget */
inline Widget lat0_w;		/* PB to set lat 0 */
inline Widget long_w;		/* longitude scale widget */
inline Widget zoom_w;		/* zoom scale widget */
inline Widget objrc_w;		/* main RC in object control dialog */
inline Widget cylg_w;		/* cylindrical graphics view toggle button */
inline Widget sphg_w;		/* spherical graphics view toggle button */
inline Widget cyli_w;		/* cylindrical image view toggle button */
inline Widget sphi_w;		/* spherical image view toggle button */
inline Widget wxm_w;		/* weather map view toggle button */
inline Widget sites_w;		/* TB whether to show sites */
inline Widget altlbl_w;		/* label for Altitude, showing units */
inline Widget rangelbl_w;	/* label for Range, showing units */
inline Widget rangerlbl_w;	/* label for Range Rate, showing units */
inline Widget inertial_w;	/* TB whether to maintain inertial reference */
inline Pixel e_bg;		/* bg color */
inline GC e_strgc;		/* used for text within the drawing area */
inline GC e_olgc;		/* used to draw map overlay details */
inline GC e_gc;			/* used for all other GXCopy map drawing uses */
inline XFontStruct *e_f;	/* used to compute string extents */
inline Proj projection;		/* projection style */

/* describe each column.
 * N.B. meanings must agree with usage in e_buildfavs()
 */
[[maybe_unused]] inline struct {
    Widget *l_wp;		/* label widget, if changes at runtime */
    const char *label;		/* label */
    XtCallbackProc cb;		/* column-wide callback, if used */
    const char *tip;			/* tip */
    Widget col_w;		/* the column RC */
} rhd[] = {
    {NULL,        "Object\n ",   NULL, "Name of object"},
    {NULL,        "Show \n ",    e_showtgl_cb,
	"Toggle the buttons below, which control whether to display object at all"},
    {NULL,        "Label\n ",    e_wantlbltgl_cb,
	"Toggle the buttons below, which control whether to show obj name"},
    {NULL,        "Foot\nPrint", e_wantfoottgl_cb,
    	"Toggle the buttons below, which control whether to show footprint"},
    {NULL,        "Orbit\n ",	 e_wantorbtgl_cb,
	"Toggle the buttons below, which control whether to show earth satellite orbit"},
    {NULL,        "Trail\n ",	 NULL,
    				"Define trail and whether to show time ticks"},
    {NULL,        "Track\n ",	 NULL, "Choose one object to stay centered"},
    {NULL,        "Popup\nRef",  NULL,
    				"Choose one object as reference in popup"},
    {NULL,        "Sub\nLat",	 NULL, "Latitude of object ground track, +N"},
    {NULL,        "Sub\nLong",   NULL, "Longitude of object ground track, +W"},
    {&altlbl_w,   "Alt\n ",      NULL, "Height above sea level"},
    {&rangelbl_w, "Range\n ",    NULL, "Distance from Main Site to object"},
    {&rangerlbl_w,"Range\nRate", NULL, "Rate of change of Range"},
    {NULL,        "Sun\nlit",    NULL,
    				"1 if object is in Sun light, 0 in shadow"},
    {NULL,        "Age\ndays",   NULL, "Age of TLE orbital element set, days"},
};

/* this is to save info about the popup: widgets, and current pointing dir.
 */
#define	MAXPUL	8		/* max label widgets we ever need at once */
typedef struct {
    Widget pu_w;		/* main Popup parent widget */
    Widget pu_labels[MAXPUL];	/* the misc labels */
    double pu_lt;		/* popup's latitude */
    double pu_lg;		/* popup's longitude */
    Site *pu_sp;		/* Site info if one nearby, else NULL */
} PopupInfo;
inline PopupInfo pu_info;

/* info to get and keep track of the Earth color resources.
 * this does not include the trail colors.
 * N.B. the order of the entries in the enum must match the stuff in ecolors[].
 */
typedef enum {
    /* [patched] 27: same numbers as data/earthview.h EV_BORDERC ... */
    BORDERC = EV_BORDERC, GRIDC = EV_GRIDC, SITEC = EV_SITEC, ECLIPSEC = EV_ECLIPSEC, SUNC = EV_SUNC,
    HEREC = EV_HEREC, GREATC = EV_GREATC, NCOLORS = EV_NCOLORS
} EColors;
typedef struct {
    const char *name;
    Pixel p;
} EColor;
inline EColor ecolors[NCOLORS] = {
    {"EarthBorderColor"},
    {"EarthGridColor"},
    {"EarthSiteColor"},
    {"EarthEclipseColor"},
    {"EarthSunColor"},
    {"EarthHereColor"},
    {"EarthGreatCircleColor"},
};

/* info to keep track of all the "wants" toggle buttons */
typedef enum {		/* client codes for e_tb_cb and indices into wants[] */
    GRID, SITES, SUNLIGHT, LIVEDRAG, MAINMARKER, NITELITES, INERTIALF,
    NWANTS		/* used to count number of entries -- must be last */
} Wants;
inline int wants[NWANTS];	/* fast state for each of the "wants" TB */

enum {SET_MAIN, SET_FROM_MAIN};	/* client codes for e_setmain_cb */
inline char earthcategory[] = "Earth";		/* Save category */
inline char etrres[] = "EarthTrailState";	/* trail resource */

inline double elat, elng;	/* view center lat/long: +N +E rads */
inline double selat, celat;	/* sin and cos of map elat */
inline double ira, idec;	/* inertial frame ra/dec, rads */
inline Site refsite;		/* current reference Site info, if siteok */
inline int refsiteok;		/* whether site is valid */
inline Obj **favs;              /* current list of loaded favorite objects */
inline int nfavs;               /* n favs[] */
inline EObj *eobjs;		/* malloced array of column info */
inline int neobjs;		/* number of object columns, always >= nfavs */
inline int e_selecting;		/* set while our fields are being selected */

/* handy ways to fiddle with TBs w/o invoking callbacks */
#define	TBISON(w)	XmToggleButtonGetState(w)
#define	TBISOFF(w)	(!TBISON(w))
#define	TBOFF(w)	XmToggleButtonSetState(w, False, False)
#define	TBON(w)		XmToggleButtonSetState(w, True, False)

/* constants that define details of various drawing actions */
#define	WIDE_LW		EV_WIDE_LW		/* wide line width */
#define	NARROW_LW	EV_NARROW_LW		/* narrow line width */
#define	LINE_ST		LineSolid	/* line style for lines */
#define	CAP_ST		CapRound	/* cap style for lines */
#define	JOIN_ST		JoinRound	/* join style for lines */
#define	CROSSH		EV_CROSSH		/* drawcross code for a cross hair */
#define	PLUSS		EV_PLUSS		/* drawcross code for a plus sign */
#define	PLLEN		EV_PLLEN	/* plussign arm radius, rads */
#define	CHLEN		EV_CHLEN	/* cross hair leg length, rads */
#define	LNGSTEP		EV_LNGSTEP		/* longitude grid spacing, degrees */
#define	LATSTEP		EV_LATSTEP		/* latitude grid spacing, degrees */
#define	MAXPDIST	10		/* max screen pick distance, pixels */
#define	CYLASPECT	2.0		/* cylndrical view w/h ratio */
#define	TICKLN		2		/* length of tickmarks on trails */
#define	MOVIE_SS	(5./60)		/* movie step size, hours */
#define	MAXDW		1024		/* max dsp wdth, bewre large vir root */
#define	MAXZOOM		6.0		/* max zoom, earth diams */
#define	MINZOOM		0.05		/* min zoom, earth diams */
#define	ZOOMSCALE	100		/* max zoom scale */
#define	NORBSTEPS	256		/* number of orbit time steps */
#define	SATSZ		5		/* sat marker size, pixels */

/* default trail definition */
inline TrState defts = {
    TRLR_2, TRI_5MIN, TRF_TIME, TRR_INTER, TRO_RIGHT, TRS_MEDIUM, 20
};

/* stuff for the weather ("wx") map gif
 * N.B. we assume image is simple cyl proj, N up, 180 long at left, E to right
 */
#define	WXM_W	EV_WXM_W		/* overall gif width */
#define	WXM_H	EV_WXM_H		/* overall gif height */
#define	WXM_LX	EV_WXM_LX		/* offset to left edge of map */
#define	WXM_RX	EV_WXM_RX		/* offset to right edge of map */
#define	WXM_TY	EV_WXM_TY		/* offset down to top of map */
#define	WXM_BY	EV_WXM_BY		/* offset down to bottom of map */
inline unsigned char *wxgifpix;	/* malloced exploded gif pixel array */
inline XColor wxxcols[256];	/* gif pixels and colors */
inline Pixmap e_wxpm;		/* off screen pixmap for wx map */
inline Widget wxreload_w;	/* PB to force reloading weather gif */

/* stuff for the surface maps */
inline int deiw, deih;		/* size of daytime image */
inline unsigned char *deipix;	/* malloced exploded daytime pixel array */
inline XColor deixcols[256];	/* daytime colors */
inline int neiw, neih;		/* size of nighttime image */
inline unsigned char *neipix;	/* malloced exploded nighttime pixel array */
inline XColor neixcols[256];	/* nighttime colors */

} // namespace

#endif /* EARTHMENU_P_H */
