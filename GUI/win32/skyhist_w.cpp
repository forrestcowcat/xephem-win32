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
/* skyhist_w.cpp: see skyhist_w.h.  57, requested by Forrest Cowcat. */

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "host.h"
#include "preferences.h"
#include "xedata.h"
#include "skyhist_w.h"

static const char skyhfn[] = "xephem_skyhist";	/* file name to store history */
#define	VERSIONN	5			/* version number */

void
SkyHist::get (const SkyScene &s)
{
	fov = s.sv_vfov;
	altdec = s.sv_altdec;
	azra = s.sv_azra;
	aa_mode = s.aa_mode;
	flip_lr = s.flip_lr;
	flip_tb = s.flip_tb;
	stmag = s.F.stmag;
	ssmag = s.F.ssmag;
	dsmag = s.F.dsmag;
	magstp = s.F.magstp;
	justd = s.justdots;
	eclip = s.want_ec;
	eq = s.want_eq;
	galac = s.want_ga;
	hznmap = s.want_hznmap;
	conb = s.want_conb;
	conf = s.want_conf;
	conn = s.want_conn;
	cona = s.want_cona;
	eyep = s.want_eyep;
	magscale = s.want_magscale;
	automag = s.want_automag;
	cyl_proj = s.cyl_proj;

	grid = s.want_grid;
	autogrid = s.want_autogrid;
	aagrid = s.want_aagrid;
	gridlbl = s.want_gridlbl;
	vgrid = s.vgrid.substr (0, GRIDLEN);
	hgrid = s.hgrid.substr (0, GRIDLEN);

	lbl_lst = s.lblflags[SVL_ST];
	lbl_lfs = s.lblflags[SVL_FS];
	lbl_lss = s.lblflags[SVL_SS];
	lbl_lds = s.lblflags[SVL_DS];
	lbl_bst = s.brightest[SVL_ST];
	lbl_bfs = s.brightest[SVL_FS];
	lbl_bss = s.brightest[SVL_SS];
	lbl_bds = s.brightest[SVL_DS];
	memcpy (type_table, s.F.type_table, sizeof(type_table));
	memcpy (fclass_table, s.F.fclass_table, sizeof(fclass_table));

	winw = s.sv_w;
	winh = s.sv_h;
}

void
SkyHist::put (SkyScene &s) const
{
	/* don't even try to get back a FITS image */
	s.si_off();

	/* restore aa_mode before the scales */
	s.aa_mode = aa_mode;

	/* restore aim and fov */
	s.sv_altdec = altdec;
	s.set_scale (SkyScene::ALTDEC_S, 1);
	s.sv_azra = azra;
	s.set_scale (SkyScene::AZRA_S, 1);
	s.set_fov (fov);
	s.set_scale (SkyScene::FOV_S, 1);

	/* restore flip orientation */
	s.flip_lr = flip_lr;
	s.flip_tb = flip_tb;

	/* restore mag limits and filter settings */
	s.setmaglimits (stmag, ssmag, dsmag, magstp);
	memcpy (s.F.type_table, type_table, sizeof(type_table));
	memcpy (s.F.fclass_table, fclass_table, sizeof(fclass_table));

	/* restore the grid options */
	s.want_grid = grid;
	s.want_autogrid = autogrid;
	s.want_aagrid = aagrid;
	s.want_gridlbl = gridlbl;
	s.vgrid = vgrid;
	s.hgrid = hgrid;

	/* restore labeling options */
	s.lblflags[SVL_ST] = lbl_lst;
	s.lblflags[SVL_FS] = lbl_lfs;
	s.lblflags[SVL_SS] = lbl_lss;
	s.lblflags[SVL_DS] = lbl_lds;
	s.brightest[SVL_ST] = lbl_bst;
	s.brightest[SVL_FS] = lbl_bfs;
	s.brightest[SVL_SS] = lbl_bss;
	s.brightest[SVL_DS] = lbl_bds;

	/* restore other misc options */
	s.justdots = justd;
	s.want_ec = eclip;
	s.want_eq = eq;
	s.want_ga = galac;
	s.want_hznmap = hznmap;
	s.want_conb = conb;
	s.want_conf = conf;
	s.want_conn = conn;
	s.want_cona = cona;
	s.want_eyep = eyep;
	s.want_magscale = magscale;
	s.want_automag = automag;
	s.cyl_proj = cyl_proj;

	/* set to prevent automag from coming on and wiping out restored mags */
	if (!s.want_automag)
	    s.user_automagoff = 1;
}

std::string
SkyHist::summary () const
{
	char str1[32], str2[32], fovstr[32];

	fs_sexa (fovstr, raddeg(fov), 3, 60);
	fs_sexa (str1, aa_mode ? raddeg(altdec) : radhr(azra), 3, 60);
	fs_sexa (str2, raddeg(aa_mode ? azra : altdec), 3, 60);
	return (std::string (cyl_proj ? "Cyl " : "Sph ") + (aa_mode ? "Alt/Az " : "RA/Dec ") + str1 + " " + str2 + " " + fovstr);
}

/* fill fn with full history file name and try to open: ours, else to read the shared one */
static FILE *
openhist (std::string &fn, const char *how)
{
	fn = std::string (xehost().privateDir()) + "/" + skyhfn;
	FILE *fp = fopenh (fn.c_str(), how);

	if (!fp && how[0] == 'r') {
	    fn = std::string (getShareDir()) + "/auxil/" + skyhfn;
	    fp = fopenh (fn.c_str(), how);
	}
	return (fp);
}

void
SkyHistory::start ()
{
	std::string fn, msg;

	if (up)
	    return;
	up = true;
	if (FILE *fp = openhist (fn, "r")) {
	    int r = read (fp, fn.c_str(), msg);
	    host_msg (r < 0, "%s", msg.c_str());
	    fclose (fp);
	}
}

void
SkyHistory::add (const SkyScene &s)
{
	SkyHist h;

	h.get (s);
	h.label = "New entry " + std::to_string (++autonum);
	list.push_back (h);
}

void
SkyHistory::load ()
{
	std::string fn, msg;
	FILE *fp = openhist (fn, "r");

	if (!fp) {
	    host_msg (1, "%s:\n%s", fn.c_str(), strerror (errno));
	    return;
	}
	if (read (fp, fn.c_str(), msg) < 0)
	    host_msg (1, "%s", msg.c_str());
	fclose (fp);
}

void
SkyHistory::save () const
{
	std::string fn;
	FILE *fp = openhist (fn, "w");

	if (!fp) {
	    host_msg (1, "%s:\n%s", fn.c_str(), strerror (errno));
	    return;
	}
	fprintf (fp, "# skyview history file\n");
	fprintf (fp, "Version %d\n", VERSIONN);
	for (size_t i = 0; i < list.size(); i++) {
	    const SkyHist &h = list[i];
	    fprintf (fp, ":%d\n", (int)i);
	    fprintf (fp, "%s\n", h.label.c_str());
	    fprintf (fp, "%g %g %g %d %d %d %d %d %d %d %d\n", h.fov, h.azra, h.altdec, h.stmag, h.ssmag, h.dsmag, h.magstp,
		h.grid, h.autogrid, h.aagrid, h.gridlbl);
	    fprintf (fp, "%*s\n", (int)SkyHist::GRIDLEN, h.vgrid.c_str());
	    fprintf (fp, "%*s\n", (int)SkyHist::GRIDLEN, h.hgrid.c_str());
	    fprintf (fp, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",
		h.winw, h.winh, h.cyl_proj, h.aa_mode, h.flip_lr, h.flip_tb, h.justd, h.eclip, h.galac, h.eq,
		h.hznmap, h.conf, h.conb, h.conn, h.cona, h.eyep, h.magscale, h.automag,
		h.lbl_lst, h.lbl_lfs, h.lbl_lss, h.lbl_lds, h.lbl_bst, h.lbl_bfs, h.lbl_bss, h.lbl_bds,
		h.conr, h.hznclipping);
	    for (char c : h.type_table)
		fprintf (fp, "%c", c ? '1' : '0');
	    fprintf (fp, "\n");
	    for (char c : h.fclass_table)
		fprintf (fp, "%c", c ? '1' : '0');
	    fprintf (fp, "\n");
	}
	fprintf (fp, "# end\n");
	(void) fclose (fp);

	if (pref_get (PREF_CONFIRM) == PREF_CONFIRMON)
	    host_msg (1, "%s saved", fn.c_str());
}

/* load the history file: 0 if ok, else -1; some sort of message is always in msg.  The list is
 * empty after trouble. */
int
SkyHistory::read (FILE *fp, const char *fn, std::string &msg)
{
	const std::string name = std::string (fn) + ":\n";
	char buf[1024];
	int i, v;

	auto err = [&] (const std::string &why) {
	    msg = name + (ferror (fp) ? std::string (strerror (errno)) : feof (fp) ? std::string ("Unexpected EOF\n") : why);
	    list.clear();
	    return (-1);
	};
	auto line = [&] () { return (fgets (buf, sizeof(buf), fp) != NULL); };

	/* first look for Version */
	buf[0] = '\0';
	while (line())
	    if (buf[0] != '#' && buf[0] != '\n')
		break;
	if (sscanf (buf, "Version %d", &v) != 1)
	    return (err (std::string ("No Version line:\n") + buf + "\n"));
	if (!(v <= VERSIONN && v >= VERSIONN-2))
	    return (err ("Wrong version, must be " + std::to_string (VERSIONN) + "."));

	/* now loop over each group of lines defining one History entry */
	list.clear();
	while (line()) {
	    SkyHist h;
	    if (buf[0] == '#' || buf[0] == '\n')
		continue;			/* initial comment */
	    if (sscanf (buf, ":%d", &i) != 1)
		return (err (std::string ("Bogus \":<n>\" line:\n") + buf));

	    if (!line())
		return (err (""));
	    h.label = buf;
	    while (!h.label.empty() && (h.label.back() == '\n' || h.label.back() == '\r'))
		h.label.pop_back();

	    if (!line())
		return (err (""));
	    if (sscanf (buf, "%lg %lg %lg %d %d %d %d %d %d %d %d", &h.fov, &h.azra, &h.altdec, &h.stmag, &h.ssmag, &h.dsmag,
					&h.magstp, &h.grid, &h.autogrid, &h.aagrid, &h.gridlbl) != 11)
		return (err (std::string ("Bogus fov .. \n") + buf));

	    for (std::string *g : {&h.vgrid, &h.hgrid}) {
		char t[SkyHist::GRIDLEN + 1];
		if (!line())
		    return (err (""));
		(void) snprintf (t, sizeof(t), "%*.*s", (int)SkyHist::GRIDLEN, (int)SkyHist::GRIDLEN, buf);
		*g = t;
	    }

	    if (!line())
		return (err (""));
	    int n = sscanf (buf, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
		    &h.winw, &h.winh, &h.cyl_proj, &h.aa_mode, &h.flip_lr, &h.flip_tb, &h.justd, &h.eclip, &h.galac, &h.eq,
		    &h.hznmap, &h.conf, &h.conb, &h.conn, &h.cona, &h.eyep, &h.magscale, &h.automag,
		    &h.lbl_lst, &h.lbl_lfs, &h.lbl_lss, &h.lbl_lds, &h.lbl_bst, &h.lbl_bfs, &h.lbl_bss, &h.lbl_bds,
		    &h.conr, &h.hznclipping);
	    if (v == 4 && n == 27) {
		h.hznclipping = 1;
	    } else if (v == 3 && n == 24) {
		h.lbl_bst = h.lbl_lds;
		h.lbl_lds = h.lbl_lss;
		h.lbl_lss = h.lbl_lfs;
		h.lbl_bss = 10;
		h.lbl_bds = 10;
		h.conr = 0;
		h.hznclipping = 1;
	    } else if (!(v == VERSIONN && n == 28))
		return (err (std::string ("Bogus switches line .. \n") + buf));

	    struct { char *t; size_t n; } tab[2] = {{h.type_table, sizeof(h.type_table)}, {h.fclass_table, sizeof(h.fclass_table)}};
	    for (auto &t : tab) {
		if (!line())
		    return (err (""));
		for (size_t j = 0; j < t.n; j++) {
		    if (buf[j] != '0' && buf[j] != '1')
			return (err (std::string ("Bogus filter line .. \n") + buf));
		    t.t[j] = buf[j] == '1';
		}
	    }
	    list.push_back (h);
	}
	msg = name + "Loaded " + std::to_string (list.size()) + " skyhistory entries.";
	return (0);
}
