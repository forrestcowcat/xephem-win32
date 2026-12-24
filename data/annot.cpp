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
/* annot.cpp: the user annotation without its windows.
 * 68: moved here from GUI/xephem/annotmenu.cpp.
 */
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "astro.h"
#include "host.h"
#include "lilxml.h"
#include "xedata.h"
#include "annot.h"

static const char ano_suffix[] = ".ano";	/* file name suffix */

int
Annots::add ()
{
	size_t i = 0;

	/* find new or expand */
	while (i < list.size() && list[i].active)
	    i++;
	if (i == list.size())
	    list.emplace_back();
	list[i] = Annot();
	list[i].active = true;
	return ((int)i);
}

/* on first call after defining a new annotation, worldok is false and we find
 *   the world coords from x0 and y0, from then on we find x and y from the
 *   world coords.
 */
void
Annots::draw (const char *win, const Conv &conv, int arg,
    const std::function<void (int, int, const std::string &)> &text,
    const std::function<void (int, int, int, int)> &line)
{
	for (Annot &a : list) {
	    int x, y, v;

	    if (!a.active || a.hide || a.win != win)
		continue;
	    if (a.worldok)
		v = conv (&a.wa, &a.wb, &x, &y, 1, a.arg);
	    else {
		v = conv (&a.wa, &a.wb, &a.x0, &a.y0, 0, arg);
		a.worldok = true;
		a.arg = arg;
		x = a.x0;
		y = a.y0;
	    }
	    if (v) {
		text (x + a.tdx, y + a.tdy, a.text);
		line (x, y, x + a.ldx, y + a.ldy);
	    }
	}
}

std::string
Annots::filename (const std::string &typed)
{
	return (typed.find (ano_suffix) == std::string::npos ? typed + ano_suffix : typed);
}

/* build a new list from the given file */
bool
Annots::load (const char *fn, std::string &msg)
{
	char err[1024] = "";
	XMLEle *root, *ep;
	FILE *fp;
	LilXML *xp;

	msg.clear();

	/* open */
	fp = fopend (const_cast<char *>(fn), "auxil", "r");
	if (!fp)
	    return (false);		/* already informed user */

	/* read */
	xp = newLilXML ();
	root = readXMLFile (fp, xp, err);
	fclose (fp);
	delLilXML (xp);
	if (!root) {
	    msg = std::string (fn) + ": " + (err[0] ? err : "bad format");
	    return (false);
	}
	if (strcmp (tagXMLEle(root), "Annotations")) {
	    msg = std::string (fn) + ": not an Annotations file";
	    delXMLEle (root);
	    return (false);
	}

	/* build new */
	list.clear();
	for (ep = nextXMLEle(root,1); ep != NULL; ep = nextXMLEle(root,0)) {
	    if (strcmp (tagXMLEle(ep), "annotation"))
		continue;
	    Annot &a = list[(size_t)add()];
	    a.text = pcdataXMLEle(ep);
	    a.hide = atoi(findXMLAttValu(ep,"hide")) != 0;
	    a.win = findXMLAttValu(ep,"window");
	    a.tdx = atoi(findXMLAttValu(ep,"textdx"));
	    a.tdy = atoi(findXMLAttValu(ep,"textdy"));
	    a.ldx = atoi(findXMLAttValu(ep,"linedx"));
	    a.ldy = atoi(findXMLAttValu(ep,"linedy"));
	    a.arg = atoi(findXMLAttValu(ep,"clientarg"));
	    a.wa = atof(findXMLAttValu(ep,"worldx"));
	    a.wb = atof(findXMLAttValu(ep,"worldy"));
	    a.worldok = true;
	}

	delXMLEle (root);
	return (true);
}

/* save the current active entries to the given file */
bool
Annots::save (const char *fn, std::string &msg)
{
	FILE *fp;
	bool ok;

	msg.clear();
	fp = fopend (const_cast<char *>(fn), NULL, "w");
	if (!fp)
	    return (false);		/* already informed user */

	fprintf (fp, "<Annotations>\n");
	for (const Annot &a : list) {
	    if (!a.active)
		continue;
	    fprintf (fp, "  <annotation");
	    fprintf (fp, " hide='%d'", a.hide);
	    fprintf (fp, " window='%s'", a.win.c_str());
	    fprintf (fp, " textdx='%d'", a.tdx);
	    fprintf (fp, " textdy='%d'", a.tdy);
	    fprintf (fp, " linedx='%d'", a.ldx);
	    fprintf (fp, " linedy='%d'", a.ldy);
	    fprintf (fp, " clientarg='%d'", a.arg);
	    fprintf (fp, " worldx='%g'", a.wa);
	    fprintf (fp, " worldy='%g'", a.wb);
	    /* 68, BUGFIXES 58: the text goes in as XML */
	    fprintf (fp, ">\n    %s\n", entityXML (const_cast<char *>(a.text.c_str())));
	    fprintf (fp, "  </annotation>\n");
	}
	fprintf (fp, "</Annotations>\n");

	ok = !ferror (fp);
	if (!ok)
	    msg = std::string (fn) + ": " + strerror (errno);
	fclose (fp);
	return (ok);
}

/* given a box and the far end of a line, find a nice place to start the line.
 * all coords are with respect to upper left corner of box, +y down.
 */
static void
boxstart (int bw, int bh, int fx, int fy, int *xp, int *yp)
{
	int x, y;

	if (fx >= 0 && fx <= bw) {
	    /* always use center when between ends, or no-op if inside */
	    x = bw/2;
	    if (fy < 0)
		y = 0;			/* top */
	    else if (fy < bh)
		x = fx, y = fy;		/* freeze inside text */
	    else
		y = bh;			/* bottom */
	} else {
	    int angle;			/* +cw from +x */
	    int dx, dy;

	    /* find angle from center */
	    dx = fx - bw/2;
	    dy = fy - bh/2;
	    angle = (int)(dx ? raddeg(atan2((double)dy,(double)dx)) : (dy>0?90:-90));
	    if (angle < 0)
		angle += 360;

	    /* assign nice starting place around edge */
	    switch (angle/20) {
	    case 0: case 17: default:
		x = bw; y = bh/2;	/* right center */
		break;
	    case 1: case 2:
		x = bw; y = bh;		/* lower right */
		break;
	    case 3: case 4: case 5:
		x = bw/2; y = bh;	/* lower center */
		break;
	    case 6: case 7:
		x = 0; y = bh;		/* lower left */
		break;
	    case 8: case 9:
		x = 0; y = bh/2;	/* left center */
		break;
	    case 10: case 11:
		x = 0; y = 0;		/* upper left */
		break;
	    case 12: case 13: case 14:
		x = bw/2; y = 0;	/* top center */
		break;
	    case 15: case 16:
		x = bw; y = 0;		/* top right */
		break;
	    }
	}

	/* done */
	*xp = x;
	*yp = y;
}

void
Annots::linestart (int tx, int ty, int l, int r, int a, int d, int x, int y, int *x0p, int *y0p)
{
	int tlx = l + ANNOT_ATB, trx = r + ANNOT_ATB, tay = a + ANNOT_ATB, tdy = d + ANNOT_ATB;
	int dx = tx - tlx, dy = ty - tay;

	boxstart (tlx+trx, tdy+tay, x-dx, y-dy, x0p, y0p);
	*x0p += dx;
	*y0p += dy;
}

void
Annots::placed (Annot &a, const char *win, int tx, int ty, int x0, int y0, int x, int y)
{
	a.tdx = tx - x;
	a.tdy = ty - y;
	a.ldx = x0 - x;
	a.ldy = y0 - y;
	a.x0 = x;
	a.y0 = y;
	a.win = win;
	a.active = true;
	a.worldok = false;
}
