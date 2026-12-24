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
/* dlg_w.h: what the Windows interface's dialogs share: control styles, their states and texts, rows of
 * controls that scroll, lists of files, scales (57's, for all from 62 on), a list of columns.  After w32.h.
 * Requested by Forrest Cowcat.
 */
#ifndef DLG_W_H
#define DLG_W_H

#include <functional>
#include <string>
#include <vector>

#include "viewwin_w.h"

namespace dlg {

const DWORD CB = BS_AUTOCHECKBOX | WS_TABSTOP, RB = BS_RADIOBUTTON, PB = BS_PUSHBUTTON | WS_TABSTOP,
    ED = WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, LB = SS_LEFT | SS_NOPREFIX | SS_CENTERIMAGE;

extern bool isset (HWND dlg, int id);
extern void set (HWND dlg, int id, bool on);	/* a check box, a radio button */
extern std::string text (HWND c);		/* a text field's, for data/ */
inline std::string text (HWND dlg, int id) { return (text (GetDlgItem (dlg, id))); }
/* 66: the resource is what this control says now: a text field, a check box or radio button (sr_reg) */
extern void keep (const std::vector<std::string> &path, HWND c);
inline void keep (const std::vector<std::string> &path, HWND dlg, int id) { keep (path, GetDlgItem (dlg, id)); }
extern HFONT fixed (void);			/* a font of one width, for tables: with a style and a size like vw_font() */
extern SIZE cell (HFONT f);			/* of one character */
/* the files *suf (one of sufs) in the user's directory and in the program's sdir */
extern std::vector<std::string> files (const std::vector<const char *> &sufs, const char *sdir = "auxil");
extern bool match (const char *pat, const char *name);	/* * and ?, any case */
/* a child window for rows of controls, with a scroll bar when they are too many (XmScrolledWindow);
 * their WM_COMMANDs go to its parent.  rowsClear: empty it; rowsHeight: its new contents come to h pixels */
extern HWND rows (HWND parent, int x, int y, int w, int h);
extern void rowsClear (HWND p);
extern void rowsHeight (HWND p, int h);
extern HWND scale (HWND dlg, int id, int lo, int hi, int v, bool showv, bool maxleft, const wchar_t *tip,
    const std::function<void (int)> &f);
/* the text of a read-only field of many lines (\n between them); it keeps its place unless top */
extern void lines (HWND edit, const std::string &t, bool top = false);

/* query(): a question; the button chosen, from 0; the last one too when the window is closed */
extern int ask (HWND owner, const std::string &text, const std::vector<const char *> &buttons, int def = 0);
/* 72: something to read, and Ok: MessageBoxW in the program's theme.  icon: IDI_INFORMATION, IDI_WARNING.
 * owner NULL: every window waits, as with MB_TASKMODAL */
extern void tell (HWND owner, const wchar_t *title, const std::wstring &text, const wchar_t *icon);
/* XmCreatePromptDialog: a text to type, Ok and Cancel; "" when cancelled */
extern std::string askText (HWND owner, const char *title, const char *label, const std::string &def);
/* a file to write to fn: "a" or "w", as the user wants when it exists (always "w" without Confirmations), or NULL */
extern const char *appendTo (HWND owner, const std::string &fn, bool exists);
/* a drop-down list of the files *suf, looked up each time it opens (createFSM); see filesMenu */
extern HWND filesBox (HWND parent, int x, int y, int w, int id, const char *tip);
/* for its WM_COMMAND: the file just chosen, or "" */
extern std::string filesChosen (HWND box, int code, const std::vector<const char *> &sufs, const char *sdir = "auxil");
/* 64: Return in this text field presses the button id of its window */
extern void returnPresses (HWND edit, int id);
extern void place (HWND w, const char *res);	/* 64: where the resources say */
/* 66: a Help button: help_open (tag) */
extern void helpButton (HWND dlg, int x, int y, int w, int h, const char *tag);
extern void raise (HWND w);			/* show it, in front */
/* the watch cursor for the time of f */
template<class F> void
watch (F f)
{
	HCURSOR old = SetCursor (LoadCursor (NULL, IDC_WAIT));

	f();
	SetCursor (old);
}
extern bool confirm (void);			/* the user wants to be asked */
/* a STATIC that shows a value with a name (tools_w.h's FieldHub): while the tools choose fields it looks like
 * something to press, and pressed it is chosen */
extern void field (HWND w, const std::function<std::string ()> &name);

} // namespace dlg

#endif /* DLG_W_H */
