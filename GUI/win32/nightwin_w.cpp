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
/* nightwin_w.cpp: Night at a glance's window (63, requested by Forrest Cowcat): glance.cpp's widgets;
 * the chart is toolscene_w.cpp's NightScene.
 */
#include "w32.h"

#include "datawins_w.h"

#include "mainmodel.h"
#include "toolscene_w.h"
#include "printwin_w.h"
#include "viewwin_w.h"
#include "toolwin_w.h"

using namespace cowkit::motif;

namespace {

enum { NG_ONECOLOR = 100, NG_PRINT, NG_FAVS, NG_ANNOT, NG_MOVIE, NG_CLOSE, NG_HELP, NG_SETTIME };

class NightWin : public ViewWin
{
    public:
	NightWin () : ViewWin ("NaaGlance", "NaaGViewUp") {}
	void update (Now *np, int how_much) override;
	void newres (void) override;
	void newfavs (void) override { update (&mainmodel().now, 1); }
    protected:
	void create (void) override;
	void command (int id) override;
    private:
	std::unique_ptr<NightScene> s;
	void pick (int x, int y);		/* button 3 */
};

void
NightWin::create ()
{
	s = std::make_unique<NightScene>();
	std::vector<ViewMenu> m = {
	    {"&Control", {
		{"&One color", "Use same color for all objects", NG_ONECOLOR, &s->onecolor, 0, 0},
		{"&Print...", "Print the current map", NG_PRINT, NULL, 0, 0},
		{"&Favorites...", "Choose the objects shown", NG_FAVS, NULL, 0, 0},
		{"&User annotation...", "Open window to create and manage your own annotation", VW_ANNOT, NULL, 0, 0},
		{"Add to &movie...\tCtrl+M", "Add this chart to the movie loop", VW_MOVIE, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Close", "Close this dialog", NG_CLOSE, NULL, 0, 0}}},
	    {"&Help", {
		{"&Overview...", "More info about this dialog", NG_HELP, NULL, 0, 0}}},
	};
	makeWindow ("xephem Night at a Glance", m, 450, 400);
	vw_help (hwnd, NG_HELP, "NightAtAGlance");

	win32::DrawingAreaCallbacks cb;
	cb.resize = [this] (int, int) { update (&mainmodel().now, 1); };
	cb.input = [this] (const win32::DrawingInput &e) {
	    if (e.type == win32::DrawingInput::ButtonPress && e.button == 3)
		pick (e.x, e.y);
	};
	mapname = "Map";
	makeBody (NULL, NULL, &s->main, cb);
}

/* 66: *_newres */
void
NightWin::newres ()
{
	if (!s)
	    return;
	s->colors();
	if (hwnd)
	    update (&mainmodel().now, 1);
}

void
NightWin::update (Now *np, int)
{
	if (!isUp())
	    return;
	HCURSOR old = SetCursor (LoadCursor (NULL, IDC_WAIT));
	s->draw (np);
	SetCursor (old);
	stamp (vr_timestamp (np));
	win32::drawingAreaShow (area);
}

void
NightWin::pick (int x, int y)
{
	NightScene::Pick p = s->pick (&mainmodel().now, x, y);
	std::vector<ViewPopLine> l;

	if (!p.name.empty()) {
	    l.push_back (ViewPopLine {p.name, 0, -1, {}, "Name of object"});
	    for (size_t i = 0; i < p.lines.size(); i++)
		l.push_back (ViewPopLine {p.lines[i], 0, -1, {}, p.tips[i]});
	    l.push_back (ViewPopLine {"", 0, -1});
	}
	l.push_back (ViewPopLine {"Set Main time to:", 0, -1});
	l.push_back (ViewPopLine {vr_timestamp (&p.now), NG_SETTIME, -1, {}, "Set main XEphem time to moment at mouse click, shown here"});
	if (popup (area, x, y, l) == NG_SETTIME)
	    mainmodel().newcaldate (p.now.n_mjd);
}

void
NightWin::command (int id)
{
	if (id == NG_PRINT) {		/* 67 */
	    print_ask ("Night-at-a-Glance", [this] (PSOut &out) { s->print (out); },
		[this] () { return (isUp()); }, "N-ata-G must be open to print.");
	    return;
	}
	if (id == NG_CLOSE)
	    close();
	else if (id == NG_FAVS)		/* 64 */
	    favs_open();
	else if (id == NG_ONECOLOR)
	    update (&mainmodel().now, 1);
}

} // namespace

ViewWin *
nightwin ()
{
	static NightWin w;

	return (&w);
}
