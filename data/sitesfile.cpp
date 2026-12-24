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
/* sitesfile.cpp: see sitesfile.h.  [patched] 40, requested by Forrest Cowcat.
 * The bodies are those of GUI/xephem/sites.cpp line for line.
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <fnmatch.h>

#include "strfill.h"
#include "xedata.h"
#include "host.h"
#include "sitesfile.h"

#define	MAXSITELLEN		SF_MAXSITELLEN
#define	sites			(*sitesp)
#define	nsites			(*nsitesp)
#define	moreSites()		sf_more (sitesp, nsitesp)
#define	XtRealloc(p,n)		((char *)host_realloc (p, n))

/* read the given sites file and append to sites list.
 * caller checks if nsites increased to gauge success
 */
void
sf_read_file (FILE *fp, Site **sitesp, int *nsitesp)
{
	char buf[MAXSITELLEN];

	/* read each entry, building up list */
	while (fgets (buf, sizeof(buf), fp) != NULL) {
	    char name[MAXSITELLEN];
	    char tzdefn[128];
	    int latd, latm;
	    int lngd, lngm;
	    double lats, lngs;
	    char latNS, lngEW;
	    double lt, lg;
	    double ele;
	    Site *sp;
	    int l;
	    int nf;

	    /* read line.. skip if not complete. tz is optional */
	    tzdefn[0] = '\0';
	    nf = sscanf (buf, "%[^;]; %3d %2d %lf %c   ; %3d %2d %lf %c   ;%lf ; %s",
				    name, &latd, &latm, &lats, &latNS,
				    &lngd, &lngm, &lngs, &lngEW, &ele, tzdefn);
	    if (nf < 10)
		continue;

	    /* strip trailing blanks off name */
	    for (l = (int)strlen (name); --l >= 0; )
		if (isspace(name[l]))
		    name[l] = '\0';
		else
		    break;

	    /* crack location */
	    lt = degrad (latd + latm/60.0 + lats/3600.0);
	    if (latNS == 'S')
		lt = -lt;
	    lg = degrad (lngd + lngm/60.0 + lngs/3600.0);
	    if (lngEW == 'W')
		lg = -lg;

	    /* extend sites array */
	    sp = moreSites();

	    /* fill a new Site record */
	    memset ((void *)sp, 0, sizeof(Site));
	    sp->si_lat = (float)lt;
	    sp->si_lng = (float)lg;
	    sp->si_elev = (float)ele;
	    (void) str_fill (sp->si_tzdefn, tzdefn, sizeof(sp->si_tzdefn)-1);
	    (void) str_fill (sp->si_name, name, sizeof(sp->si_name)-1);
	}
}

/* extend sites[] by one and return pointer to new entry */
Site *
sf_more (Site **sitesp, int *nsitesp)
{
	sites = (Site *) XtRealloc (static_cast<char *>((void *)sites), (nsites+1)*sizeof(Site));
	return (&sites[nsites++]);
}

#undef	sites
#undef	nsites

/* compare name portions of two pointers to Sites in qsort fashion.
 */
int
sf_cmpf (const void * v1, const void * v2)
{
	char *name1 = ((Site *)v1)->si_name;
	char *name2 = ((Site *)v2)->si_name;

	return (strcmp (name1, name2));
}

/* fill ab[maxn] with an abbreviated version of full.
 * N.B. allow for full == NULL or full[0] == '\0'.
 */
void
sf_abbrev (char * full, char ab[], int maxn)
{
	int fl;
	int n;

	/* check edge conditions */
	if (!full || (fl = (int)strlen(full)) == 0)
	    return;

	/* just copy if it all fits ok */
	if (fl < maxn-1) {
	    (void) strcpy (ab, full);
	    return;
	}

	/* clip off words from the right until short enough.
	 * n is an index, not a count.
	 */
	for (n = fl-1; n >= maxn-4; ) {
	    while (n > 0 && isalnum(full[n]))
		n--;
	    while (n > 0 && (ispunct(full[n]) || isspace(full[n])))
		n--;
	}
	(void) sprintf (ab, "%.*s...", n+1, full);
}

/* the search loop of sites_search */
int
sf_search (Site *sites, int nsites, int startpos, const char *p)
{
	int flags;
	int i, n;

	/* check each possible offset location starting at startpos.
	 */
	flags = 0;
#if defined(FNM_CASEFOLD)	/* GNU extension only */
	flags |= FNM_CASEFOLD;
#endif
	for (n = 0, i = startpos; n < nsites; n++, i = (i+1)%nsites) {
	    Site *sip = &sites[i];
	    if (!fnmatch (p, sip->si_name, flags))
		return (i);
	}

	return (-1);
}

/* the line sq_save_cb appends to the private sites file */
void
sf_writeline (FILE *fp, const Site &ns)
{
	    /* 123:45:67 */
	    char latbuf[32], lngbuf[32];
	    fs_sexa (latbuf, raddeg(fabs((double)ns.si_lat)), 3, 3600);
	    fs_sexa (lngbuf, raddeg(fabs((double)ns.si_lng)), 3, 3600);
	    fprintf (fp,
		"%-40s; %.3s %.2s %.2s %c   ; %.3s %.2s %.2s %c   ;%6.1f ; %s\n",
			ns.si_name,
			latbuf, latbuf+4, latbuf+7, ns.si_lat < 0 ? 'S' : 'N',
			lngbuf, lngbuf+4, lngbuf+7, ns.si_lng < 0 ? 'W' : 'E',
			ns.si_elev, ns.si_tzdefn);
}
