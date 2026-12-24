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
/* helpwin_w.cpp: the user manual (helpmenu.cpp), 66, requested by Forrest Cowcat.  It is one HTML file with
 * a name for each part; the user's own browser shows it.  "on Context" (hlp_onContext) shows the tip of
 * whatever is clicked next.
 */
#include "w32.h"

#include <stdio.h>
#include <stdlib.h>
#include <shellapi.h>

#include "host.h"
#include "dlg_w.h"
#include "xedata.h"
#include "setwins_w.h"
#include "../xephem/winopen.h"

/* the web browser itself with url: opened as a document, a local file loses its #tag */
static bool
withBrowser (const std::string &url)
{
	typedef HRESULT (WINAPI *Assoc) (DWORD, DWORD, LPCWSTR, LPCWSTR, LPWSTR, DWORD *);
	const DWORD EXECUTABLE = 2;		/* ASSOCSTR_EXECUTABLE */
	wchar_t exe[1024];
	DWORD n = 1024;
	HMODULE m = LoadLibraryW (L"shlwapi.dll");
	Assoc q = m ? (Assoc)(void (*)())GetProcAddress (m, "AssocQueryStringW") : NULL;

	if (!q || q (0, EXECUTABLE, L"http", L"open", exe, &n) != S_OK)
	    return (false);
	std::wstring a = L"\"" + w32_wide (url.c_str()) + L"\"";
	return ((INT_PTR)ShellExecuteW (w32_main, L"open", exe, a.c_str(), NULL, SW_SHOWNORMAL) > 32);
}

/* $XEHELPURL, or the file that comes with the program */
void
help_open (const char *tag)
{
	const char *hurl = getenv ("XEHELPURL");
	std::string url;

	if (hurl)
	    url = hurl;
	else {
	    wchar_t full[1024];
	    std::string f = std::string (getShareDir()) + "/help/xephem.html";
	    if (GetFullPathNameW (w32_wide (f.c_str()).c_str(), 1024, full, NULL))
		f = w32_utf8 (full);
	    url = "file:///";
	    for (char c : f)
		if (c == '\\')
		    url += '/';
		else if (c == ' ')
		    url += "%20";
		else
		    url += c;
	}
	url += "#";
	url += tag;
	host_msg (0, "Opening %s", url.c_str());
	if (!withBrowser (url) && xe_shell_open (url.c_str()) < 0)
	    host_msg (1, "Windows could not open %s", url.c_str());
}

/* the Motif program asks for a command for each browser; Windows knows the user's */
void
help_config ()
{
	switch (dlg::ask (w32_main, "XEphem shows its help in your own web browser,\nthe one Windows opens web pages with.\n\n"
			    "Set XEHELPURL to read it from another place.", {"Try it", "Choose browser", "Close"})) {
	case 0:
	    help_open ("Intro");
	    break;
	case 1:
	    (void) xe_shell_open ("ms-settings:defaultapps");
	    break;
	}
}

static LRESULT CALLBACK
helpProc (HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR tag)
{
	if (m == WM_COMMAND && LOWORD (w) == LOWORD (id) && (HIWORD (w) == BN_CLICKED || (!l && HIWORD (w) == 1))) {
	    help_open ((const char *)(intptr_t)tag);
	    return (0);
	}
	if (m == WM_NCDESTROY)
	    RemoveWindowSubclass (h, helpProc, id);
	return (DefSubclassProc (h, m, w, l));
}

void
vw_help (HWND w, int id, const char *tag)
{
	SetWindowSubclass (w, helpProc, (UINT_PTR)(0x68000000u | (UINT)id), (DWORD_PTR)tag);
}

/* the text the tool tip windows of this thread have for control c */
static std::wstring
tipOf (HWND c)
{
	struct Look { HWND c; std::wstring t; } k = {c, L""};

	EnumThreadWindows (GetCurrentThreadId(), [] (HWND h, LPARAM p) -> BOOL {
	    Look &k = *(Look *)p;
	    wchar_t cls[64] = L"", b[1024] = L"";
	    GetClassNameW (h, cls, 64);
	    if (lstrcmpiW (cls, TOOLTIPS_CLASSW))
		return (TRUE);
	    for (HWND owner : {k.c, GetParent (k.c)}) {
		TOOLINFOW ti;
		ZeroMemory (&ti, sizeof(ti));
		ti.cbSize = TTTOOLINFOW_V1_SIZE;
		ti.hwnd = owner;
		ti.uId = (UINT_PTR)k.c;
		ti.lpszText = b;
		b[0] = 0;
		SendMessageW (h, TTM_GETTEXTW, 1024, (LPARAM)&ti);
		if (b[0]) {
		    k.t = b;
		    return (FALSE);
		}
	    }
	    return (TRUE);
	}, (LPARAM)&k);
	return (k.t);
}

void
help_context ()
{
	HCURSOR q = LoadCursor (NULL, IDC_HELP), old = SetCursor (q);
	POINT p = {0, 0};
	bool on = true;

	w32_status ("Click on anything to see what it is; Esc to stop");
	SetCapture (w32_main);
	while (on) {
	    MSG msg;
	    if (GetMessageW (&msg, NULL, 0, 0) <= 0) {
		PostQuitMessage ((int)msg.wParam);
		break;
	    }
	    SetCursor (q);
	    if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE)
		on = false;
	    else if (msg.message == WM_LBUTTONUP) {
		GetCursorPos (&p);
		on = false;
	    } else if (msg.message >= WM_MOUSEFIRST && msg.message <= WM_MOUSELAST) {
		if (GetCapture() != w32_main)
		    SetCapture (w32_main);
	    } else
		DispatchMessageW (&msg);
	    if (!on && msg.message == WM_LBUTTONUP) {
		ReleaseCapture();
		HWND h = WindowFromPoint (p);
		/* a text without a tip lets the window under it answer */
		for (HWND top = h; top; ) {
		    POINT c = p;
		    ScreenToClient (top, &c);
		    HWND in = ChildWindowFromPointEx (top, c, CWP_SKIPINVISIBLE);
		    if (!in || in == top)
			break;
		    h = top = in;
		}
		std::wstring t;
		for (; h && t.empty(); h = GetParent (h))
		    t = tipOf (h);
		dlg::tell (w32_main, L"XEphem", t.empty() ? L"Sorry -- no help here." : t, IDI_INFORMATION);
	    }
	}
	ReleaseCapture();
	SetCursor (old);
	w32_status ("");
}
