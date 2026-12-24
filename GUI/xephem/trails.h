#ifndef _TRAILS_H
#define _TRAILS_H

/* include file for users of the trail module.
 */
#include "trts.h"

/* the label, interval, format, rounding, orientation and size codes and TrState: data/trts.h
 * since 40 */


/* user's function to call when Ok/Apply is pressed */
typedef int (*TrCB)(
#if NeedFunctionPrototypes
    TrTS ts[],		/* time stamps -- count is in state->nticks */
    TrState *state,	/* all trail options */
    XtPointer client	/* saved by tr_setup() and returned to callback */
#endif
);

extern void tr_setup(const char *title, const char *hdr, TrState *init, TrCB cb,
    XtPointer client);
extern void tr_draw (Display *dsp, Drawable win, GC gc, int mark, int ticklen,
    TrTS *tp, TrTS *ltp, TrState *sp, int lx, int ly, int x, int y);
extern void tr_newres (void);
extern void tr_setres (char *name, TrState *state);
extern void tr_getres (char *name, TrState *state);

#endif /* _TRAILS_H */
