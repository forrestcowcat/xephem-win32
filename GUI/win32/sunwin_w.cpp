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
/* sunwin_w.cpp: the Sun view's window (63, requested by Forrest Cowcat): sunmenu.cpp's widgets; the
 * pictures are toolscene_w.cpp's SunScene.
 */
#include "w32.h"

#include <math.h>
#include <stdio.h>

#include <algorithm>

#include <cowkit_motif/Xm/ScrolledW_win32.h>

#include "host.h"
#include "mainmodel.h"
#include "preferences.h"
#include "printwin_w.h"
#include "toolscene_w.h"
#include "viewwin_w.h"
#include "toolwin_w.h"

using namespace cowkit::motif;

namespace {

enum { SU_DOWN = 100, SU_SAVE, SU_BYTYPE, SU_BYSIZE, SU_PRINT, SU_ANNOT, SU_MOVIE, SU_CLOSE, SU_HELP, SU_TYPE = 200, SU_SIZE = 300,
    SU_NOFILES = 999, SU_FILE = 1000 };
const int FILES = 1;		/* the Files menu's place in the bar */

SunScene *the_sun;		/* 68: for sun_annotate */

class SunWin : public ViewWin
{
    public:
	SunWin () : ViewWin ("Sun", "SunViewUp") {}
	void update (Now *np, int how_much) override;
	void newdb (int) override {}
    protected:
	void create (void) override;
	void command (int id) override;
	void layout (int w, int h) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	std::unique_ptr<SunScene> s;		/* the_sun once there */
	std::vector<int> types, sizes;		/* the menus' states */
	std::vector<std::string> files;
	HWND crn = NULL, coords = NULL;
	void fillFiles (HMENU m);		/* sun_fpd_cb */
	void show (bool ok, const std::string &err);
	void input (const win32::DrawingInput &e);
	void radios (void);
};

void
SunWin::create ()
{
	s = std::make_unique<SunScene>();
	the_sun = s.get();
	types.assign (SunScene::types.size(), 0);
	sizes.assign (SunScene::sizes.size(), 0);
	std::vector<ViewMenu> m = {
	    {"&Control", {
		{"&Download latest", "Download latest SOHO image of given Type and Size", SU_DOWN, NULL, 0, 0},
		{"&Save downloaded image", "Save newly downloaded image to local disk", SU_SAVE, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"Filter Files by &Type", "Whether Files restricts choices to Type", SU_BYTYPE, &s->bytype, 0, 0},
		{"Filter Files by S&ize", "Whether Files restricts choices to Size", SU_BYSIZE, &s->bysize, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Print...", "Print the current SOHO image", SU_PRINT, NULL, 0, 0},
		{"&User annotation...", "Draw text and lines on curret SOHO image", VW_ANNOT, NULL, 0, 0},
		{"Add to &movie...\tCtrl+M", "Add current image to movie loop", VW_MOVIE, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Close", "Close this SOHO window", SU_CLOSE, NULL, 0, 0}}},
	    {"&Files", {}},
	    {"&Type", {}},
	    {"&Size", {}},
	    {"&Help", {
		{"&Overview...", NULL, SU_HELP, NULL, 0, 0}}},
	};
	for (size_t i = 0; i < types.size(); i++)
	    m[2].items.push_back (ViewItem {SunScene::types[i].label, "Specify SOHO image type to download", SU_TYPE + (int)i, &types[i], 1, 0});
	for (size_t i = 0; i < sizes.size(); i++)
	    m[3].items.push_back (ViewItem {SunScene::sizes[i].label, "Specify SOHO image size to download", SU_SIZE + (int)i, &sizes[i], 2, 0});
	makeWindow ("xephem Sun view", m, 530, 590);
	vw_help (hwnd, SU_HELP, "Sun");
	crn = vw_control (hwnd, L"STATIC", "", SS_CENTER | SS_NOPREFIX | SS_CENTERIMAGE, 0, 0, 0, 0, 0, NULL);
	coords = vw_control (hwnd, L"STATIC", "", SS_CENTER | SS_NOPREFIX | SS_CENTERIMAGE, 0, 0, 0, 0, 0, NULL);
	fillFiles (GetSubMenu (bar, FILES));
	radios();

	win32::DrawingAreaCallbacks cb;
	cb.resize = [] (int, int) {};
	cb.input = [this] (const win32::DrawingInput &e) { input (e); };
	mapname = "SunMap";
	makeScrolledBody (&s->main, cb, 512, 512, NULL, 0);
	enable (SU_SAVE, false);

	/* the first local picture, if any */
	files = s->gather();
	if (!files.empty()) {
	    std::string err;
	    bool ok = s->load (files[0], err);
	    show (ok, err);
	}
}

void
SunWin::layout (int w, int h)
{
	const int SH = 20;

	/* the stamp has the Carrington number to its right, and the pointer's place above */
	if (coords) {
	    MoveWindow (stamp_w, 0, h - SH, w/2, SH, TRUE);
	    MoveWindow (crn, w/2, h - SH, w - w/2, SH, TRUE);
	    MoveWindow (coords, 0, h - 2*SH, w, SH, TRUE);
	}
	if (scrolled)
	    MoveWindow (scrolled, 0, 0, w, std::max (0, h - 2*SH), TRUE);
}

void
SunWin::radios ()
{
	for (size_t i = 0; i < types.size(); i++)
	    types[i] = (int)i == s->type;
	for (size_t i = 0; i < sizes.size(); i++)
	    sizes[i] = (int)i == s->size;
	checks();
}

/* the names, new each time the menu opens; more columns if lots of files */
void
SunWin::fillFiles (HMENU m)
{
	while (GetMenuItemCount (m) > 0)
	    DeleteMenu (m, 0, MF_BYPOSITION);
	files = s->gather();
	size_t rows = files.size() < 5 ? 5 : (size_t)ceil ((double)files.size()/std::max (1, (int)sqrt((double)files.size()/5.0)));
	rows = std::min (rows, (size_t)40);
	for (size_t i = 0; i < files.size(); i++)
	    AppendMenuW (m, MF_STRING | (i && i % rows == 0 ? MF_MENUBARBREAK : 0), (UINT_PTR)(SU_FILE + i), vw_latin (files[i]).c_str());
	if (files.empty())
	    AppendMenuW (m, MF_STRING | MF_GRAYED, SU_NOFILES, L"(no such files)");
}

void
SunWin::show (bool ok, const std::string &err)
{
	if (!ok) {
	    if (!err.empty())
		host_msg (1, "%s", err.c_str());
	    return;
	}
	radios();
	enable (SU_SAVE, s->canSave());
	win32::scrolledWindowSetWork (scrolled, area, s->main.width(), s->main.height());
	win32::drawingAreaOver (area, sun_annotate);	/* and shows it */
}

void
SunWin::update (Now *np, int)
{
	char buf[64];

	if (!isUp())
	    return;
	stamp (vr_timestamp (np));
	snprintf (buf, sizeof(buf), "CRN: %.6f", SunScene::carrington (np));
	vw_settext (crn, buf);
	win32::drawingAreaOver (area, sun_annotate);	/* and shows it */
}

/* sun_motion_eh; 59: button 1 has hold of the picture */
void
SunWin::input (const win32::DrawingInput &e)
{
	bool b1p = e.type == win32::DrawingInput::ButtonPress && e.button == 1;
	bool b1r = e.type == win32::DrawingInput::ButtonRelease && e.button == 1;
	bool m1 = e.type == win32::DrawingInput::Motion && (e.state & 0x100);

	if (b1p && win32::scrolledWindowRoom (scrolled))
	    hand.press (e.x, e.y);
	if (hand.down && (b1p || m1 || b1r)) {
	    int dx, dy;
	    SetCursor (win32::handCursor());
	    if (m1 && hand.move (e.x, e.y, dx, dy))
		win32::scrolledWindowScroll (scrolled, hand.x0 - e.x, hand.y0 - e.y);
	    if (b1r)
		hand.release();
	    return;
	}
	if (e.type == win32::DrawingInput::Motion && s->ok)
	    vw_settext (coords, s->coords (e.x, e.y));
}

LRESULT
SunWin::message (UINT m, WPARAM w, LPARAM, bool &done)
{
	if (m == WM_INITMENUPOPUP && bar && (HMENU)w == GetSubMenu (bar, FILES))
	    fillFiles ((HMENU)w);
	else if (m == WM_COMMAND && LOWORD (w) >= SU_FILE && LOWORD (w) < SU_FILE + (int)files.size()) {
	    std::string err;
	    bool ok = s->load (files[(size_t)(LOWORD (w) - SU_FILE)], err);
	    show (ok, err);
	    done = true;
	}
	return (0);
}

void
SunWin::command (int id)
{
	if (id == SU_PRINT) {		/* 67 */
	    print_ask ("Sun View", [this] (PSOut &out) { s->print (out); },
		[this] () { return (isUp() && s->main.width() > 0); }, "Sun image be open to print.");
	    return;
	}
	std::string err;

	if (id >= SU_TYPE && id < SU_TYPE + (int)types.size()) {
	    s->type = id - SU_TYPE;
	    return;
	}
	if (id >= SU_SIZE && id < SU_SIZE + (int)sizes.size()) {
	    s->size = id - SU_SIZE;
	    return;
	}
	switch (id) {
	case SU_DOWN:
	    {
		HCURSOR old = SetCursor (LoadCursor (NULL, IDC_WAIT));
		bool ok = s->download (err);
		SetCursor (old);
		show (ok, err);
	    }
	    break;
	case SU_SAVE:
	    enable (SU_SAVE, false);		/* never allowed again until new download */
	    if (!s->save (err))
		host_msg (1, "%s", err.c_str());
	    else if (pref_get (PREF_CONFIRM) == PREF_CONFIRMON)
		host_msg (1, "%s:\nWritten successfully", s->picfn.c_str());
	    break;
	case SU_CLOSE:
	    close();
	    break;
	}
}

} // namespace

void
sun_annotate (XCanvas &cv)
{
	if (the_sun)
	    the_sun->annotate (cv);
}

ViewWin *
sunwin ()
{
	static SunWin w;

	return (&w);
}
