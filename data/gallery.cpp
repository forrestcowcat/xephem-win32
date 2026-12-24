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
/* gallery.cpp: see gallery.h.  [patched] 40, requested by Forrest Cowcat.
 * The bodies are those of GUI/xephem/gallerymenu.cpp line for line; its statics are fields of G.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <errno.h>
#include <dirent.h>

#include "xedata.h"
#include "db.h"
#include "host.h"
#include "gallery.h"

#define	xe_msg			host_msg
#define	XtRealloc(p,n)		((char *)host_realloc (p, n))
#define	XtFree(p)		free (p)
#define	XtNumber(a)		((int)(sizeof(a)/sizeof(a[0])))
#define	NMALINC			GAL_NMALINC
#define	galroot			G.galroot
#define	gallery			G.gallery
#define	ngallery		G.ngallery
#define	mgallery		G.mgallery
#define	addName(np)		gl_addName (G, np)
#define	namefind(n)		gl_namefind (G, n)
#define	galReset()		gl_reset (G)
#define	read1Catalog(f,d,p)	gl_read1Catalog (G, f, d, p)

/* read files and create gallery[]
 */
void
gl_readCatalogs (GalIndex &G, char *(&dir)[2])
{
	char buf[1024];
	int i;

	/* reset current list, if any */
	galReset();

	/* init dir names: [patched] 40, the GUI gives them */

	/* search shared and private dirs */
	for (i = 0; i < (int)XtNumber(dir); i++) {
	    struct dirent *dp;
	    DIR *dirp;
	    FILE *fp;

	    dirp = opendir (dir[i]);
	    if (!dirp)
		continue;

	    while ((dp = readdir (dirp)) != NULL) {
		if (strcmp (dp->d_name+strlen(dp->d_name)-4, ".gly") == 0) {
		    sprintf (buf, "%s/%s", dir[i], dp->d_name);
		    fp = fopenh (buf, "r");
		    if (fp) {
			read1Catalog (fp, &galroot[i], buf);
			fclose (fp);
		    } else if (errno != ENOENT) {
			xe_msg (1, "%s:\n%s", buf, syserrstr());
		    }
		}
	    }

	    closedir (dirp);
	}
}

/* read in a gallery index, save XML doc in *dp, add to gallery[] */
void
gl_read1Catalog (GalIndex &G, FILE *fp, XMLEle **dp, char *idxpath)
{
	LilXML *lp = newLilXML();
	XMLEle *root = NULL;
	XMLEle *ep, *ip;
	int c;

	/* collect gallery element */
	while ((c = fgetc(fp)) != EOF) {
	    char buf[1024];
	    root = readXMLEle (lp, c, buf);
	    if (root)
		break;
	    if (buf[0]) {
		xe_msg (1, "%s:\n%s", idxpath, buf);
		return;
	    }
	}
	if (!root || strcmp (tagXMLEle(root), "gallery")) {
	    xe_msg (1, "%s:\ngallery element not found", idxpath);
	    return;
	}

	/* add one element to gallery[] for each name */
	for (ep = nextXMLEle(root,1); ep != NULL; ep = nextXMLEle(root,0))
	    if (!strcmp (tagXMLEle(ep), "image"))
		for (ip = nextXMLEle(ep,1); ip != NULL; ip = nextXMLEle(ep,0))
		    if (!strcmp (tagXMLEle(ip), "name"))
			addName (ip);

	/* save doc, don't need lil scanner any more */
	*dp = root;
	delLilXML (lp);
}

/* compare pcdata in two XMLEle **, qsort-style */
static int
gt_cmp (const void *e1, const void *e2)
{
	return (strnncmp (pcdataXMLEle(*(XMLEle **)e1), pcdataXMLEle(*(XMLEle **)e2)));
}

/* the sort of fillList */
void
gl_sort (GalIndex &G)
{
	/* sort galery by name */
	qsort (gallery, ngallery, sizeof(gallery[0]), gt_cmp);
}

/* add the given <name> element to the gallery list, growing if necessary */
void
gl_addName (GalIndex &G, XMLEle *np)
{
	if (ngallery == mgallery)
	    gallery = (XMLEle **) XtRealloc ((char *)gallery,
					(mgallery+=NMALINC)*sizeof(XMLEle *));
	gallery[ngallery++] = np;
}

/* return index of first gallery entry with name, else -1.
 * ignore case and whitespace
 */
int
gl_namefind (GalIndex &G, char *name)
{
	int t, b;

	/* binary search */
	t = ngallery-1;
	b = 0;
	while (b <= t) {
	    int m = (t+b)/2;
	    int c = strnncmp (name, pcdataXMLEle(gallery[m]));
	    if (c == 0)
		return (m);
	    if (c < 0)
		t = m-1;
	    else
		b = m+1;
	}

	return (-1);
}

/* return index of first gallery entry with any name for op, else -1.
 * ignore case and whitespace
 */
int
gl_opfind (GalIndex &G, Obj *op)
{
	DupName *dnp;
	int i, ndn, gi;

	/* first try primary name */
	gi = namefind (op->o_name);
	if (gi >= 0)
	    return (gi);

	/* then try other entries in dup name list */
	ndn = db_dups (&dnp);
	for (i = 0; i < ndn; i++) {
	    if (dnp[i].op == op && strcmp (dnp[i].nm, op->o_name)) {
		gi = namefind (dnp[i].nm);
		if (gi >= 0)
		    return (gi);
	    }
	}

	/* nope */
	return (-1);
}

/* reclaim all storage used for the current gallery */
void
gl_reset (GalIndex &G)
{
	if (galroot[0]) {
	    delXMLEle (galroot[0]);
	    galroot[0] = NULL;
	}
	if (galroot[1]) {
	    delXMLEle (galroot[1]);
	    galroot[1] = NULL;
	}
	if (gallery) {
	    /* pointers in this list were in galroot -- already freed */
	    XtFree ((char *)gallery);
	    gallery = NULL;
	}
	ngallery = mgallery = 0;
}

/* trim trailing whitespace off s[] both ends IN PLACE */
char *
gl_trimws (char *s)
{
	char *s0;

	while (isspace(*s))
	    s++;
	s0 = s;

	while (*s)
	    s++;

	do
	    *s-- = '\0';
	while (s >= s0 && isspace(*s));

	return (s0);
}
