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
/* sitesfile.h: the sites list, without a GUI.  [patched] 40, requested by Forrest Cowcat.
 * Site (from GUI/xephem/sites.h); read_file, moreSites, sites_cmpf, sites_abbrev, the glob search
 * of sites_search and the line sq_save_cb appends, of GUI/xephem/sites.cpp, line for line.  The
 * list (sites, nsites) is passed in.
 */
#ifndef SITESFILE_H
#define SITESFILE_H

#include <stdio.h>

/* this is to form a list of sites */
typedef struct {
    float si_lat;	/* lat (+N), rads */
    float si_lng;	/* long (+E), rads */
    float si_elev;	/* elevation above sea level, meters (-1 means ?) */
    char si_tzdefn[64];	/* timezone info.. same format as UNIX tzset(3) */
    char si_name[40];	/* name */
} Site;

#define	SF_MAXSITELLEN	512	/* maximum site file line length (MAXSITELLEN) */

/* append each complete line of fp to *sitesp / *nsitesp (realloced) */
extern void sf_read_file (FILE *fp, Site **sitesp, int *nsitesp);
/* one more Site at the end of *sitesp (realloced) */
extern Site *sf_more (Site **sitesp, int *nsitesp);
/* compare names, qsort-style */
extern int sf_cmpf (const void *v1, const void *v2);
/* ab[maxn]: full, shortened by whole words with "..." when too long; untouched if full is empty */
extern void sf_abbrev (char *full, char ab[], int maxn);
/* index of the first site from startpos on (wrapping) whose name matches glob p, else -1 */
extern int sf_search (Site *sites, int nsites, int startpos, const char *p);
/* append ns as one line of a sites file */
extern void sf_writeline (FILE *fp, const Site &ns);

#endif /* SITESFILE_H */
