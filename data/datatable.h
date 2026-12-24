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
/* datatable.h: the Data Table's cells, without a GUI.  [patched] 19, requested by Forrest Cowcat:
 * dm_format, dm_showtim, dm_rs_hrsup, show_constellation and dm_separation of
 * GUI/xephem/datamenu.cpp moved here line for line (data/datatable.cpp).  Each f_xxx(w, ...) call
 * of the original fills a DtCell instead: the text it showed and the value it logged for
 * plotting, searching and listing (field_log).
 */
#ifndef DATATABLE_H
#define DATATABLE_H

#include "astro.h"

/* identifiers for each entry in a Data Table column (was GUI/xephem/dm.h).
 * N.B. these must match the order in datamenu.cpp's col[] array.
 */
typedef enum {
    CONSTEL_ID, RA_ID, HA_ID, GHA_ID, DEC_ID, AZ_ID, ALT_ID, ZEN_ID, PA_ID,
    JD_ID, HJD_ID, Z_ID, VMAG_ID,
    
    PMRA_ID, PMDEC_ID, SIZE_ID, PHS_ID, ELONG_ID, SPECT_ID, HLAT_ID, HLONG_ID,
    GLAT_ID, GLONG_ID,
    
    ECLAT_ID, ECLONG_ID, EDST_ID, ELGHT_ID, SDST_ID, SLGHT_ID, URANOM_ID,
    URAN2K_ID, MILLSA_ID,

    RSTIME_ID, RSAZ_ID, TRTIME_ID, TRALT_ID, TRAZ_ID, SETTIME_ID, SETAZ_ID, HRSUP_ID,

    SEP_ID,

    NDMCol
} DMCol;

/* one cell: what f_string/f_double/f_sexa... would show and log */
struct DtCell {
    char s[80];		/* the text (f_double's buffer was 80) */
    double v;		/* value logged when num */
    int num;		/* field_log's logv: 1 numeric, 0 text only */
};

/* [patched] 21: the cell versions of GUI/xephem/formats.cpp's f_xxx (data/fsformat.cpp) */
extern void dc_string (DtCell &o, const char *s);
extern void dc_double (DtCell &o, const char *fmt, double f);
extern void dc_sexa (DtCell &o, double a, int w, int fracbase);
extern void dc_ra (DtCell &o, double ra);
extern void dc_prdec (DtCell &o, double a);
extern void dc_time (DtCell &o, double t);
extern void dc_mtime (DtCell &o, double t);
extern void dc_dm_angle (DtCell &o, double a);
extern void dc_pangle (DtCell &o, double a);
extern void dc_dms_angle (DtCell &o, double a);
extern void dc_date (DtCell &o, double jd);

/* fill o with column c of op at np.  rp is used for the rise/set columns, sepop for SEP_ID.
 * N.B. uses pref_get() for precision, units and time zone, as the original.
 */
extern void dt_format (Now *np, Obj *op, RiseSet *rp, int c, Obj *sepop, DtCell &o);

/* compute the separation between the two sky locations */
extern void dm_separation (Obj *p, Obj *q, double *sp);

#endif /* DATATABLE_H */
