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
/* hznprof_w.h: the local horizon without its dialog (56, requested by Forrest Cowcat): the profile the
 * Sky View draws and clips by, from GUI/xephem/hznmenu.cpp.  No Windows headers.
 */
#ifndef HZNPROF_W_H
#define HZNPROF_W_H

#include <string>
#include <vector>

class HorizonProfile
{
    public:
	/* the dialog's settings: XEphem*Horizon... */
	int usedispl = 0;		/* UseDisplacement: one altitude all around, else the file */
	std::string displ, file;	/* Displacement, degrees; MapFilename */
	bool editing = false;		/* Edit with mouse */

	void start (void);		/* hzn_create: the settings, the profile; once */
	void choose (int usedispl);	/* hzn_choose without the update: sets usedispl to what worked */
	void save (void);		/* hzn_save_cb; stops editing */

	/* what data/skydraw.cpp asks: hznNProfile, hznProfile, hznAlt */
	int n (void);
	void at (int i, double *altp, double *azp);
	double alt (double az);
	void raw (int on) { smoothed = !on; }	/* hznRawProfile */
	void add (int start, double newalt, double newaz);	/* hznAdd */

    private:
	struct P { double z, a; };	/* az/alt profile, rads E of N and up */
	std::vector<P> profile;		/* sorted by inc az */
	bool up = false, smoothed = true, isSmoothed = false;
	size_t prev = 0;		/* add()'s: where the last one went */
	int rdmap (void);
	void buildCon (void);
	void smooth (void);
};

extern HorizonProfile &horizon (void);
/* the same as functions, for SVDraw */
extern int hznp_n (void);
extern void hznp_profile (int i, double *altp, double *azp);
extern double hznp_alt (double az);

#endif /* HZNPROF_W_H */
