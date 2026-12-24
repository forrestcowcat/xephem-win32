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
/* asteroids.cpp: see asteroids.h.  64, requested by Forrest Cowcat. */

#include "asteroids.h"		/* net.h first (winsock), as dss.cpp */

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "zlib.h"

#include "host.h"
#include "patchlevel.h"
#include "xedata.h"

namespace {

const double DIMMAG = 13;		/* dimmest mag to be saved in "bright" file */

struct Source {
    const char *name, *prefix, *host, *path, *script;
    long size;				/* about how many bytes, if the server does not say */
    const char *notes;			/* $XCN */
};

const char mpcnotes[] =
    "# ================================================================================\n"
    "#                       The Minor Planet Center Orbit Database\n"
    "# ================================================================================\n"
    "# XEphem Catalog Notes. (XCN)\n"
    "# ---------------------------\n"
    "# MPC Orbit Database\n"
    "# * The MPC Orbit Database (MPCORB) is available for downloading from the anon-ftp\n"
    "#   link https://www.minorplanetcenter.net/iau/MPCORB/.\n"
    "#   Download either the complete file or daily updates.\n"
    "# * Note that the security features used in  this  ftp  server require  that  your\n"
    "#   machine be found  in  a  \"reverse DNS lookup\"  in order to access this site. A\n"
    "#   number  of  ISPs  do not properly DNS-register their IP addresses: attempts at\n"
    "#   access from such ISPs will  fail.  You  should  complain  to  your ISP if your\n"
    "#   machine cannot access this ftp server.\n"
    "# * You must  also  ensure  that  you have set your anonymous ftp password in your\n"
    "#   browser. This password must  contain the \"@\" character. The default values for\n"
    "#   this setting in  browsers  such  as  Netscape  and Mozilla will NOT work. (New\n"
    "#   requirement 2003 Aug. 27)\n"
    "#\n"
    "#    License and Acknowledgements.\n"
    "#    ----------------------------\n"
    "#    This file contains published orbital elements for  all  numbered  and\n"
    "#    unnumbered multi-opposition minor planets for which it is possible to\n"
    "#    make reasonable predictions.  It also includes published elements for\n"
    "#    recent one-opposition  minor planets  and is  intended to be complete\n"
    "#    through the last issued  Daily Orbit  Update  MPEC.  As  such  it  is\n"
    "#    intended to be of interest primarily to astrometric observers.\n"
    "#\n"
    "#    Software programs may include this datafile amongst their datasets,as\n"
    "#    long as this header is included (it is acceptable if it is  contained\n"
    "#    in a file separate from the actual data) and that proper  attribution\n"
    "#    to the Minor Planet Center is given.  Credit to the  individual orbit\n"
    "#    computers is implicit by the inclusion of a reference and the name of\n"
    "#    the orbit computer on each orbit record. Information on how to obtain\n"
    "#    updated copies of the datafile must also be included.\n"
    "#\n"
    "#    The work of the individual astrometric observers,without whom none of\n"
    "#    the work of the Minor Planet Center would be possible, is  gratefully\n"
    "#    acknowledged.\n"
    "#\n"
    "#    New versions of this file, updated on a daily basis,will be available\n"
    "#    at: https://www.minorplanetcenter.net/iau/MPCORB/MPCORB.DAT\n"
    "#    These  files  are  rebuilt  each  night,  generally between 02:00 and\n"
    "#    03:00 EST  (07:00  and 08:00 UT), except during the short period each\n"
    "#    month  when  the  next  batch  of   Minor  Planet Circulars are being\n"
    "#    prepared.\n"
    "# ================================================================================\n";

const char lowellnotes[] =
    "# ================================================================================\n"
    "#                 The Lowell Asteroid Orbital Elements Database\n"
    "# ================================================================================\n"
    "# Introduction\n"
    "#       astorb.dat is an ASCII file of high-precision osculating orbital elements,\n"
    "# ephemeris uncertainties, and some additional data for all the numbered asteroids\n"
    "# and the vast majority of  unnumbered  asteroids (multi-apparition and single-ap-\n"
    "# parition) for which it is possible to make reasonably determinate computations.\n"
    "#       It is currently about 83 Mb in size in its compressed form(astorb.dat.gz)\n"
    "# 305 Mb in  size when  decompressed  (astorb.dat).\n"
    "# Each  orbit,  based on astrometric observations\n"
    "# downloaded from the Minor Planet Center, occupies one 266-column record.\n"
    "#\n"
    "#                          Special Features of astorb.dat\n"
    "#       There are three primary differences between our  database and conventional\n"
    "# asteroid orbit files.\n"
    "#       First, we update the database daily. Thus,  observations in each new batch\n"
    "# of Minor Planet Circulars will be used in new  orbits on a  monthly  basis,  and\n"
    "# those in the Minor Planet Electronic Circulars shortly after they are published.\n"
    "# Other changes, such as the addition of orbits resulting from our own astrometric\n"
    "# observations  and the computation of current ephemeris uncertainties, are  being\n"
    "# made  on  a  quasi-daily basis. Automatic daily updates commence at 8 hr UT. The\n"
    "# updating  process  is  generally  completed  by 10:00 UT. On the UT date of full\n"
    "# Moon, the updating process is not completed until 14 hr UT or later.\n"
    "#\n"
    "#       Second,  all  the  orbits  in a given version of the file have an epoch of\n"
    "# osculation near the  present.  Consequently,  the ephemerides of most non-Earth-\n"
    "# -approaching asteroids can be computed to  arcsec accuracy or better within \302\261 50\n"
    "# days of the epoch using a 2-body ephemeris program.\n"
    "#\n"
    "#       Third, current and future ephemeris uncertainties are given.Observers will\n"
    "# readily be able to  estimate  whether  asteroids are likely  to  be within their\n"
    "# telescopes' fields  of  view,  and  they  will  better  be  able  to  prioritize\n"
    "# astrometric targets.\n"
    "#\n"
    "# ================================================================================\n"
    "# XEphem Catalog Notes. (XCN)\n"
    "# ---------------------------\n"
    "#\n"
    "# AstLowell.edb\n"
    "# astorb is a set of elements for 30k+ asteroids maintained by Lowell\n"
    "# Observatory. See https://ftp.lowell.edu/pub/elgb/astorb.html. From the\n"
    "# Acknowledgments section of same:\n"
    "#   The research and computing needed to generate astorb.dat were funded\n"
    "#   principally by NASA grant NAGW-1470, and in part by the Lowell Observatory\n"
    "#   endowment. astorb.dat may be freely used, copied, and transmitted provided\n"
    "#   attribution to Dr. Edward Bowell and the aforementioned funding sources is\n"
    "#   made.\n"
    "# ================================================================================\n";

const Source sources[] = {
    {"Minor Planet Center", "AstMPC", "www.minorplanetcenter.net", "/iau/MPCORB/MPCORB.DAT.gz", "mpcorb2edb.pl",
	80000000, mpcnotes},
    {"Lowell Observatory", "AstLowell", "ftp.lowell.edu", "/pub/elgb/astorb.dat.gz", "astorb2edb.pl",
	90000000, lowellnotes},
};

/* columns first to last, from 1 (sub s) */
std::string
cols (const std::string &l, size_t first, size_t last)
{
	return (first > l.size() ? std::string () : l.substr (first - 1, last - first + 1));
}

/* perl's "text" + 0 */
double
num (const std::string &s)
{
	size_t i = s.find_first_not_of (" \t");

	if (i == std::string::npos || !(isdigit ((unsigned char)s[i]) || strchr ("+-.", s[i])))
	    return (0);
	return (strtod (s.c_str() + i, NULL));
}

double num (const std::string &l, size_t first, size_t last) { return (num (cols (l, first, last))); }

/* a number as perl prints it */
std::string
str (double v)
{
	char buf[64];

	snprintf (buf, sizeof(buf), "%.15g", v == 0 ? 0.0 : v);
	return (buf);
}

/* month and day of MPC's packed dates: 1-9, A (10), B .. (mpcdecode) */
int
unpack (const std::string &s)
{
	if (s.empty())
	    return (0);
	return (isdigit ((unsigned char)s[0]) ? s[0] - '0' : 10 + s[0] - 'A');
}

std::string
strip (const std::string &s)
{
	size_t a = s.find_first_not_of (' '), b = s.find_last_not_of (' ');

	return (a == std::string::npos ? "" : s.substr (a, b - a + 1));
}

/* whether it's ever bright */
bool
everBright (double a, double e, double H)
{
	double per = a*(1 - e), aph = a*(1 + e);

	if (per < 1.1 && aph > .9)
	    return (true);		/* might be in the back yard some day :-) */
	return (!(H + 5*(.43429*log (per*fabs (per - 1))) > DIMMAG));
}

} // namespace

std::string
ast_line (AstSource s, const std::string &l, bool &started, bool &bright)
{
	std::string name, date;
	double i, O, o, a, e, M, H, G;

	if (s == AST_MPC) {
	    if (l.compare (0, 11, "-----------") == 0) {
		started = true;
		return ("");
	    }
	    if (!started)
		return ("");
	    for (char c : cols (l, 167, 194))
		if (c != '(' && c != ')')
		    name += c;
	    name = strip (name);
	    if (name.empty())
		return ("");
	    i = num (l, 60, 68);
	    O = num (l, 49, 57);
	    o = num (l, 38, 46);
	    a = num (l, 93, 103);
	    e = num (l, 71, 79);
	    M = num (l, 27, 35);
	    H = num (l, 9, 13);
	    if (H == 0)
		H = 100;		/* beware blank field */
	    G = num (l, 15, 19);
	    double y = num (l, 22, 23);
	    switch (toupper ((unsigned char)l[20])) {
	    case 'I': y += 1800; break;
	    case 'J': y += 1900; break;
	    case 'K': y += 2000; break;
	    }
	    date = str (unpack (cols (l, 24, 24))) + "/" + str (unpack (cols (l, 25, 25))) + "/" + str (y);
	} else {
	    std::string nr;
	    for (char c : cols (l, 1, 6))
		if (!isspace ((unsigned char)c))
		    nr += c;
	    name = strip (cols (l, 8, 25));
	    if (num (nr) != 0)
		name = str (num (nr)) + " " + name;
	    i = num (l, 149, 157);
	    O = num (l, 138, 147);
	    o = num (l, 127, 136);
	    a = num (l, 170, 181);
	    e = num (l, 159, 168);
	    M = num (l, 116, 125);
	    H = num (l, 43, 47);
	    G = num (l, 49, 53);
	    if (a == 0)
		return ("");		/* skip obviously bogus entries */
	    date = str (num (l, 111, 112)) + "/" + str (num (l, 113, 114)) + "/" + str (num (l, 107, 110));
	}
	bright = everBright (a, e, H);
	return (name + ",e," + str (i) + "," + str (O) + "," + str (o) + "," + str (a) + ",0," + str (e) + "," + str (M) + "," +
	    date + ",2000.0," + str (H) + "," + str (G) + "\n");
}

const char *AstFetch::name (AstSource s) { return (sources[s].name); }
const char *AstFetch::prefix (AstSource s) { return (sources[s].prefix); }

int
AstFetch::files (const std::string &dir, char msg[])
{
	const Source &s = sources[src];
	time_t t = time (NULL);
	struct tm *g = gmtime (&t);

	close();
	n[0] = n[1] = 0;
	bfn = dir + "/" + s.prefix + ".edb";
	dfn = dir + "/" + s.prefix + "_dim.edb";
	brt = fopen (bfn.c_str(), "w");
	dim = brt ? fopen (dfn.c_str(), "w") : NULL;
	if (!dim) {
	    (void) snprintf (msg, 1024, "%s:\n%s", (brt ? dfn : bfn).c_str(), syserrstr());
	    close();
	    return (-1);
	}
	for (FILE *f : {brt, dim})
	    fprintf (f, "# Asteroids %s brighter than %g.\n"
		"# Data is from https://%s%s\n"
		"# Generated by XEphem %s, as %s, (c) 2000 Elwood Downey\n"
		"# Processed %d-%d-%d %d:%d:%d UTC\n%s",
		f == brt ? "ever" : "never", DIMMAG, s.host, s.path, PATCHLEVEL, s.script, g->tm_year + 1900, g->tm_mon + 1,
		g->tm_mday, g->tm_hour, g->tm_min, g->tm_sec, s.notes);

	z_stream *z = new z_stream;
	memset (z, 0, sizeof(*z));
	inflateInit2 (z, 16 + MAX_WBITS);	/* gzip wrapper, as gunzip */
	zs = z;
	return (0);
}

int
AstFetch::open (const std::string &dir, char msg[])
{
	const Source &s = sources[src];
	char buf[1024];
	bool ok = false;

	(void) snprintf (buf, sizeof(buf), "GET https://%s%s HTTP/1.0\r\nHost: %s\r\nUser-Agent: xephem/%s\r\n\r\n", s.host, s.path, s.host,
	    PATCHLEVEL);
	close();
	if (httpsGET (s.host, buf, msg, &sfd) < 0) {
	    sfd.fd = -1;
	    return (-1);
	}
	std::string first;
	while (ssl_recvline (&sfd, buf, sizeof(buf)) > 1) {
	    if (first.empty()) {
		first = buf;
		ok = strstr (buf, " 200") != NULL;
	    }
	    if (strncasecmp (buf, "Content-Length:", 15) == 0)
		total = atol (buf + 15);
	}
	if (!ok) {
	    (void) snprintf (msg, 1024, "%s:\n%s", s.host, first.empty() ? "no answer" : first.c_str());
	    close();
	    return (-1);
	}
	/* files() closes first: keep the connection */
	XE_SSL_FD keep = sfd;
	long t = total;
	sfd = {-1, NULL};
	if (files (dir, msg) < 0) {
	    sfd = keep;
	    close();
	    return (-1);
	}
	sfd = keep;
	total = t > 0 ? t : s.size;
	return (0);
}

bool
AstFetch::readable () const
{
	fd_set rset;
	struct timeval tv = {0, 0};

	if (sfd.fd < 0)
	    return (false);
#ifndef XEPHEM_NO_SSL
	if (sfd.ssl && SSL_pending (sfd.ssl) > 0)
	    return (true);
#endif
	FD_ZERO (&rset);
	FD_SET (sfd.fd, &rset);
	return (select (sfd.fd + 1, &rset, NULL, NULL, &tv) > 0);
}

void
AstFetch::line (const std::string &l)
{
	bool bright = false;
	std::string e = ast_line (src, l, started, bright);

	if (!e.empty()) {
	    fputs (e.c_str(), bright ? brt : dim);
	    n[bright ? 0 : 1]++;
	}
}

void
AstFetch::digest (const char *p, size_t len)
{
	while (len > 0) {
	    const char *nl = (const char *)memchr (p, '\n', len);
	    if (!nl) {
		part.append (p, len);
		return;
	    }
	    part.append (p, (size_t)(nl - p));
	    line (part);
	    part.clear();
	    len -= (size_t)(nl + 1 - p);
	    p = nl + 1;
	}
}

int
AstFetch::feed (const char *p, int len, char msg[])
{
	z_stream *z = (z_stream *)zs;
	static char out[65536];

	got += len;
	z->next_in = (Bytef *)const_cast<char *>(p);
	z->avail_in = (uInt)len;
	do {
	    if (zend) {			/* gunzip also takes another member after this one */
		if (z->avail_in == 0)
		    break;
		inflateReset (z);
		zend = false;
	    }
	    z->next_out = (Bytef *)out;
	    z->avail_out = sizeof(out);
	    int r = inflate (z, Z_NO_FLUSH);
	    digest (out, sizeof(out) - z->avail_out);
	    if (r == Z_STREAM_END)
		zend = true;
	    else if (r != Z_OK && r != Z_BUF_ERROR) {
		(void) snprintf (msg, 1024, "gzip: %s", z->msg ? z->msg : "bad data");
		return (-1);
	    }
	} while (z->avail_in > 0 || z->avail_out == 0);
	return (1);
}

/* the end of the data; close the files */
int
AstFetch::finish (char msg[])
{
	bool ok = zend;

	if (ok && !part.empty())
	    line (part);		/* a last line without its \n */
	part.clear();
	if (!ok)
	    (void) snprintf (msg, 1024, "%s: the file ended too soon", sources[src].name);
	else if (n[0] + n[1] == 0) {
	    (void) snprintf (msg, 1024, "%s: no asteroids in the file", sources[src].name);
	    ok = false;
	} else if (ferror (brt) || ferror (dim) || fflush (brt) != 0 || fflush (dim) != 0) {
	    (void) snprintf (msg, 1024, "%s:\n%s", bfn.c_str(), syserrstr());
	    ok = false;
	}
	if (ok) {			/* close() removes only what is still open */
	    fclose (brt);
	    fclose (dim);
	    brt = dim = NULL;
	}
	close();
	return (ok ? 0 : -1);
}

int
AstFetch::step (char msg[])
{
	char buf[16384];
	int s = ssl_readbytes (&sfd, (unsigned char *)buf, sizeof(buf));

	if (s < 0) {
	    (void) snprintf (msg, 1024, "%s: read error", sources[src].name);
	    close();
	    return (-1);
	}
	if (s == 0)
	    return (finish (msg));
	if (feed (buf, s, msg) < 0) {
	    close();
	    return (-1);
	}
	return (1);
}

int
AstFetch::percent () const
{
	return (total > 0 ? (int)(got < total ? got*100.0/(double)total : 100) : 0);
}

void
AstFetch::close ()
{
	if (zs) {
	    inflateEnd ((z_stream *)zs);
	    delete (z_stream *)zs;
	    zs = NULL;
	}
	if (sfd.ssl)
	    SSL_free (sfd.ssl);
	if (sfd.fd >= 0)
	    net_close (sfd.fd);
	sfd = {-1, NULL};
	if (brt) {
	    fclose (brt);
	    (void) remove (bfn.c_str());
	}
	if (dim) {
	    fclose (dim);
	    (void) remove (dfn.c_str());
	}
	brt = dim = NULL;
	part.clear();
	zend = started = false;
	got = total = 0;
}
