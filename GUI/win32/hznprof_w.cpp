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
/* hznprof_w.cpp: see hznprof_w.h.  56, requested by Forrest Cowcat. */

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>

#include "astro.h"
#include "host.h"
#include "xedata.h"
#include "hznprof_w.h"
#include "viewres_w.h"

#define	PSTEP	degrad(1)	/* max alt or az step in profile, rads */

HorizonProfile &
horizon ()
{
	static HorizonProfile h;

	h.start();
	return (h);
}

int hznp_n () { return (horizon().n()); }
void hznp_profile (int i, double *altp, double *azp) { horizon().at (i, altp, azp); }
double hznp_alt (double az) { return (horizon().alt (az)); }

void
HorizonProfile::start ()
{
	if (up)
	    return;
	up = true;
	vr_bflag ({"Horizon", "UseDisplacement", "set"}, usedispl);
	vr_bres ({"Horizon", "Displacement", "value"}, "", displ);
	vr_bres ({"Horizon", "MapFilename", "value"}, "", file);
	choose (usedispl);
}

void
HorizonProfile::choose (int d)
{
	if (d)
	    buildCon();
	else if (rdmap() < 0) {
	    d = 1;		/* revert back */
	    buildCon();
	}
	usedispl = d;
}

int
HorizonProfile::n ()
{
	if (smoothed && !isSmoothed)
	    smooth();
	return ((int)profile.size());
}

void
HorizonProfile::at (int i, double *altp, double *azp)
{
	const P &p = profile.at ((size_t)i);

	*altp = p.a;
	*azp = p.z;
}

/* given an az, return the horizon altitude, both in rads. */
double
HorizonProfile::alt (double az)
{
	if (smoothed && !isSmoothed)
	    smooth();
	if (profile.empty())
	    return (0);

	/* binary bracket */
	range (&az, 2*PI);
	int t = (int)profile.size() - 1, b = 0;
	while (b < t-1) {
	    int m = (t+b)/2;
	    if (az < profile[(size_t)m].z)
		t = m;
	    else
		b = m;
	}

	const P &pt = profile[(size_t)t], &pb = profile[(size_t)b];
	double daz = pt.z - pb.z;
	if (b == t || daz == 0)
	    return (pb.a);
	return (pb.a + (az - pb.z)*(pt.a - pb.a)/daz);
}

/* add alt/az to the profile: remove all entries from this az to the previous one.
 * call with start=1 to initialize the "previous" position. */
void
HorizonProfile::add (int start, double newalt, double newaz)
{
	if (profile.empty())
	    return;

	/* first time pick closest smaller entry as prev */
	if (start)
	    for (prev = 0; prev + 1 < profile.size(); prev++)
		if (profile[prev+1].z >= newaz)
		    break;
	if (prev >= profile.size())
	    prev = profile.size() - 1;

	/* break in two when crossing through north */
	if (profile[prev].z > newaz + PI) {
	    double dz0 = 2*PI-profile[prev].z;
	    double dz = dz0 + newaz;
	    double alt0 = profile[prev].a + dz0*(newalt-profile[prev].a)/dz;
	    add (0, alt0, 2*PI);
	    prev = 0;
	    profile[prev].a = alt0;
	    profile[prev].z = 0;
	    add (0, newalt, newaz);
	    return;
	} else if (newaz > profile[prev].z + PI) {
	    double dz0 = 0-profile[prev].z;
	    double dz = dz0 - (2*PI - newaz);
	    double alt0 = profile[prev].a + dz0*(newalt-profile[prev].a)/dz;
	    add (0, alt0, 0.0);
	    prev = profile.size() - 1;
	    profile[prev].a = alt0;
	    profile[prev].z = 2*PI;
	    add (0, newalt, newaz);
	    return;
	}

	/* remove portion from (prev .. new] */
	auto at = [this] (size_t i) { return (profile.begin() + (std::ptrdiff_t)i); };
	if (profile[prev].z < newaz) {
	    size_t e = ++prev;
	    while (e < profile.size() && profile[e].z <= newaz)
		e++;
	    profile.erase (at (prev), at (e));
	} else if (profile[prev].z > newaz) {
	    size_t b = prev;
	    while (b > 0 && profile[b-1].z >= newaz)
		b--;
	    profile.erase (at (b), at (prev));
	    prev = b;
	} else { /* the same az */
	    profile[prev].a = newalt;
	    return;
	}

	/* insert new entry at prev */
	profile.insert (at (prev), P {newaz, newalt});

	/* no longer smoothed */
	isSmoothed = false;
}

/* open the horizon map file and create a profile smoothed by increasing az, with complete coverage
 * from 0..360 degrees. return 0 if ok, else -1 */
int
HorizonProfile::rdmap ()
{
	std::string fn = file;
	char buf[1024];
	FILE *fp = fopend (&fn[0], "auxil", "r");	/* try Private then Shared area */

	if (!fp)
	    return (-1);
	profile.clear();
	isSmoothed = false;
	while (fgets (buf, sizeof(buf), fp)) {
	    double a, z;
	    if (sscanf (buf, "%lf %lf", &z, &a) != 2)
		continue;
	    z = degrad(z);
	    a = degrad(a);
	    radecrange (&z, &a);
	    profile.push_back (P {z, a});
	}
	fclose (fp);
	if (profile.empty()) {
	    host_msg (1, "%s:\nContains no horizon entries.\nReverting to constant displacement", fn.c_str());
	    buildCon();
	    return (-1);
	}
	host_msg (0, "%s:\nRead %d horizon entr%s.", fn.c_str(), (int)profile.size(), profile.size() == 1 ? "y" : "ies");
	smooth();
	return (0);
}

/* fill the profile with a constant elevation model */
void
HorizonProfile::buildCon ()
{
	profile.assign (1, P {0, degrad(strtod (displ.c_str(), NULL))});
	smooth();
}

/* make sure the profile has complete coverage from 0..360 degrees with
 * no steps in Alt or Az greater than PSTEP. */
void
HorizonProfile::smooth ()
{
	if (profile.empty())
	    return;
	std::stable_sort (profile.begin(), profile.end(), [] (const P &a, const P &b) { return (a.z < b.z); });

	/* seed with 0 crossing */
	double alt0 = profile[0].a;
	std::vector<P> nw (1, P {0, alt0});
	for (size_t i = 0; i <= profile.size(); i++) {
	    bool last = i == profile.size();
	    double la = nw.back().a, lz = nw.back().z;
	    double da = (last ? alt0 : profile[i].a) - la;
	    double dz = (last ? 2*PI : profile[i].z) - lz;
	    int na = (int)ceil(fabs(da)/PSTEP), nz = (int)ceil(fabs(dz)/PSTEP);
	    int nn = na > nz ? na : nz;
	    for (int j = 1; j <= nn; j++)
		nw.push_back (P {lz + j*dz/nn, la + j*da/nn});
	}
	profile.swap (nw);
	isSmoothed = true;
}

void
HorizonProfile::save ()
{
	std::string fn = std::string (xehost().privateDir()) + "/" + file;
	FILE *fp = fopen (fn.c_str(), "w");

	if (!fp) {
	    host_msg (1, "%s:\n%s", fn.c_str(), strerror (errno));
	    return;
	}
	for (const P &p : profile)
	    fprintf (fp, "%8.4f %8.4f\n", raddeg(p.z), raddeg(p.a));
	fclose (fp);
	editing = false;
}
