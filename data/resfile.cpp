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
/* resfile.cpp: see resfile.h.  [patched] 29, requested by Forrest Cowcat. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <string>

#include "xedata.h"
#include "resfile.h"

int
rf_crackNam (const char * res, const char * myclass, char * nam)
{
	const char *colp = strchr (res, ':');
	char wsnam[RF_MRNAM];

	if (!colp || strncmp (res, myclass, strlen(myclass)))
	    return (-1);
	if (colp - res >= RF_MRNAM)
	    return (-1);	/* [patched] 29: would not fit in nam (BUGFIXES 27) */
	sprintf (wsnam, "%.*s", (int)(colp-res), res);
	rf_cpyNoWS (nam, wsnam);
	return(0);
}

int
rf_crackVal (const char * res, const char * myclass, char * val)
{
	const char *colp = strchr (res, ':');

	if (!colp || strncmp (res, myclass, strlen(myclass)))
	    return (-1);
	rf_cpyNoWS (val, colp+1);
	return (0);
}

void
rf_fmtRes (char * res, const char * nam, const char * val)
{
	int rl;

	rl = sprintf (res, "%s: ", nam);
	if (rl < RF_RESWID)
	    sprintf (res+rl, "%*s%s", RF_RESWID-rl, "", val);
	else
	    sprintf (res+rl, "%s", val);
}

void
rf_cpyNoWS (char * to, const char * from)
{
	char *lastnwsp;		/* last non w/s char in to not counting '\0' */

	while (isspace(*from))
	    from++;
	for (lastnwsp = NULL; (*to = *from) != '\0'; to++, from++)
	    if (!isspace(*to))
		lastnwsp = to;
	if (lastnwsp)
	    *++lastnwsp = '\0';
}

/* [patched] 29 (BUGFIXES 27): was fgetres (char *buf, int bufl, FILE *fp), which did not handle
 * lines longer than bufl (1024 in sr_save): such a line ended the reading, so it and every line
 * after it were left out of the new file.  A last line without a final newline was reported as
 * EOF and left out too, and a backslash pair at the end of the buffer wrote one byte past it.
 */
int
rf_fgetres (std::string &s, FILE * fp)
{
	int got = 0;		/* read something on this line */
	int c;

	s.clear();
	while ((c = fgetc(fp)) != EOF && c != '\n') {
	    got = 1;
	    if (c == '\\') {
		c = fgetc(fp);
		switch (c) {
		case 'n':
		    /* convert */
		    s += '\n';
		    break;
		case '\n':
		    /* absorb */
		    break;
		case EOF:
		    /* keep the backslash */
		    s += '\\';
		    break;
		default:
		    /* copy through */
		    s += '\\';
		    s += (char)c;
		    break;
		}
	    } else
		s += (char)c;
	}

	if (ferror(fp) || (feof(fp) && !got))
	    return (-1);
	return (0);
}

void
rf_fputres (FILE * fp, const char * buf)
{
	int c;

	while ((c = *buf++) != '\0')
	    if (c == '\n')
		fputs ("\\n", fp);
	    else
		fputc (c, fp);

	fputc ('\n', fp);
}

/* rf_fmtRes into a string: [patched] 29, a value of 1000 or more bytes overflowed sr_save's
 * 1024-byte buffer (BUGFIXES 27)
 */
static void
fmtres (std::string &res, const char *nam, const char *val)
{
	int rl;

	res = nam;
	res += ": ";
	rl = (int)res.size();
	if (rl < RF_RESWID)
	    res.append (RF_RESWID-rl, ' ');
	res += val;
}

/* search ents for the resource with the given name (was findRes) */
static RFEntry *
findEnt (RFEntry *ents, int nents, const char *myclass, const char *findnam)
{
	char nam[RF_MRNAM];
	int i;

	for (i = 0; i < nents; i++) {
	    (void) rf_crackNam (ents[i].fb, myclass, nam);
	    if (!strcmp (findnam, nam))
		return (&ents[i]);
	}

	/* nope */
	return (NULL);
}

int
rf_save (const char *resfn, const char *myclass, RFEntry *ents, int nents, int *nrepl,
						int *nnew, char msg[], int msgl)
{
	char nam[RF_MRNAM];	/* resource name */
	std::string bak;	/* [patched] 29: was buf[1024] */
	std::string line;	/* [patched] 29: any length (BUGFIXES 27) */
	FILE *oldfp;		/* existing resource file, if any */
	FILE *newfp;		/* new resource file */
	RFEntry *rp;

	/* open existing if possible, rename since about to create new */
	oldfp = fopen (resfn, "r");
	if (oldfp) {
	    fclose (oldfp);
	    bak = resfn;
	    bak += ".bak";
#ifdef _WIN32
	    /* [patched] 10, requested by Forrest Cowcat: Windows' rename() fails when the target
	     * exists (POSIX replaces it), so the second save could not make its .bak */
	    (void) remove (bak.c_str());
#endif
	    if (rename (resfn, bak.c_str()) < 0) {
		snprintf (msg, msgl, "Can not backup %s:\n%s", resfn, syserrstr());
		return (-1);
	    }
	    oldfp = fopen (bak.c_str(), "r");
	}

	/* create new resource file */
	newfp = fopen (resfn, "w");
	if (!newfp) {
	    if (oldfp)
		fclose (oldfp);
	    snprintf (msg, msgl, "Can not create %s:\n%s", resfn, syserrstr());
	    return (-1);
	}

	/* scan for matching selected entries in oldfp, replace
	 * in-place and mark so don't save again.
	 */
	*nrepl = 0;
	if (oldfp) {
	    while (!rf_fgetres (line, oldfp)) {
		if (!rf_crackNam (line.c_str(), myclass, nam)
				&& (rp = findEnt (ents, nents, myclass, nam)) && rp->save) {
		    fmtres (line, nam, rp->val);
		    rp->save = 0;
		    (*nrepl)++;
		}
		rf_fputres (newfp, line.c_str());
	    }
	    fclose (oldfp);
	}

	/* append all remaining selected entries */
	*nnew = 0;
	for (rp = ents; rp < &ents[nents]; rp++) {
	    if (rp->save) {
		rf_crackNam (rp->fb, myclass, nam);
		fmtres (line, nam, rp->val);
		rp->save = 0;
		(*nnew)++;
		rf_fputres (newfp, line.c_str());
	    }
	}
	fclose (newfp);

	return (0);
}
