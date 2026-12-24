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
/* trts.h: one time stamp of a trail.  [patched] 18, requested by Forrest Cowcat: moved here from
 * GUI/xephem/trails.h (which includes it) so data/solsysview.h can keep trail points without X.
 */
#ifndef TRTS_H
#define TRTS_H

/* one time stamp and whether it should be labeled */
typedef struct {
    double t;		/* mjd of time stamp */
    int lbl;		/* whether this mark should be labeled */
} TrTS;

/* [patched] 40: the trail options, moved here from GUI/xephem/trails.h, and the time stamps of a
 * trail (do_trails and tStep of trailmenu.cpp, line for line; the trail state resource text of
 * tr_setres / tr_getres) in data/trailtimes.cpp */
/* codes to indicate tickmark label rate */
typedef enum {
    TRLR_1, 		/* every label */
    TRLR_2, 		/* every 2nd label */
    TRLR_5, 		/* every 5th label */
    TRLR_10, 		/* every 10th label */
    TRLR_FL, 		/* first and last */
    TRLR_ML, 		/* middle and last */
    TRLR_FM, 		/* first and middle */
    TRLR_FML,		/* first middle and last */
    TRLR_NONE,		/* none */
    TRLR_N
} TrLR;

/*  codes to indicate tickmark intervals */
typedef enum {
    TRI_MIN, 		/* one minute */
    TRI_5MIN, 		/* 5 minutes */
    TRI_HOUR, 		/* one hour */
    TRI_DAY, 		/* one day */
    TRI_WEEK, 		/* one week */
    TRI_MONTH, 		/* one month */
    TRI_YEAR, 		/* one year */
    TRI_CUSTOM,		/* custom -- enter any h:m you want */
    TRI_N
} TrInt;

/* code to indicate format of label */
typedef enum {
    TRF_HMS,            /* stamp with hh:mm:ss */
    TRF_TIME,		/* stamp with hh:mm */
    TRF_DATE,		/* stamp with date (in current preference format) */
    TRF_N
} TrFormat;

/* code to indicate initial time-step rounding */
typedef enum {
    TRR_MIN,		/* round up to next whole minute */
    TRR_DAY,		/* round up to next whole day */
    TRR_INTER,		/* round up to next whole interval */
    TRR_NONE,		/* no rounding -- use current time */
    TRR_N
} TrRound;

/* code to indicate label orientation */
typedef enum {
    TRO_UP,		/* upwards */
    TRO_DOWN,		/* downwards */
    TRO_LEFT,		/* leftwards */
    TRO_RIGHT,		/* rightwards */
    TRO_ABOVE,		/* centered above */
    TRO_BELOW,		/* centered below */
    TRO_UPR,		/* upwards and to the right */
    TRO_DOWNR,		/* downwards and to the right */
    TRO_PATHL,		/* leftwards of current path direction */
    TRO_PATHR,		/* rightwards of current path direction */
    TRO_N
} TrOrient;

/* code to indicate the desired label size.
 * see *_SIZE #defines in trails.c for actual pixel sizes.
 */
typedef enum {
    TRS_SMALL,		/* small label */
    TRS_MEDIUM,		/* medium label */
    TRS_LARGE,		/* large label */
    TRS_HUGE,		/* huge label */
    TRS_N
} TrSize;

/* state of trail options.
 * N.B. some views init private instances of these, so beware if change anything
 */
typedef struct {
    TrLR l;
    TrInt i;
    TrFormat f;
    TrRound r;
    TrOrient o;
    TrSize s;
    int nticks;		/* total number of tick marks */
    int nbefore;	/* number of nticks to be before the start time*/
    double customi;	/* custom interval, days (use only if i==TRI_CUSTOM) */
} TrState;

#include "astro.h"

/* fill ttp[state.nticks] with the time stamps of a trail at np: rounded, nbefore back */
extern void trt_stamps (Now *np, TrState *statep, TrTS *ttp);
/* advance *tp by one interval forward (sign 1) or backward (-1) */
extern void trt_step (double *tp, TrState *statep, int sign);
/* the trail state resource value (tr_setres), and back (tr_getres): 0 ok, -1 not 9 values */
extern void trt_fmtres (char val[50], TrState *state);
extern int trt_crackres (const char *val, TrState *state);

#endif /* TRTS_H */
