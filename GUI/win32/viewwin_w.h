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
/* viewwin_w.h: what the view windows of the Windows interface have in common (52, requested by Forrest
 * Cowcat): a top-level window with a menu bar whose tips show at the bottom, a drawing area between
 * a scale at each side, the date and time stamp under it.  The drawing area and the scales are
 * CowKit's (cowkit_motif/Xm/DrawingA_win32, Scale_win32).  After w32.h.
 */
#ifndef VIEWWIN_W_H
#define VIEWWIN_W_H

#include <memory>
#include <string>
#include <vector>

#include <cowkit_motif/Xm/DrawingA_win32.h>
#include <cowkit_motif/Xm/Scale_win32.h>
#include "viewgrab.h"
#include "viewres_w.h"

/* one entry of a view's menus, as the Motif program's */
struct ViewItem {
    const char *label;		/* & before the mnemonic; NULL: separator */
    const char *tip;
    int id;
    int *flag;			/* a toggle: its state, or NULL */
    int radio;			/* toggles with the same number exclude each other; 0: none */
    int round;			/* not here yet: the release planned for it; 0: works */
};
struct ViewMenu {
    const char *label;
    std::vector<ViewItem> items;
};

/* one line of a popup */
struct ViewPopLine {
    std::string text;		/* empty: separator */
    int id;			/* 0: just to read */
    int checked;		/* 1 / 0 a toggle's state, -1: not a toggle */
    std::vector<ViewPopLine> sub = {};	/* 57: a menu to its right */
    const char *tip = NULL;		/* 57: at the bottom of the window, while it is under the pointer */
};

/* 68: entries every view has: "User annotation..." and "Add to movie..."; done here, not in command() */
enum { VW_ANNOT = 0x7f01, VW_MOVIE = 0x7f02 };

class ViewWin
{
    public:
	ViewWin (const char *res, const char *upres);	/* resource names: the shell's, "...ViewUp" */
	virtual ~ViewWin ();

	void open (void);			/* *_manage */
	void close (void);			/* *_close_cb, *_popdown_cb */
	bool isUp (void) const;
	virtual void update (Now *np, int how_much) = 0;	/* *_update */
	virtual void newdb (int appended);			/* *_newdb */
	virtual void newfavs (void) {}				/* *_newfavs: the Favorites changed */
	virtual bool centerDisplay (void) const {return (false);} /* 58: HUD top center, not right */
	virtual void restyle (void);				/* the fonts changed: draw again */

	/* every view there is, in all_update's order */
	static void allUpdate (Now *np, int how_much);
	static void allNewdb (int appended);
	static void allNewfavs (void);
	static void allNewres (void);		/* 66 */
	static void allRestyle (void);
	static bool accel (MSG *msg);		/* 68: Ctrl+M; true: done */
	static void openAtStart (void);		/* those whose ViewUp resource is 1 */

	HWND hwnd = NULL;

    protected:
	virtual void newres (void) {}		/* 66: colours or fonts changed: read them and draw (*_newres) */
	/* what the window is made of; called once, when first opened */
	virtual void create (void) = 0;
	virtual void command (int) {}		/* a menu entry (its flag is changed already) */
	virtual void layout (int w, int h);	/* the client area changed */
	virtual void popdown (void) {}		/* closing */
	virtual LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done);

	void makeWindow (const char *title, const std::vector<ViewMenu> &menus, int defw, int defh);
	/* the usual three: a scale left, the drawing area, a scale right; either scale may be absent */
	void makeBody (const cowkit::motif::win32::ScaleArgs *left, const cowkit::motif::win32::ScaleArgs *right,
	    XCanvas *cv, const cowkit::motif::win32::DrawingAreaCallbacks &cb,
	    const cowkit::motif::win32::ScaleArgs *bottom = NULL);
	/* 54: a button right of the stamp: command (id) */
	void makeCorner (const char *label, int id, const char *tip);
	void atLeast (int cw, int ch);		/* 64: the window's size inside, if it is smaller */
	void fitArea (int w, int h);		/* 54: the window's size so that the area gets this one */
	/* a drawing area of w x h in a scrolled window; side: a window to its right, sidew wide, or NULL */
	void makeScrolledBody (XCanvas *cv, const cowkit::motif::win32::DrawingAreaCallbacks &cb, int w, int h,
	    HWND side, int sidew);
	void stamp (const std::string &s);	/* the date and time at the bottom */
	void tip (const char *s);		/* there too, while the menus are browsed; NULL: the stamp */
	void checks (void);			/* the toggles' check marks as their flags say */
	void enable (int id, bool on);
	void popup (HWND from, int x, int y, const std::vector<std::string> &lines);
	int popup (HWND from, int x, int y, const std::vector<ViewPopLine> &lines);	/* the id chosen, or 0 */

	std::string res;
	const char *mapname = NULL;		/* 68: the drawing area's, for the user annotation */
	XCanvas *canvas = NULL;			/* what goes into the movie: the area's picture unless changed */
	bool moviestamp = true;			/* the time goes under the picture in the movie too */
	const char *upres;
	HWND area = NULL, left = NULL, right = NULL, bottom = NULL, corner = NULL, stamp_w = NULL;
	HWND scrolled = NULL;			/* the area's scrolled window, if it has one */
	HMENU bar = NULL;
	HandDrag hand;				/* 59: button 1 has hold of the picture */

    private:
	void toMovie (void);
	std::vector<ViewMenu> menus;
	std::string stamp_;
	int sidew = 0;
	std::vector<const char *> poptips;	/* 57: the open popup's, by id - POP_READ or in popids */
	std::vector<int> popids;
	HMENU popmenu (const std::vector<ViewPopLine> &lines);
	const ViewItem *item (int id) const;
	static LRESULT CALLBACK proc (HWND, UINT, WPARAM, LPARAM);
};

/* text of data/ and of data files (Latin-1) */
extern std::wstring vw_latin (const std::string &s);
/* 66: the resources res.x, .y, .width and .height follow this window when the user moves or sizes it (sr_reg) */
extern void vw_keepgeo (HWND w, const std::string &res);
/* 66: the button or menu entry id of this window opens the user manual at tag (hlp_dialog; helpwin_w.cpp) */
extern void vw_help (HWND w, int id, const char *tag);
extern HFONT vw_font (void);			/* look_font() */
/* a dialog-like window (the info windows, the top views): owned by its view, WM_CLOSE hides it.
 * fn gets every message first; done: it was handled */
typedef std::function<LRESULT (HWND, UINT, WPARAM, LPARAM, bool &done)> VWProc;
extern HWND vw_window (HWND owner, const char *title, DWORD style, int cw, int ch, const VWProc &fn);
extern void vw_tooltip (HWND control, const char *text);
/* a control in it, in the message font; tip may be NULL (a STATIC with a tip gets SS_NOTIFY) */
extern HWND vw_control (HWND parent, const wchar_t *cls, const char *text, DWORD style, int x, int y, int w, int h,
    int id, const char *tip);
extern void vw_settext (HWND control, const std::string &s);	/* only if it is another text */
extern void vw_fit (HWND dialog, int cw, int ch);		/* its size inside */

/* the views */
extern ViewWin *moonswin (int kind);		/* moonswin_w.cpp: a MoonViewKind */
extern ViewWin *marswin (void);			/* marswin_w.cpp */
extern ViewWin *moonwin (void);			/* moonwin_w.cpp: our Moon */
extern ViewWin *solsyswin (void);		/* solsyswin_w.cpp */
extern ViewWin *earthwin (void);		/* earthwin_w.cpp */
extern ViewWin *skywin (void);			/* skywin_w.cpp */

#endif /* VIEWWIN_W_H */
