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
/* eyeps_w.h: the Sky View's eyepieces without their dialog (56, requested by Forrest Cowcat): the
 * list of those placed, the settings the next one gets, the favorite definitions, and their files,
 * from GUI/xephem/skyeyep.cpp.  No Windows headers.
 */
#ifndef EYEPS_W_H
#define EYEPS_W_H

#include <string>
#include <vector>

#include "skydraw.h"

struct FavEyeP {			/* a favorite definition */
    std::string name;
    double w, h;			/* size, rads */
    int isE, isS;			/* elliptical, not rectangular; solid, not outline */
};

class Eyepieces
{
    public:
	enum { MAXNAME = 60 };		/* longest name of a definition, with its \0 */

	/* the dialog's settings; read from the resources by start() */
	int wscale = 50, hscale = 50;	/* EyepW, EyepH: see angle() */
	int pa = 0;			/* EyepA, degrees */
	int lock = 0, telrad = 0, round = 1, solid = 0;
	std::string deffile, posfile;	/* EyePDefFile, EyePPosFile */
	std::vector<FavEyeP> favs;
	std::vector<SVEyePiece> placed;	/* eyep[] */

	/* the first use of the dialog (se_create_eyep_w): the settings, the default files.
	 * true: it read eyepieces to show */
	bool start (void);
	bool started (void) const { return (up); }

	void add (int aamode, double azra, double altdec);		/* se_add */
	bool isOneHere (int aamode, double azra, double altdec) const;	/* se_isOneHere */
	void del (int aamode, double azra, double altdec);		/* se_del */

	bool loadDefs (const std::string &fn);		/* se_loadEyep */
	void saveDefs (const std::string &fn);		/* se_saveFav */
	bool loadPos (const std::string &fn);		/* se_loadPos: true: draw the view again */
	void savePos (const std::string &fn);		/* se_savePos */

	/* the size scales: 1' a step up to 10 degrees, then 10' */
	static int scaleMax (void);
	static double angle (int v);			/* se_getScale, rads */
	static bool scaleFor (double a, int &v);	/* se_setScale; false: it said it is too large */
	/* the calculators; empty: no answer (their label stays as it is) */
	static std::string calc1 (const std::string &fl, const std::string &fp);
	static std::string calc2 (const std::string &afov, const std::string &efl, const std::string &mfl);
	static const char defsuffix[], possuffix[];	/* ".epd", ".epp" */

    private:
	bool up = false;
};

extern Eyepieces &eyepieces (void);

#endif /* EYEPS_W_H */
