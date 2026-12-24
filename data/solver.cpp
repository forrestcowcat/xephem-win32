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
/* solver.cpp: see solver.h.  [patched] 40, requested by Forrest Cowcat.
 * The bodies are those of GUI/xephem/srchmenu.cpp line for line; their statics are references
 * into S.
 */
#include <math.h>

#include "xedata.h"
#include "host.h"
#include "solver.h"

#define	xe_msg			host_msg
#define	srch_tmscalled		S.tmscalled
#define	tmlimit			S.tmlimit

/* search for time when expression is at a local maximum.
 * uses globals srch_tmscalled and tmlimit.
 * return -1 when finished.
 */
int
slv_max (SolverState &S, double Mjd, double v, double * tmincp)
{
	double &v0 = S.mx.v0, &lastv0 = S.mx.lastv0, &j0 = S.mx.j0, &v1 = S.mx.v1, &lastv1 = S.mx.lastv1,
		&j1 = S.mx.j1;	/* [patched] 40: were statics */
	double &lastv = S.mx.lastv;

	/* save first time and keep going */
	if (srch_tmscalled == 0) {
	    j0 = -1e100;
	    j1 =  1e100;
	    lastv = v;
	    return (0);
	}

	/* record and turn around at half speed whenever value shrinks again */
	if (v < lastv) {
	    if (*tmincp > 0) {
		j1 = Mjd;
		lastv1 = v1;
		v1 = v;
	    } else {
		j0 = Mjd;
		lastv0 = v0;
		v0 = v;
	    }
	    if (lastv0 == v0 && lastv1 == v1) {
		xe_msg (1, "Function is too broad to find max so precisely");
		return (-1);
	    }

	    *tmincp *= -0.5;
	}

	lastv = v;

	return (24*(j1 - j0) < tmlimit ? -1 : 0);
}

/* search for time when expression is at a local minimum.
 * uses globals srch_tmscalled and tmlimit.
 * return -1 when finished.
 */
int
slv_min (SolverState &S, double Mjd, double v, double * tmincp)
{
	double &v0 = S.mn.v0, &lastv0 = S.mn.lastv0, &j0 = S.mn.j0, &v1 = S.mn.v1, &lastv1 = S.mn.lastv1,
		&j1 = S.mn.j1;	/* [patched] 40: were statics */
	double &lastv = S.mn.lastv;

	/* save first time and keep going */
	if (srch_tmscalled == 0) {
	    j0 = -1e100;
	    j1 =  1e100;
	    lastv = v;
	    return (0);
	}

	/* record and turn around at half speed whenever value grows again */
	if (v > lastv) {
	    if (*tmincp > 0) {
		j1 = Mjd;
		lastv1 = v1;
		v1 = v;
	    } else {
		j0 = Mjd;
		lastv0 = v0;
		v0 = v;
	    }
	    if (lastv0 == v0 && lastv1 == v1) {
		xe_msg (1, "Function is too broad to find min so precisely");
		return (-1);
	    }

	    *tmincp *= -0.5;
	}

	lastv = v;

	return (24*(j1 - j0) < tmlimit ? -1 : 0);
}

/* use secant method to solve for time when expression passes through 0.
 * uses globals srch_tmscalled and tmlimit.
 */
int
slv_solve0 (SolverState &S, double Mjd, double v, double * tmincp)
{
	double &x0 = S.s0.x0, &x_1 = S.s0.x_1;	/* x(n-1) and x(n) [patched] 40: were statics */
	double &y_0 = S.s0.y_0, &y_1 = S.s0.y_1;	/* y(n-1) and y(n) */
	double x_2;		/* x(n+1) */
	double df;		/* y(n) - y(n-1) */

	switch (srch_tmscalled) {
	case 0: x0 = Mjd; y_0 = v; return(0);
	case 1: x_1 = Mjd; y_1 = v; break;
	default: x0 = x_1; y_0 = y_1; x_1 = Mjd; y_1 = v; break;
	}

	df = y_1 - y_0;
	if (fabs(df) < 1e-10) {
	    /* near-0 zero denominator, ie, curve is pretty flat here,
	     * so assume we are done enough.
	     * signal this by forcing a 0 tminc.
	     */
	    *tmincp = 0.0;
	    return (-1);
	}
	x_2 = x_1 - y_1*(x_1-x0)/df;
	*tmincp = (x_2 - Mjd)*24.0;
	return (fabs (*tmincp) < tmlimit ? -1 : 0);
}

/* binary search for time when expression changes from its initial state.
 * uses globals srch_tmscalled and tmlimit.
 * if the change is outside the initial tminc range, then keep searching in that
 *    direction by tminc first before starting to divide down.
 */
int
slv_binary (SolverState &S, double Mjd, double v, double * tmincp)
{
	double &lb = S.bin.lb, &ub = S.bin.ub;		/* lower and upper bound [patched] 40: were statics */
	int &initial_state = S.bin.initial_state;
	int this_state = v >= 0.5;

#define	FLUNDEF	-9e10

	if (srch_tmscalled == 0) {
	    if (*tmincp >= 0.0) {
		/* going forwards in time so first Mjd is lb and no ub yet */
		lb = Mjd;
		ub = FLUNDEF;
	    } else {
		/* going backwards in time so first Mjd is ub and no lb yet */
		ub = Mjd;
		lb = FLUNDEF;
	    }
	    initial_state = this_state;
	    return (0);
	}

	if (ub != FLUNDEF && lb != FLUNDEF) {
	    if (this_state == initial_state)
		lb = Mjd;
	    else
		ub = Mjd;
	    *tmincp = ((lb + ub)/2.0 - Mjd)*24.0;
#ifdef TRACEBIN
	    xe_msg (0, "lb=%g ub=%g tminc=%g Mjd=%g is=%d ts=%d",
			    lb, ub, *tmincp, Mjd, initial_state, this_state);
#endif
	    /* signal to stop if asking for time change less than TMLIMIT */
	    return (fabs (*tmincp) < tmlimit ? -1 : 0);
	} else if (this_state != initial_state) {
	    /* gone past; turn around half way */
	    if (*tmincp >= 0.0)
		ub = Mjd;
	    else
		lb = Mjd;
	    *tmincp /= -2.0;
	    return (0);
	} else {
	    /* just keep going, looking for first state change but we keep
	     * learning the lower (or upper, if going backwards) bound.
	     */
	    if (*tmincp >= 0.0)
		lb = Mjd;
	    else
		ub = Mjd;
	    return (0);
	}
}
