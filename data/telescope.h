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
/* telescope.h: what the INDI configuration window does, without the window.  [patched] 68, requested by
 * Forrest Cowcat: from GUI/xephem/scope.cpp and skyfifos.cpp, so that the Win32 front end is the same
 * program.  Sending the time, the place and the object to point at to INDI, getting the weather and where
 * the telescope points; the lines of the two fifos.
 */
#ifndef TELESCOPE_H
#define TELESCOPE_H

#include <functional>
#include <string>

#include "indiprops.h"
#include "astro.h"

#define	TEL_MARK_INT	333	/* marker update interval, ms */

struct TelField {		/* a row of the window: Device.Property.Element, slope and offset as typed */
    std::string value, slope, offset;
};

class Telescope
{
    public:
	explicit Telescope (IndiProps &p) : indi(p) {}

	/* the window: a row by its name ("JD", "GotoRA" ...); a toggle ("EnableEDB", "EnableRADec",
	 * "TelEOD", "SkyMarker"), and turning one off */
	std::function<TelField (const char *name)> field;
	std::function<bool (const char *name)> on;
	std::function<void (const char *name)> off;

	/* the buttons; trouble is told with host_msg */
	void sendJD (void);
	void sendPosix (void);
	void sendPlace (const Now *np);
	bool getWeather (Now *np);		/* true: temperature and pressure are set */

	bool gotoOn (void) const { return (on ("EnableEDB") || on ("EnableRADec")); }
	void point (Now *np, const Obj *op);	/* sc_goto */

	/* every TEL_MARK_INT: 1 when *op is where the telescope points, 0 when it is not known now, -1 when
	 * it can not be (host_msg told why): turn SkyMarker off */
	int marker (Now *np, Obj *op);

    private:
	IndiProps &indi;
	bool names (const char *row1, const char *row2, std::string &dev, std::string &prop,
	    std::vector<std::string> &ele);
	double toINDI (double v, const char *row) const;
	double fromINDI (double v, const char *row) const;
};

/* a line from the inbound fifo: RA:%lf Dec:%lf (J2000) or Alt:%lf Az:%lf, radians.  true: *op is there */
extern bool tel_fifo_in (Now *np, const char *line, Obj *op);
/* the line for the outbound fifo */
extern std::string tel_fifo_out (Obj *op);
#endif /* TELESCOPE_H */
