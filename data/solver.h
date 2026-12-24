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
/* solver.h: the Solve tool's search goals, without a GUI.  [patched] 40, requested by Forrest
 * Cowcat.  srch_max, srch_min, srch_solve0 and srch_binary of GUI/xephem/srchmenu.cpp moved here
 * line for line; their static variables, the iteration count (srch_tmscalled) and the accuracy
 * (tmlimit) are fields of SolverState.  Each is called with the time and the value of the
 * function there, may change *tmincp (hours) and returns -1 when the search is done.
 */
#ifndef SOLVER_H
#define SOLVER_H

struct SolverState {
    int tmscalled;		/* number of iterations so far (srch_tmscalled) */
    double tmlimit;		/* search accuracy, hrs */
    struct { double v0, lastv0, j0, v1, lastv1, j1, lastv; } mx, mn;	/* srch_max, srch_min */
    struct { double x0, x_1, y_0, y_1; } s0;				/* srch_solve0 */
    struct { double lb, ub; int initial_state; } bin;			/* srch_binary */
};

extern int slv_max (SolverState &S, double Mjd, double v, double *tmincp);
extern int slv_min (SolverState &S, double Mjd, double v, double *tmincp);
extern int slv_solve0 (SolverState &S, double Mjd, double v, double *tmincp);
extern int slv_binary (SolverState &S, double Mjd, double v, double *tmincp);

#endif /* SOLVER_H */
