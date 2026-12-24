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
/* moviewin_w.cpp: the movie loop: moviemenu.cpp for Windows.  68, requested by Forrest Cowcat.
 * A frame is a copy of a view's picture with its time under it.
 */
#include "w32.h"	/* first: see there */

#include <stdio.h>

#include <algorithm>
#include <memory>

#include <cowkit_motif/Xm/ScrolledW_win32.h>
#include "dlg_w.h"
#include "host.h"
#include <cowkit_motif/Xm/Theme_win32.h>
#include "mainmodel.h"
#include "movwin_w.h"
#include "pngfile.h"
#include "xedata.h"

using namespace cowkit::motif;
using namespace dlg;

namespace {

enum { ML_DELONE = 100, ML_DELALL, ML_SAVE, ML_CLOSE, ML_HELP, ML_BACK, ML_FWRD, ML_BOUNCE, ML_FRAME, ML_RATE, ML_L1, ML_L2 };
const UINT_PTR kTick = 68;

class MovieWin : public ViewWin
{
    public:
	MovieWin () : ViewWin ("Movie", NULL) {}
	void update (Now *, int) override {}
	void newdb (int) override {}
	void add (const XCanvas &cv, const std::string &stamp);
    protected:
	void create (void) override;
	void layout (int w, int h) override;
	void command (int id) override;
	void popdown (void) override { stop(); }
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	std::vector<std::unique_ptr<XCanvas>> frames;
	XCanvas pic;				/* what is shown */
	HWND frame_w = NULL, rate_w = NULL;
	bool bouncing = false;			/* currently moving backwards */
	bool looping = false;
	int now (void) const { return (frame_w ? win32::scaleGetValue (frame_w) : 0); }
	int count (void) const { return ((int)frames.size()); }
	void show (int i);			/* < 0: a blank image */
	void frame (int i);			/* the scale too */
	void range (void) { win32::scaleSetRange (frame_w, 0, std::max (count()-1, 1)); }	/* keep max > 0 */
	void rate (int r);
	void stop (void);
	void step (int d);
	void tick (void);
	void save (void);
};

/* ml_create_shell */
void
MovieWin::create ()
{
	std::vector<ViewMenu> m = {
	    {"&Control", {
		{"Delete &current frame", "Delete the current frame from the movie", ML_DELONE, NULL, 0, 0},
		{"&Delete all frames", "Delete the entire movie", ML_DELALL, NULL, 0, 0},
		{"&Save frames ...", "Save each movie frame to individual files", ML_SAVE, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Close", "Close this window", ML_CLOSE, NULL, 0, 0}}},
	    {"&Help", {
		{"on &Movies...", "Get more help on making and viewing movies", ML_HELP, NULL, 0, 0}}},
	};
	makeWindow ("xephem Movie", m, 500, 500);
	vw_help (hwnd, ML_HELP, "Movie");
	vw_control (hwnd, L"STATIC", "Frame selection:", LB, 0, 0, 0, 0, ML_L1, NULL);
	frame_w = scale (hwnd, ML_FRAME, 0, 1, 0, true, false, L"Displays and sets the movie frame to view", [this] (int i) {
	    /* ml_frame_cb */
	    if (!count()) {
		win32::scaleSetValue (frame_w, 0);
		return;
	    }
	    stop();
	    /* since we keep max at least 1, beware when fewer than 2 frames */
	    frame (std::min (i, count()-1));
	});
	vw_control (hwnd, L"BUTTON", "Bounce", CB, 0, 0, 0, 0, ML_BOUNCE, "Whether to flow forward-backward or forward-reset");
	vw_control (hwnd, L"BUTTON", "Step -1", PB, 0, 0, 0, 0, ML_BACK, "Move to previous frame, wrap to last from first");
	vw_control (hwnd, L"BUTTON", "Step +1", PB, 0, 0, 0, 0, ML_FWRD, "Move to next frame, wrap to first from last");
	vw_control (hwnd, L"STATIC", "Frames per second:", LB, 0, 0, 0, 0, ML_L2, NULL);
	rate_w = scale (hwnd, ML_RATE, 0, 10, 0, true, false, L"Set the number of frames displayed per second", [this] (int r) { rate (r); });
	makeScrolledBody (&pic, win32::DrawingAreaCallbacks(), 1, 1, NULL, 0);
	win32::drawingAreaGraphics (area, false);
}

void
MovieWin::layout (int w, int h)
{
	const int M = 8, H = 150;

	if (!scrolled || !frame_w)
	    return;
	auto at = [this] (int id, int x, int y, int cw, int ch) { MoveWindow (GetDlgItem (hwnd, id), x, y, cw, ch, TRUE); };
	int half = std::max (100, (w - 3*M)/2);
	at (ML_L1, M, 6, half, 20);
	at (ML_FRAME, M, 28, half, 40);
	at (ML_L2, 2*M + half, 6, half, 20);
	at (ML_RATE, 2*M + half, 28, half, 40);
	at (ML_BACK, M, 74, 70, 26);
	at (ML_FWRD, M + 78, 74, 70, 26);
	at (ML_BOUNCE, M + 164, 75, 90, 24);
	MoveWindow (scrolled, 0, H - 42, w, std::max (20, h - (H - 42) - 20), TRUE);
	MoveWindow (stamp_w, 0, h - 20, w, 20, TRUE);
}

/* showFrame */
void
MovieWin::show (int i)
{
	int w = 1, h = 1;

	if (i >= 0 && i < count()) {
	    const XCanvas &f = *frames[(size_t)i];
	    w = f.width();
	    h = f.height();
	}
	win32::scrolledWindowSetWork (scrolled, area, w, h);	/* and pic's size */
	if (i >= 0 && i < count())
	    pic.copyArea (XPen(), *frames[(size_t)i], 0, 0, w, h, 0, 0);
	win32::drawingAreaShow (area);
	char buf[64] = "";
	if (count())
	    snprintf (buf, sizeof(buf), "frame %d of %d", i, count());
	stamp (buf);
}

void
MovieWin::frame (int i)
{
	win32::scaleSetValue (frame_w, i);
	show (i);
}

/* ml_rate_cb */
void
MovieWin::rate (int r)
{
	looping = r > 0 && count() >= 2;
	if (looping)
	    SetTimer (hwnd, kTick, 1000u/(UINT)r, NULL);
	else
	    KillTimer (hwnd, kTick);
}

/* stopLooping */
void
MovieWin::stop ()
{
	if (looping) {
	    rate (0);
	    win32::scaleSetValue (rate_w, 0);
	}
}

/* ml_timer_cb */
void
MovieWin::tick ()
{
	int i = now(), n = count();

	if (n < 2) {
	    stop();
	    return;
	}
	if (bouncing) {
	    if (--i < 0) {
		bouncing = false;
		i = 1;
	    }
	} else if (++i >= n) {
	    if (isset (hwnd, ML_BOUNCE)) {
		bouncing = true;
		i = n-2;
	    } else
		i = 0;
	}
	frame (i);
}

/* ml_fwrd_cb, ml_back_cb */
void
MovieWin::step (int d)
{
	if (!count())
	    return;
	stop();
	set (hwnd, ML_BOUNCE, false);
	frame ((now() + d + count()) % count());
}

/* addPixmap: the time beneath the bottom center */
void
MovieWin::add (const XCanvas &cv, const std::string &st)
{
	int w = cv.width(), h = cv.height(), th = 0;
	XTextExtent e;
	XPen p;

	if (w <= 0 || h <= 0)
	    return;
	if (!st.empty()) {
	    p.font = vr_font ("viewsFont");
	    e = XCanvas::textExtents (p.font, st.c_str(), (int)st.size());
	    th = e.ascent + e.descent + 6;
	}
	auto f = std::make_unique<XCanvas> (w, h + th);
	f->copyArea (XPen(), cv, 0, 0, w, h, 0, 0);
	if (th) {
	    auto rgb = [] (COLORREF c) { return ((uint32_t)(GetRValue (c)<<16 | GetGValue (c)<<8 | GetBValue (c))); };
	    p.fg = rgb (win32::themeColor (COLOR_BTNFACE));
	    f->fillRectangle (p, 0, h, w, th);
	    p.fg = rgb (win32::themeColor (COLOR_BTNTEXT));
	    f->drawString (p, (w - e.width)/2, h + 3 + e.ascent, st.c_str(), (int)st.size());
	}

	open();
	frames.push_back (std::move (f));
	range();
	frame (count()-1);
}

/* saveMovie: <privatedir>/<prefix><nnn>.png */
void
MovieWin::save ()
{
	if (!count()) {
	    host_msg (1, "Movie contains no frames");
	    return;
	}
	std::string prefix = askText (hwnd, "xephem Movie prefix", "Movie files prefix:", "mymovie");
	if (prefix.empty())
	    return;
	watch ([&] {
	    std::vector<unsigned char> rgb;
	    std::string msg;
	    for (int i = 0; i < count(); i++) {
		const XCanvas &f = *frames[(size_t)i];
		size_t n = (size_t)f.width()*(size_t)f.height();
		const uint32_t *px = f.pixels();
		char nnn[32];
		rgb.resize (n*3);
		for (size_t k = 0; k < n; k++) {
		    rgb[3*k] = (unsigned char)(px[k] >> 16);
		    rgb[3*k+1] = (unsigned char)(px[k] >> 8);
		    rgb[3*k+2] = (unsigned char)px[k];
		}
		snprintf (nnn, sizeof(nnn), "%03d.png", i);
		if (png_write ((std::string (xehost().privateDir()) + "/" + prefix + nnn).c_str(), rgb.data(), f.width(), f.height(), msg) < 0) {
		    host_msg (1, "%s", msg.c_str());
		    return;
		}
	    }
	    host_msg (1, "%d frames saved as %s/%s*.png", count(), xehost().privateDir(), prefix.c_str());
	});
}

void
MovieWin::command (int id)
{
	if (id == ML_DELONE && count()) {
	    stop();
	    int i = now();
	    frames.erase (frames.begin() + i);
	    i = std::min (i, count()-1);
	    range();
	    win32::scaleSetValue (frame_w, std::max (i, 0));
	    show (i);
	} else if (id == ML_DELALL && count()) {
	    stop();
	    if (confirm() && ask (hwnd, "Delete entire movie?", {"Yes", "No"}) != 0)
		return;
	    frames.clear();
	    win32::scaleSetValue (frame_w, 0);
	    range();
	    show (-1);
	} else if (id == ML_SAVE)
	    save();
	else if (id == ML_CLOSE)
	    close();
}

LRESULT
MovieWin::message (UINT m, WPARAM w, LPARAM l, bool &done)
{
	if (m == WM_TIMER && w == kTick) {
	    done = true;
	    tick();
	} else if (m == WM_COMMAND && l && HIWORD (w) == BN_CLICKED && (LOWORD (w) == ML_BACK || LOWORD (w) == ML_FWRD)) {
	    done = true;
	    step (LOWORD (w) == ML_FWRD ? 1 : -1);
	}
	return (0);
}

MovieWin &
moviewin ()
{
	static MovieWin w;

	return (w);
}

} // namespace

void
movie_open ()
{
	moviewin().open();
}

void
movie_add (const XCanvas &cv, const std::string &stamp)
{
	moviewin().add (cv, stamp);
}
