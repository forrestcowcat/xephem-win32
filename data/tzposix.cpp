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
/* tzposix.cpp: a TZ setting ("CST6CDT", "EST-10EDT,M10.5.0,M3.5.0") worked out here, for Windows.
 * [patched] 50 (BUGFIXES 31), requested by Forrest Cowcat.
 *
 * XEphem gives each site's rule to the C library in TZ and asks it for the local time.  Windows' C
 * library reads only the name and the offset: whatever follows the comma is ignored and summer time
 * always goes by the rule of the United States, so Sydney's summer time came in the northern summer
 * and Europe's three weeks early.  It also has no local time before 1970.  This is the POSIX rule
 * as glibc reads it; tests/tzposix_test.cpp compares the two for every rule in auxil/xephem_sites.
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xedata.h"

typedef long long i64;

/* one end of summer time */
struct TZRule {
    int kind;		/* 'M' month.week.day, 'J' day 1..365 without Feb 29, 0 day 0..365 */
    int m, w, d;
    long at;		/* seconds after midnight, local time in force until then */
};

/* days from 1970-01-01 to y-m-d, Gregorian */
static i64
days (int y, int m, int d)
{
	i64 yy = m <= 2 ? y - 1 : y;
	i64 era = (yy >= 0 ? yy : yy - 399)/400;
	i64 yoe = yy - era*400;
	i64 doy = (153*(m + (m > 2 ? -3 : 9)) + 2)/5 + d - 1;
	return (era*146097 + yoe*365 + yoe/4 - yoe/100 + doy - 719468);
}

static int
isleap (int y)
{
	return ((y%4 == 0 && y%100 != 0) || y%400 == 0);
}

/* the year of day n from 1970-01-01 */
static int
yearof (i64 n)
{
	int y = 1970 + (int)(n/365);
	while (days (y, 1, 1) > n)
	    y--;
	while (days (y+1, 1, 1) <= n)
	    y++;
	return (y);
}

/* a name: 3 letters or more, or <anything> ; returns what follows, NULL if none */
static const char *
getname (const char *p, char name[], size_t n)
{
	size_t l = 0;

	if (*p == '<') {
	    for (p++; *p && *p != '>'; p++)
		if (l < n-1)
		    name[l++] = *p;
	    if (*p++ != '>')
		return (NULL);
	} else
	    for (; isalpha ((unsigned char)*p); p++)
		if (l < n-1)
		    name[l++] = *p;
	name[l] = '\0';
	return (l < 3 ? NULL : p);
}

/* [+-]h[h][:mm[:ss]] in seconds; returns what follows, NULL if none */
static const char *
gettime (const char *p, long *secs)
{
	int sign = 1;
	long v = 0;

	if (*p == '+' || *p == '-')
	    sign = *p++ == '-' ? -1 : 1;
	if (!isdigit ((unsigned char)*p))
	    return (NULL);
	for (long unit = 3600; ; unit /= 60) {
	    v += strtol (p, NULL, 10)*unit;
	    while (isdigit ((unsigned char)*p))
		p++;
	    if (unit == 1 || *p != ':' || !isdigit ((unsigned char)p[1]))
		break;
	    p++;
	}
	*secs = sign*v;
	return (p);
}

/* ,Mm.w.d[/time] ,Jn[/time] ,n[/time]; returns what follows, NULL if wrong */
static const char *
getrule (const char *p, TZRule &r)
{
	int n = 0;

	if (*p++ != ',')
	    return (NULL);
	r.kind = 0;
	r.m = r.w = r.d = 0;
	r.at = 7200;
	if (*p == 'M') {
	    r.kind = 'M';
	    if (sscanf (p, "M%2d.%1d.%1d%n", &r.m, &r.w, &r.d, &n) != 3 || r.m < 1 || r.m > 12 || r.w < 1
								|| r.w > 5 || r.d > 6)
		return (NULL);
	} else {
	    if (*p == 'J') {
		r.kind = 'J';
		p++;
	    }
	    if (!isdigit ((unsigned char)*p) || sscanf (p, "%3d%n", &r.d, &n) != 1 || r.d > 365)
		return (NULL);
	}
	p += n;
	if (*p == '/')
	    p = gettime (p+1, &r.at);
	return (p);
}

/* when r happens in year y: seconds from 1970, in the local time in force until then */
static i64
when (const TZRule &r, int y)
{
	i64 day;

	if (r.kind == 'M') {
	    i64 first = days (y, r.m, 1);
	    i64 next = r.m == 12 ? days (y+1, 1, 1) : days (y, r.m+1, 1);
	    int dow = (int)(((first + 4)%7 + 7)%7);	/* 1970-01-01 was a Thursday */
	    day = first + (r.d - dow + 7)%7 + 7*(r.w - 1);
	    while (day >= next)
		day -= 7;
	} else if (r.kind == 'J')
	    day = days (y, 1, 1) + r.d - 1 + (isleap (y) && r.d >= 60);
	else
	    day = days (y, 1, 1) + r.d;
	return (day*86400 + r.at);
}

/* no rule given: the United States' as it changed (1967 on; none before) */
static int
usrule (int y, TZRule &beg, TZRule &end)
{
	static const TZRule apr1 = {'M', 4, 1, 0, 7200}, apr5 = {'M', 4, 5, 0, 7200},
	    oct5 = {'M', 10, 5, 0, 7200}, mar2 = {'M', 3, 2, 0, 7200}, nov1 = {'M', 11, 1, 0, 7200},
	    jan6 = {0, 0, 0, 5, 7200}, feb23 = {0, 0, 0, 53, 7200};

	if (y < 1967)
	    return (0);
	beg = y >= 2007 ? mar2 : y >= 1987 ? apr1 : y == 1974 ? jan6 : y == 1975 ? feb23 : apr5;
	end = y >= 2007 ? nov1 : oct5;
	return (1);
}

struct TZSpec {
    char std[32], dst[32];
    long stdoff, dstoff;	/* seconds west */
    int rules;			/* 0: the United States' */
    TZRule beg, end;
};

static int
parse (const char *p, TZSpec &z)
{
	z.dst[0] = '\0';
	z.rules = 0;
	if (*p == ':')
	    p++;
	if (!(p = getname (p, z.std, sizeof(z.std))) || !(p = gettime (p, &z.stdoff)))
	    return (0);
	if (!*p)
	    return (1);
	if (!(p = getname (p, z.dst, sizeof(z.dst)))) {
	    z.dst[0] = '\0';		/* not a rule we know: standard time all year */
	    return (1);
	}
	z.dstoff = z.stdoff - 3600;
	const char *q = gettime (p, &z.dstoff);
	if (q)
	    p = q;
	while (*p && *p != ',')		/* MET-1MET(DST),M3.5.0,M10.5.0 is in xephem_sites */
	    p++;
	z.rules = *p && (p = getrule (p, z.beg)) != NULL && getrule (p, z.end) != NULL;
	return (1);
}

/* whether summer time is on at t */
static int
summer (const TZSpec &z, i64 t)
{
	if (!z.dst[0])
	    return (0);

	i64 lt = t - z.stdoff;
	int y = yearof (lt >= 0 ? lt/86400 : -((-lt + 86399)/86400));
	TZRule beg = z.beg, end = z.end;

	if (!z.rules && !usrule (y, beg, end))
	    return (0);
	if (z.rules && y < 1970)	/* as glibc: a rule's dates start in 1970 (the south: summer) */
	    return (when (beg, 1970) > when (end, 1970));
	i64 on = when (beg, y) + z.stdoff, off = when (end, y) + z.dstoff;
	if (on < off)
	    return (t >= on && t < off);
	return (t >= on || t < off);	/* the south */
}

/* the zone spec (as in TZ) at t, seconds from 1970: seconds west of UTC and the name in force.
 * return 0 if spec makes no sense.
 */
int
tz_posix (const char *spec, long long t, long *west, char name[], size_t n)
{
	TZSpec z;

	/* 71: the plain names, which have no offset for parse(); Windows' localtime() knows nothing before 1970 */
	if (spec && (!strcmp (spec, "UTC") || !strcmp (spec, "GMT"))) {
	    *west = 0;
	    snprintf (name, n, "%s", spec);
	    return (1);
	}
	/* 72: a site without a rule: UTC, without a name, as glibc has it for an empty TZ */
	if (spec && !strcmp (spec, ":")) {
	    *west = 0;
	    name[0] = '\0';
	    return (1);
	}
	if (!spec || !parse (spec, z))
	    return (0);
	int s = summer (z, t);
	*west = s ? z.dstoff : z.stdoff;

	/* tz_fromsys reads the local clock back as standard time before it takes the name: the same
	 * except in the last hour of summer time
	 */
	if (s)
	    s = summer (z, t - z.dstoff + z.stdoff);
	snprintf (name, n, "%s", s ? z.dst : z.std);
	return (1);
}
