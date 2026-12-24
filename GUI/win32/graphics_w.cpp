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
/* graphics_w.cpp: see graphics_w.h.  58, requested by Forrest Cowcat. */

#include "w32.h"

#include <string>

#include <cowkit_motif/Xlib/XPresenter.h>
#include <cowkit_x11/graphics/gfxhud.h>
#include <cowkit_x11/graphics/gfxwin_win32.h>
#include "graphics_w.h"
#include "look_w.h"
#include "mainmodel.h"
#include "viewres_w.h"

namespace gfx = cowkit::graphics;

static const struct Opt {
    const char *res, *name, *def;
    bool onoff;
} opts[] = {
    {"Win32GraphicsAPI", "api", "auto", false},
    {"Win32PerformanceDisplay", "hud", "True", true},
    {"Win32HDR", "hdrswitch", "True", true},
    {"Win32Shadows", "shadows", "True", true},
    {"Win32VerticalSync", "vsync", "True", true},
    {"Win32DrawnBy", "draw", "cpu", false},	/* 60: cpu, gpu */
    {"Win32MSAA", "msaa", "4", false},		/* off, 2, 4, 8 */
};

static void
keep (const std::string &name, const std::string &value)
{
	for (const Opt &o : opts)
	    if (name == o.name)
		look_keep (o.res, o.onoff ? (value == "on" ? "True" : "False") : value.empty() ? "auto" : value.c_str(),
											    o.def);
	if (name == "draw")		/* the views again, the other way */
	    mainmodel().redraw (1);
}

/* 72: the performance display in the Sky View's colours: the Sun's, those of M objects, the Milky Way's edge */
void
graphics_colors (void)
{
	gfx::setTextColors (vr_color ("sunColor"), vr_color ("otherObjColor"), vr_color ("SkyMWColor"));
}

void
graphics_start (void)
{
	gfx::setProductName ("XEphem");
	for (const Opt &o : opts) {
	    const char *v = w32_res().getApp (o.res);
	    gfx::setOption (o.name, v ? v : o.def);
	}
	gfx::setKeeper (keep);
	graphics_colors();
	cowkit::motif::XPresenter::prefer (gfx::options().api);
}

void
graphics_text (bool modern)
{
	gfx::setTextPainter (modern ? &gfx::windowsTextPainter() : nullptr);
}
