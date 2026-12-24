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
/* trailtimes.cpp: see trts.h.  [patched] 40, requested by Forrest Cowcat.
 * The bodies are those of GUI/xephem/trailmenu.cpp line for line.
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "xedata.h"
#include "host.h"
#include "preferences.h"
#include "trts.h"

#define	tStep			trt_step
#define	state			(*statep)

/* the time stamps of do_trails */
void
trt_stamps (Now *np, TrState *statep, TrTS *ttp)
{
	int dow;
	int m, y;
	double d;
	double t;
	int i;

	/* set initial time, t, as UTC according to rounding options.
	 */
	t = mjd;
	if (pref_get(PREF_ZONE) == PREF_LOCALTZ)
	    t -= tz/24.;			/* rounding in local time */
	switch (state.r) {
	case TRR_MIN:
	    t = ceil(t*24*60)/(24*60);
	    break;

	case TRR_DAY:
	    t = ceil(t-0.5)+0.5;
	    break;

	case TRR_INTER:
	    switch (state.i) {
	    case TRI_MIN:
		t = ceil(t*24*60)/(24*60);
		break;
	    case TRI_5MIN:
		t = ceil(t*24*(60/5))/(24*(60/5));
		break;
	    case TRI_HOUR:
		t = ceil(t*24)/24;
		break;
	    case TRI_DAY:
		t = ceil(t-0.5)+0.5;
		break;
	    case TRI_WEEK:
		t = mjd_day (t);
		while (mjd_dow (t, &dow) == 0 && dow != 0)
		    t += 1;
		break;
	    case TRI_MONTH:
		mjd_cal (t, &m, &d, &y);
		d = 1;
		if (++m > 12) {
		    m = 1;
		    y += 1;
		}
		cal_mjd (m, d, y, &t);
		break;
	    case TRI_YEAR:
		mjd_cal (t, &m, &d, &y);
		d = 1;
		m = 1;
		y++;
		cal_mjd (m, d, y, &t);
		break;
	    case TRI_CUSTOM:
		/* round to next nearest multiple of custom */
		t = ceil(t*(1.0/state.customi))/(1.0/state.customi);
		break;
	    default:
		break;
	    }
	    break;

	case TRR_NONE:
	    /* stay with current moment */
	    break;

	default:
	    printf ("Bogus trail rounding code: %d\n", state.r);
	    abort();
	}
	if (pref_get(PREF_ZONE) == PREF_LOCALTZ)
	    t += tz/24.;			/* back to UT */

	/* move back by nbefore */
	for (i = 0; i < state.nbefore; i++)
	    tStep (&t, &state, -1);

	/* now fill in the time stamp times and formats */
	for (i = 0; i < state.nticks; i++) {
	    TrTS *tp = &ttp[i];

	    /* time is just t */
	    tp->t = t;

	    /* determine whether to stamp this tickmark */
	    switch (state.l) {
	    case TRLR_1:
		tp->lbl = 1;
		break;
	    case TRLR_2:
		tp->lbl = !(i % 2);
		break;
	    case TRLR_5:
		tp->lbl = !(i % 5);
		break;
	    case TRLR_10:
		tp->lbl = !(i % 10);
		break;
	    case TRLR_FL:
		tp->lbl = (i == 0 || i == state.nticks-1);
		break;
	    case TRLR_FM:
		tp->lbl = (i == 0 || i == state.nticks/2);
		break;
	    case TRLR_ML:
		tp->lbl = (i == state.nticks/2 || i == state.nticks-1);
		break;
	    case TRLR_FML:
		tp->lbl = (i==0 || i==state.nticks/2 || i==state.nticks-1);
		break;
	    case TRLR_NONE:
		tp->lbl = 0;
		break;
	    default:
		printf ("Bogus trail label rate code=%d\n", state.l);
		abort();
	    }

	    /* advance time */
	    tStep (&t, &state, 1);
	}
}

#undef	state

/* advance t forward or backward based on state */
void
trt_step (double * tp, TrState * statep, int sign)
{
	int m, y;
	double d;

	if (abs(sign) != 1) {
	    printf ("tStep called with %d\n", sign);
	    abort();
	}

	switch (statep->i) {
	case TRI_CUSTOM: *tp += sign*statep->customi;	break;
	case TRI_MIN:    *tp += sign*1./(24.*60.);      break;
	case TRI_5MIN:   *tp += sign*5./(24.*60.);	break;
	case TRI_HOUR:   *tp += sign*1./24.;		break;
	case TRI_DAY:    *tp += sign*1.0;		break;
	case TRI_WEEK:   *tp += sign*7.0;		break;
	case TRI_MONTH:
	    mjd_cal (*tp, &m, &d, &y);
	    m += sign;
	    if (m > 12) {
		m = 1;
		y += 1;
	    } else if (m < 1) {
		m = 12;
		y -= 1;
	    }
	    cal_mjd (m, d, y, tp);
	    break;
	case TRI_YEAR:
	    mjd_cal (*tp, &m, &d, &y);
	    y += sign;
	    cal_mjd (m, d, y, tp);
	    break;
	default:
	    printf ("Bogus interval: %d\n", statep->i);
	    abort();
	}
}

/* the trail state resource value of tr_setres */
void
trt_fmtres (char val[50], TrState *state)
{
	sprintf (val, "%d %d %d %d %d %d %d %d %.9f",
		 (int) state->l, (int) state->i, (int) state->f,
		 (int) state->r, (int) state->o, (int) state->s,
		 state->nticks, state->nbefore, state->customi);
}

/* tr_getres' reading of the trail state resource value: 0 if ok, else -1 */
int
trt_crackres (const char *val, TrState *state)
{
	int l, i, f, r, o, s, n, b;
	double c;

	{
	    if (sscanf (val, "%d %d %d %d %d %d %d %d %lf",
			&l, &i, &f, &r, &o, &s, &n, &b, &c) == 9) {
		state->l = (TrLR) l;
		state->i = (TrInt) i;
		state->f = (TrFormat) f;
		state->r = (TrRound) r;
		state->o = (TrOrient) o;
		state->s = (TrSize) s;
		state->nticks = n;
		state->nbefore = b;
		state->customi = c;
	    return (0);
	    }
	return (-1);
	}
}
