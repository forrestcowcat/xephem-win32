/* xedata.h: what the data layer offers, usable without any GUI.
 * These declarations used to sit in xephem.h.
 * Requested by Forrest Cowcat.
 */
#ifndef XEDATA_H
#define XEDATA_H

#include <stdio.h>
#include <stdint.h>

#include "astro.h"
#include "preferences.h"
#include "patchlevel.h"
#include "db.h"

extern FILE *fopend (char *name, const char *sdir, const char *how);
extern FILE *fopendq (const char *fn, const char *sdir, const char *how);
extern FILE *fopenh (const char *name, const char *how);
extern Obj *db_basic (int id);
extern Obj *db_scan (DBScan *sp);
extern char *expand_home (const char *path);
extern char *getShareDir (void);
extern char *syserrstr (void);
extern char *tempfilename (char *buf, const char *name, const char *suffix);
extern int GSCFetch (double ra0, double dec0, double fov, double fmag, ObjF **spp, int nspp, char msg[]);
extern int GSCSetup (char *cdp, char *chp, char msg[]);
extern int UCACFetch (double r0, double d0, double fov, double fmag, ObjF **opp, int nopp, char msg[]);
extern int UCACSetup (char *path, char msg[]);
extern int USNOFetch (double r0, double d0, double fov, double fmag, ObjF **opp, int nopp, char msg[]);
extern int USNOSetup (char *cdp, int wantgsc, char msg[]);
extern int compile_expr (char *ex, char *errbuf);
extern int db_n (void);
extern int execute_expr (double *vp, char *errbuf);
extern int existd (char *path, char *sdir);
extern int existsh (char *path);
extern int gsc23fetch (char *url, Now *np, double ra, double dec, double fov, double mag, ObjF **opp, int nop, char msg[]);
extern int openh (const char *name, int flags, ...);
extern int prog_isgood (void);
extern int strnncmp (char *s1, char *s2);
extern int tz_fromsys (Now *np);
extern int tz_posix (const char *spec, long long t, long *west, char name[], size_t n);
extern int xe2chkfile (char *file, char *msg);
extern int xe2fetch (char *file, Now *np, double ra, double dec, double fov, double mag, ObjF **opp, char *msg);
extern int xe3chkdir (char *dir, char *msg);
extern int xe3fetch (char *dir, double ra, double dec, double fov, double mag, ObjF **opp, int nop, char *msg);
extern void compiler_log (char *name, double value);
extern void db_connect_fifo (void);
extern void db_invalidate (void);
extern void db_loadinitial (void);
extern void db_read (char *fn);
extern void db_scaninit (DBScan *sp, int tmask, ObjF *op, int nop);
extern void db_update (Obj *op);
extern void fs_dm_angle (char out[], double a);
extern void fs_dms_angle (char out[], double a);
extern void fs_mtime (char out[], double t);
extern void fs_pangle (char out[], double a);
extern void fs_prdec (char out[], double jd);
extern void fs_ra (char out[], double ra);
extern void fs_time (char out[], double t);
extern void fs_timestamp (Now *np, char stamp[]);
extern void fs_tz (char *timezonename, int tzpref, Now *np);
extern void inc_mjd (Now *np, double inc, int rev, int rtcflag);
extern void set_t0 (Now *np);
extern void time_fromsys (Now *np);

#endif /* XEDATA_H */
