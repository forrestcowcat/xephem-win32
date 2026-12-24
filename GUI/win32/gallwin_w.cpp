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
/* gallwin_w.cpp: the Image Gallery (64, requested by Forrest Cowcat): gallerymenu.cpp's window; the index
 * files are read by data/gallery.cpp.
 */
#include "w32.h"

#include <stdio.h>

#include <algorithm>

#include <cowkit_motif/Xm/PanedW_win32.h>
#include <cowkit_motif/Xm/ScrolledW_win32.h>

#include "datawins_w.h"
#include "db.h"
#include "dlg_w.h"
#include "gallery.h"
#include "host.h"
#include "skywin_w.h"
#include "xedata.h"

using namespace cowkit::motif;
using namespace dlg;

namespace {

enum { GA_LIST = 100, GA_CLOSE, GA_RESCAN, GA_SKY, GA_HELP };

class GalWin : public ViewWin
{
    public:
	GalWin () : ViewWin ("Gallery", NULL) {}
	void update (Now *, int) override {}
	void newdb (int) override { if (hwnd) EnableWindow (GetDlgItem (hwnd, GA_SKY), indb() != NULL); }
	void show (int i);			/* entry i, or as it is */
	GalIndex &index (void);			/* read when first asked for */
    protected:
	void create (void) override;
	void layout (int w, int h) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	GalIndex G = {};
	bool haveidx = false;
	std::string sdir, pdir;			/* the shared and the private directory */
	XCanvas pic;
	HWND list = NULL, report = NULL, sash = NULL;
	int reporth = 130;
	void readCatalogs (void);
	void fillList (void);
	void fillReport (XMLEle *nep);
	void fillImage (XMLEle *nep);
	void chosen (void);			/* gal_sel_cb */
	XMLEle *sel (void);			/* selGIP */
	Obj *indb (void);			/* selInDB */
};

void
GalWin::readCatalogs ()
{
	sdir = std::string (getShareDir()) + "/gallery";
	pdir = std::string (xehost().privateDir()) + "/gallery";
	char *dir[2] = {&sdir[0], &pdir[0]};

	gl_readCatalogs (G, dir);
	gl_sort (G);
	haveidx = true;
}

GalIndex &
GalWin::index ()
{
	if (!haveidx)
	    readCatalogs();
	return (G);
}

void
GalWin::create ()
{
	std::string h = vr_res ({"Gallery", "Report", "height"});

	if (!h.empty())
	    reporth = std::max (40, atoi (h.c_str()));
	makeWindow ("xephem Image Gallery", {}, 720, 640);
	vw_help (hwnd, GA_HELP, "Gallery");
	list = vw_control (hwnd, L"LISTBOX", "", LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_BORDER | WS_VSCROLL | WS_TABSTOP, 0, 0, 0, 0, GA_LIST,
	    NULL);
	report = vw_control (hwnd, L"EDIT", "", WS_BORDER | WS_VSCROLL | WS_TABSTOP | ES_MULTILINE | ES_READONLY, 0, 0, 0, 0, 0, NULL);
	sash = win32::createSash (hwnd, 0, [this] (int dy, bool done) {
	    RECT c;
	    GetClientRect (hwnd, &c);
	    reporth = std::min (std::max (40, reporth - dy), std::max (40, (int)c.bottom - 160));
	    layout (c.right, c.bottom);
	    if (done)
		vr_setres ({"Gallery", "Report", "height"}, std::to_string (reporth));
	});
	vw_control (hwnd, L"BUTTON", "Close", PB, 0, 0, 0, 0, GA_CLOSE, "Close this window");
	vw_control (hwnd, L"BUTTON", "Rescan", PB, 0, 0, 0, 0, GA_RESCAN, "Search again for gallery images");
	vw_control (hwnd, L"BUTTON", "Sky Point", PB, 0, 0, 0, 0, GA_SKY, "Zoom Sky View to this object");
	vw_control (hwnd, L"BUTTON", "Help", PB, 0, 0, 0, 0, GA_HELP, NULL);
	EnableWindow (GetDlgItem (hwnd, GA_SKY), FALSE);

	pic.resize (1, 1);
	win32::DrawingAreaCallbacks cb;
	cb.resize = [] (int, int) {};
	cb.input = [this] (const win32::DrawingInput &e) {	/* 59: button 1 has hold of the picture */
	    bool b1p = e.type == win32::DrawingInput::ButtonPress && e.button == 1;
	    bool b1r = e.type == win32::DrawingInput::ButtonRelease && e.button == 1;
	    bool m1 = e.type == win32::DrawingInput::Motion && (e.state & 0x100);
	    int dx, dy;

	    if (b1p && win32::scrolledWindowRoom (scrolled))
		hand.press (e.x, e.y);
	    if (!hand.down)
		return;
	    SetCursor (win32::handCursor());
	    if (m1 && hand.move (e.x, e.y, dx, dy))
		win32::scrolledWindowScroll (scrolled, hand.x0 - e.x, hand.y0 - e.y);
	    if (b1r)
		hand.release();
	};
	makeScrolledBody (&pic, cb, 1, 1, NULL, 0);
	(void) index();
	fillList();
}

void
GalWin::layout (int w, int h)
{
	const int M = 8, LW = 180, BH = 26, S = 8;

	ViewWin::layout (w, h);
	if (!sash || !scrolled)
	    return;
	int b = h - 20 - BH - 4, pw = std::max (10, w - LW - 3*M), rh = std::min (reporth, std::max (20, b - M - 100));
	int ry = b - 6 - rh, bw = (w - 2*M)/6;

	MoveWindow (list, w - LW - M, M, LW, std::max (0, b - 6 - M), TRUE);
	MoveWindow (scrolled, M, M, pw, std::max (0, ry - S - M), TRUE);
	MoveWindow (sash, M, ry - S, pw, S, TRUE);
	MoveWindow (report, M, ry, pw, rh, TRUE);
	for (int i = 0; i < 4; i++)
	    MoveWindow (GetDlgItem (hwnd, GA_CLOSE + i), M + bw/3 + i*(bw + bw/2), b, bw, BH, TRUE);
}

void
GalWin::fillList ()
{
	SendMessageW (list, WM_SETREDRAW, FALSE, 0);
	SendMessageW (list, LB_RESETCONTENT, 0, 0);
	for (int i = 0; i < G.ngallery; i++)
	    SendMessageW (list, LB_ADDSTRING, 0, (LPARAM)vw_latin (gl_trimws (pcdataXMLEle (G.gallery[i]))).c_str());
	SendMessageW (list, WM_SETREDRAW, TRUE, 0);
	InvalidateRect (list, NULL, TRUE);
	stamp (std::to_string (G.ngallery) + " pictures' names");
}

void
GalWin::show (int i)
{
	bool first = !hwnd;

	open();
	if (!hwnd)
	    return;
	if (i < 0 && first && G.ngallery > 0)
	    i = 0;				/* show first */
	if (i >= 0) {
	    SendMessageW (list, LB_SETCURSEL, (WPARAM)i, 0);
	    SendMessageW (list, LB_SETTOPINDEX, (WPARAM)i, 0);
	    chosen();
	}
}

XMLEle *
GalWin::sel ()
{
	int i = (int)SendMessageW (list, LB_GETCURSEL, 0, 0);

	return (i >= 0 && i < G.ngallery ? G.gallery[i] : NULL);
}

Obj *
GalWin::indb ()
{
	DupName *dnp;
	int ndn = db_dups (&dnp);
	XMLEle *nep = sel();

	if (nep)
	    for (int i = 0; i < ndn; i++)
		if (!strnncmp (pcdataXMLEle (nep), dnp[i].nm))
		    return (dnp[i].op);
	return (NULL);
}

void
GalWin::fillReport (XMLEle *nep)
{
	XMLEle *p = parentXMLEle (nep), *e;
	std::string s;

	/* each name one per line */
	for (e = nextXMLEle (p, 1); e != NULL; e = nextXMLEle (p, 0))
	    if (strcmp (tagXMLEle (e), "name") == 0)
		s += std::string (pcdataXMLEle (e)) + "\n";
	s += "\n";

	/* the description, with isolated \n replaced by blanks: the control does the wrapping */
	e = findXMLEle (p, "description");
	if (e) {
	    std::string d = pcdataXMLEle (e);
	    for (size_t i = 1; i < d.size(); i++)
		if (d[i] == '\n' && d[i-1] != '\n' && i + 1 < d.size() && d[i+1] != '\n')
		    d[i] = ' ';
	    s += d;
	}
	lines (report, s, true);
}

void
GalWin::fillImage (XMLEle *nep)
{
	/* look in private then shared dirs */
	XMLEle *f = findXMLEle (parentXMLEle (nep), "file");
	if (!f) {
	    host_msg (1, "Gallery entry %s has no file", pcdataXMLEle (nep));
	    return;
	}
	std::string fn = gl_trimws (pcdataXMLEle (f)), path = pdir + "/" + fn, err;
	FILE *fp = fopenh (path.c_str(), "rb");
	if (!fp) {
	    path = sdir + "/" + fn;
	    fp = fopenh (path.c_str(), "rb");
	}
	if (!fp) {
	    host_msg (1, "%s:\n%s", fn.c_str(), syserrstr());
	    return;
	}
	fclose (fp);

	VRJpeg j;
	if (!vr_jpeg (path, j, err)) {
	    host_msg (1, "%s:\n%s", fn.c_str(), err.c_str());
	    return;
	}
	std::vector<uint32_t> px ((size_t)j.w*(size_t)j.h);
	for (size_t i = 0; i < px.size(); i++) {
	    unsigned char c = j.pix[i];
	    px[i] = (uint32_t)j.r[c] << 16 | (uint32_t)j.g[c] << 8 | j.b[c];
	}
	pic.resize (j.w, j.h);
	pic.putImage (XPen(), 0, 0, j.w, j.h, px.data());
	win32::scrolledWindowSetWork (scrolled, area, j.w, j.h);
	win32::scrolledWindowCenter (scrolled);
	win32::drawingAreaShow (area);
}

void
GalWin::chosen ()
{
	XMLEle *nep = sel();

	if (!nep)
	    return;
	watch ([&] () {
	    fillReport (nep);
	    fillImage (nep);
	    EnableWindow (GetDlgItem (hwnd, GA_SKY), indb() != NULL);
	});
}

LRESULT
GalWin::message (UINT m, WPARAM w, LPARAM, bool &done)
{
	if (m != WM_COMMAND || LOWORD (w) < GA_LIST || LOWORD (w) > GA_HELP)
	    return (0);
	done = true;
	switch (LOWORD (w)) {
	case GA_LIST:
	    if (HIWORD (w) == LBN_SELCHANGE)
		chosen();
	    break;
	case GA_CLOSE:
	    close();
	    break;
	case GA_RESCAN:
	    watch ([this] () { readCatalogs(); fillList(); });
	    EnableWindow (GetDlgItem (hwnd, GA_SKY), FALSE);
	    break;
	case GA_SKY:
	    if (Obj *op = indb()) {
		db_update (op);
		((SkyWin *)skywin())->pointAt (op);
	    }
	    break;
	}
	return (0);
}

GalWin &galwin (void) { static GalWin w; return (w); }

} // namespace

void gallery_open () { galwin().show (-1); }

bool
gallery_has (Obj *op)
{
	return (gl_opfind (galwin().index(), op) >= 0);
}

void
gallery_show (Obj *op)
{
	int i = gl_opfind (galwin().index(), op);

	if (i >= 0)
	    galwin().show (i);
}
