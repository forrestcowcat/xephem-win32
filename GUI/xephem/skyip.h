#ifndef _SKYIP_H
#define _SKYIP_H

/* zoom support: ZM_Undo is in data/imtools.h ([patched] 41) */
#include "imtools.h"

extern FImage *si_getFImage (void);
extern Pixmap si_getPixmap (void);

extern void sf_cursor (Cursor c);
extern void sf_getName (char *filename, char *objname);
extern void sf_newFITS (FImage *fip, const char name[], int autocon);
extern void sf_go_cb (Widget w, XtPointer client, XtPointer call);
extern void sf_manage (void);
extern void sf_showHeader (FImage *fip);
extern void sf_unmanage (void);

extern int si_ison (void);
extern int si_isup (void);
extern void si_create (void);
extern void si_cursor (Cursor c);
extern void si_doGauss (Display *dsp, int ww, int wh, int wx, int wy,
    int lr, int tb);
extern void si_doGlass (Display *dsp, Window win, int b1p, int m1,
    int ww, int wh, int wx, int wy, int sx, int sy, int lr, int tb);
extern void si_doROI (Display *dsp, int ww, int wh, int lr, int tb,ZM_Undo *zp);
extern void si_doSlice (Display *dsp, Window win, int state,
    int ww, int wh, int wx, int wy, int lr, int tb);
extern void si_findSnap (int ww, int wh, int wx, int wy, int lr, int tb,
    int *sxp, int *syp);
extern void si_im2win (double imx, double imy, int winw, int winh,
    int *winxp, int *winyp);
extern void si_manage (void);
extern void si_newPixmap (int w, int h, int lr, int tb, ZM_Undo *zp,int nz);
extern void si_newfim (FImage *fip, const char *name, int autocon);
extern void si_off (void);
extern void si_ps (void);
extern void si_setContrast (FImage *fip);
extern void si_setPhotomRef (double ix, double iy, double newmag);
extern void si_setRefMag (double newmag);
extern void si_unmanage (void);
/* [patched] 31 */
struct SVImage;
extern void si_getplace (SVImage *imp);
extern void si_win2im (int winx, int winy, int winw, int winh,
    double *imxp, double *imyp);

extern void siwcs_manage (void);
extern void siwcs_unmanage (void);

#endif /* _SKYIP_H */
