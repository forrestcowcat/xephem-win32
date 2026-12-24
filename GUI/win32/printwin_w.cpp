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
/* printwin_w.cpp: Print... of every view, the dialog of ps.cpp; 67, requested by Forrest Cowcat.
 * data/psout writes the PostScript, the same as the Motif version's.  Windows has no lpr: with that command (the
 * default) or none, the page goes to a printer chosen in Windows' own dialog, drawn by CowKit's PSPage_win32.
 */
#include "w32.h"

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cowkit_motif/Xm/PSPage_win32.h>

#include "host.h"
#include "xedata.h"
#include "dlg_w.h"
#include "printwin_w.h"

using namespace dlg;

namespace {

enum { PR_TITLE = 100, PR_COLOR, PR_BLACK, PR_LETTER, PR_A4, PR_THIN, PR_THICK, PR_FILE, PR_FILENAME, PR_PRINT, PR_CMD };

HWND win;
std::string apname;
std::function<void (PSOut &)> go;
std::function<bool ()> isup;
const char *notup;

/* XPSOpen, call_go, XPSClose; false: no file */
bool
write (const std::string &fn)
{
	std::string name = fn;
	FILE *fp = fopend (&name[0], NULL, "w");
	bool ok = true;

	if (!fp)
	    return (false);		/* fopend said so */
	std::string lc = setlocale (LC_NUMERIC, NULL);
	setlocale (LC_NUMERIC, "C");	/* numbers in the file have points */
	watch ([&] () {
	    PSOut out;
	    out.color = isset (win, PR_COLOR);
	    out.a4 = isset (win, PR_A4);
	    out.thick = isset (win, PR_THICK);
	    out.open (fp);
	    if (isup && !isup()) {
		xehost().message (1, notup);
		ok = false;
	    } else
		go (out);
	    if (!out.close (text (win, PR_TITLE))) {
		std::string m = "Error writing " + fn;
		xehost().message (1, m.c_str());
		ok = false;
	    }
	});
	setlocale (LC_NUMERIC, lc.c_str());
	return (ok);
}

/* the page to the printer: Windows' own way, or a command the user has for PostScript */
void
print (void)
{
	char tmp[2048];
	std::string cmd = text (win, PR_CMD), err;

	tempfilename (tmp, "xepr", ".ps");
	if (write (tmp)) {
	    if (cmd.empty() || cmd == "lpr") {
		std::string ps;
		if (FILE *fp = fopen (tmp, "rb")) {
		    char buf[8192];
		    for (size_t n; (n = fread (buf, 1, sizeof(buf), fp)) > 0; )
			ps.append (buf, n);
		    fclose (fp);
		}
		std::wstring doc = vw_latin (("XEphem " + apname).c_str());
		if (cowkit::motif::win32::psPrint (w32_main, ps, doc.c_str(), isset (win, PR_A4), err) < 0) {
		    err = "Error printing:\n" + err;
		    xehost().message (1, err.c_str());
		}
	    } else {
		/* cmd.exe takes away the outer quotes */
		cmd = "\"" + cmd + " \"" + tmp + "\"\"";
		err = "Print command:\n" + cmd;
		xehost().message (0, err.c_str());
		if (system (cmd.c_str())) {
		    err = "Error running print command:\n" + cmd;
		    xehost().message (1, err.c_str());
		}
	    }
	}
	(void) remove (tmp);
}

/* ok_cb */
void
okay (void)
{
	if (isset (win, PR_PRINT)) {
	    ShowWindow (win, SW_HIDE);
	    print();
	    return;
	}
	std::string fn = text (win, PR_FILENAME);
	bool ok = existd (&fn[0], NULL) < 0 || !confirm()
	    || ask (win, fn + " exists:\nOk to Overwrite?", {"Yes -- Overwrite", "No -- Cancel"}) == 0;
	ShowWindow (win, SW_HIDE);
	if (ok)
	    (void) write (fn);
}

LRESULT
message (HWND, UINT m, WPARAM w, LPARAM, bool &done)
{
	if (m != WM_COMMAND || HIWORD (w) != BN_CLICKED)
	    return (0);
	done = true;
	switch (int id = LOWORD (w)) {
	case PR_COLOR: case PR_LETTER: case PR_THIN:
	    set (win, id, true);
	    set (win, id + 1, false);
	    break;
	case PR_BLACK: case PR_A4: case PR_THICK:
	    set (win, id, true);
	    set (win, id - 1, false);
	    break;
	case PR_FILE: case PR_PRINT:
	    set (win, PR_FILE, id == PR_FILE);
	    set (win, PR_PRINT, id == PR_PRINT);
	    break;
	case IDOK:
	    okay();
	    break;
	case IDCANCEL:
	    ShowWindow (win, SW_HIDE);
	    break;
	default:
	    done = false;
	}
	return (0);
}

/* create_print_w */
void
create (void)
{
	const int M = 14, RH = 26, LW = 130, W = 420, HW = (W - 2*M)/2;
	int y = M;

	win = vw_window (w32_main, "xephem Print", WS_POPUP | WS_CAPTION | WS_SYSMENU, W, 100, message);
	vw_control (win, L"STATIC", "Title:", LB, M, y, 40, 22, 0, NULL);
	vw_control (win, L"EDIT", "", ED, M + 44, y, W - 2*M - 44, 22, PR_TITLE, "Enter desired text to appear across top of print file");
	y += RH + 6;
	auto pair = [&] (int id, const char *l, const char *lt, const char *r, const char *rt) {
	    vw_control (win, L"BUTTON", l, RB | WS_GROUP | WS_TABSTOP, M, y, HW, 22, id, lt);
	    vw_control (win, L"BUTTON", r, RB, M + HW, y, HW, 22, id + 1, rt);
	    y += RH;
	};
	pair (PR_COLOR, "Color", "When on, attempt to print in full color", "Black", "When on, print in black only (no color)");
	pair (PR_LETTER, "Letter", "Set size for US Letter (8\275x11 inch) paper", "A4", "Set size for A4 (210x297 mm) paper");
	pair (PR_THIN, "Thin lines", "Use thin lines", "Thick lines", "Use thick lines");
	y += 4;
	vw_control (win, L"STATIC", "", SS_ETCHEDHORZ, M, y, W - 2*M, 2, 0, NULL);
	y += 10;
	auto where = [&] (int id, const char *label, const char *tip, const char *ftip) {
	    vw_control (win, L"BUTTON", label, RB | WS_GROUP | WS_TABSTOP, M, y, LW, 22, id, tip);
	    vw_control (win, L"EDIT", "", ED | WS_GROUP, M + LW, y, W - 2*M - LW, 22, id + 1, ftip);
	    y += RH + 2;
	};
	where (PR_FILE, "Save to file:", "When on, plot will be saved to file named at right", "Name of postscript file to create");
	where (PR_PRINT, "Print command:", "When set, send postscript directly to printer using command at right",
	    "Command which will print a postscript file given name of file as first and only argument; lpr or nothing: a Windows printer");
	y += 4;
	vw_control (win, L"STATIC", "", SS_ETCHEDHORZ, M, y, W - 2*M, 2, 0, NULL);
	y += 12;
	vw_control (win, L"BUTTON", "Ok", PB | WS_GROUP, W/2 - 149, y, 90, 26, IDOK, "Proceed to print or save to file");
	vw_control (win, L"BUTTON", "Cancel", PB, W/2 - 45, y, 90, 26, IDCANCEL, "Close this dialog and do nothing");
	helpButton (win, W/2 + 59, y, 90, 26, "Print");
	vw_fit (win, W, y + 26 + M);
	place (win, "Print");

	static const struct { int id; const char *n; bool pair; } tb[] = {{PR_COLOR, "Color", true}, {PR_A4, "A4", false}, {PR_THICK, "Thick", false}};
	for (const auto &t : tb) {
	    bool on = vr_flag ({"Print", t.n, "set"});
	    set (win, t.id, on);
	    set (win, t.pair ? t.id + 1 : t.id - 1, !on);
	    keep ({"Print", t.n, "set"}, win, t.id);
	}
	bool save = vr_flag ({"Print", "Save", "set"});
	set (win, PR_FILE, save);
	set (win, PR_PRINT, !save);
	keep ({"Print", "Save", "set"}, win, PR_FILE);
	std::string fn = vr_res ({"Print", "Filename", "value"});
	if (fn.empty())
	    fn = std::string (xehost().privateDir()) + "/xephem.ps";	/* defaultTextFN */
	vw_settext (GetDlgItem (win, PR_FILENAME), fn);
	vw_settext (GetDlgItem (win, PR_CMD), vr_res ({"Print", "PrintCmd", "value"}));
	keep ({"Print", "Filename", "value"}, win, PR_FILENAME);
	keep ({"Print", "PrintCmd", "value"}, win, PR_CMD);
}

} // namespace

void
print_ask (const char *name, const std::function<void (PSOut &)> &f, const std::function<bool ()> &up, const char *no)
{
	if (win && IsWindowVisible (win)) {
	    xehost().message (1, "Only one print/save request may be active at a time.");
	    return;
	}
	apname = name;
	go = f;
	isup = up;
	notup = no;
	if (!win)
	    create();
	vw_settext (win, "xephem " + apname + " Print");
	raise (win);
}
