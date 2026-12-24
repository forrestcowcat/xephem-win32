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
/* resfile.h: reading and writing the per-user resource file (the Save window), without a GUI.
 * [patched] 29, requested by Forrest Cowcat: crackNam, crackVal, fmtRes, cpyNoWS, fgetres,
 * fputres and the file side of sr_save() of GUI/xephem/saveres.cpp moved here line for line.
 * The resource list, the Save window and the font/colour choosers stay in the GUI.
 */
#ifndef RESFILE_H
#define RESFILE_H

#include <stdio.h>
#include <string>

#define	RF_RESWID	45	/* columns for resource name, if possible */
#define	RF_MRNAM	1024	/* max chars in resource name (not critical) */

/* given a full resource spec "myclass...: value", extract the name (rf_crackNam) or the
 * value (rf_crackVal), sans any surrounding white space.
 * return 0 if ok, or -1 if doesn't even look like a resource of myclass.
 */
extern int rf_crackNam (const char *res, const char *myclass, char *nam);
extern int rf_crackVal (const char *res, const char *myclass, char *val);

/* print "nam":"val" into res; try to look nice */
extern void rf_fmtRes (char *res, const char *nam, const char *val);

/* copy from[] to to[], sans any white space on either end */
extern void rf_cpyNoWS (char *to, const char *from);

/* read the next resource from fp into s: absorb continuation lines, (bslash n) to (nl), no
 * final nl.  return 0 if ok, -1 if EOF.  (was fgetres with a fixed buffer, BUGFIXES 27)
 */
extern int rf_fgetres (std::string &s, FILE *fp);

/* write the resource spec in buf to fp converting each (nl) to (backslash n) */
extern void rf_fputres (FILE *fp, const char *buf);

/* one resource to save */
struct RFEntry {
    const char *fb;	/* full spec "myclass.name: default", the name is taken from it */
    const char *val;	/* current value */
    int save;		/* whether to save; cleared when written */
};

/* save the entries marked save into resfn: an existing file is renamed resfn.bak and copied,
 * its lines for those entries replaced in place; the rest are appended.  return 0 with the
 * counts, or -1 with the reason in msg[] (nothing changed in ents then).
 */
extern int rf_save (const char *resfn, const char *myclass, RFEntry *ents, int nents,
						int *nrepl, int *nnew, char msg[], int msgl);

#endif /* RESFILE_H */
