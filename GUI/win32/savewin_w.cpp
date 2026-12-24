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
/* savewin_w.cpp: Preferences > Save, and the questions when the program ends (saveres.cpp's sr_*,
 * xephem.cpp's x_quit), 66, requested by Forrest Cowcat.  savetab[] is the list of resources; what each is
 * now comes from vr_bound() (viewres_w.h) or, where no window holds it, from the resource database.
 */
#include "w32.h"

#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <map>
#include <vector>

#include "host.h"
#include "resfile.h"
#include "dlg_w.h"
#include "savetab_w.h"
#include "setwins_w.h"

using namespace dlg;

namespace {

enum { SA_AUTO = 100, SA_MAJOR, SA_MINOR, SA_NMAJOR, SA_NMINOR, SA_LIST, SA_REFRESH };

struct Res {
    const SaveRow *t;
    std::vector<std::string> path;	/* its name's parts, without the class */
    std::string val, lsv;		/* now, and what was last saved */
    bool haslsv = false;		/* lsv is what we saved, not what was there at the start */
    bool isnew = false, save = false;
};
struct Cat { const char *name; int nanew = 0, ntnew = 0; bool exp = false; };
struct Row { int cat, res; };		/* of the list: res -1: the category, -2: the header of its minor ones */

std::vector<Res> reslist;
std::vector<Cat> catlist;
std::vector<Row> rowlist;
HWND win, list;
bool pendingexit, filling;

/* the entry of each thing bound: by a database with the names of the table only, as Xt would find it */
std::map<int, const VRBound *>
bindings (void)
{
	static ResDB names;
	static std::map<std::vector<std::string>, int> known;	/* path to entry */
	std::map<int, const VRBound *> m;

	if (!names.size())
	    for (int i = 0; i < nsavetab; i++)
		names.putLine ((std::string (savetab[i].name) + ": " + std::to_string (i)).c_str());
	for (const VRBound &b : vr_bound()) {
	    auto k = known.find (b.path);
	    if (k == known.end()) {
		std::vector<std::string> n = {"XEphem"};
		n.insert (n.end(), b.path.begin(), b.path.end());
		const char *v = names.get (n, n);
		k = known.emplace (b.path, v ? atoi (v) : -1).first;
	    }
	    if (k->second >= 0)
		m[k->second] = &b;
	}
	return (m);
}

/* findCat: the number of the category of entry i */
int
catof (int i)
{
	for (size_t c = 0; c < catlist.size(); c++)
	    if (!strcmp (catlist[c].name, reslist[(size_t)i].t->cat))
		return ((int)c);
	return (-1);
}

/* sr_refresh: what each is now, and which differ from what was last saved; the count of major ones */
int
refresh (void)
{
	bool wantasel = isset (win, SA_MAJOR), wantmsel = isset (win, SA_MINOR);
	int totanew = 0, totntnew = 0;

	watch ([&] () {
	    std::map<int, const VRBound *> bound = bindings();
	    for (Cat &c : catlist)
		c.nanew = c.ntnew = 0;
	    for (size_t i = 0; i < reslist.size(); i++) {
		Res &r = reslist[i];
		Cat &c = catlist[(size_t)catof ((int)i)];
		auto b = bound.find ((int)i);
		if (b != bound.end()) {
		    r.val = b->second->now();
		    if (!r.haslsv)
			r.lsv = b->second->start;
		} else
		    r.val = vr_res (r.path);
		r.isnew = r.val != r.lsv;
		if (r.isnew)
		    (r.t->autosav ? c.nanew : c.ntnew)++;
		r.save = r.isnew && (r.t->autosav ? wantasel : wantmsel);
	    }
	    for (const Cat &c : catlist) {
		totanew += c.nanew;
		totntnew += c.ntnew;
	    }
	});
	char buf[128];
	snprintf (buf, sizeof(buf), "%s %3d Major preference%s been modified since last Save", totanew ? "*" : " ",
	    totanew, totanew == 1 ? " has" : "s have");
	vw_settext (GetDlgItem (win, SA_NMAJOR), buf);
	snprintf (buf, sizeof(buf), "%s %3d Minor preference%s been modified since last Save", totntnew ? "+" : " ",
	    totntnew, totntnew == 1 ? " has" : "s have");
	vw_settext (GetDlgItem (win, SA_NMINOR), buf);
	return (totanew);
}

void
cell (int row, int col, const std::string &s)
{
	std::wstring w = vw_latin (s);
	LVITEMW it = {};

	it.iSubItem = col;
	it.pszText = &w[0];
	SendMessageW (list, LVM_SETITEMTEXTW, (WPARAM)row, (LPARAM)&it);
}

/* sr_display: categories, and the resources of those that are open */
void
display (void)
{
	int top = (int)SendMessageW (list, LVM_GETTOPINDEX, 0, 0);
	const wchar_t *major = L"*", *minor = L"+";
	int cat = -1;
	bool lastas = false;

	filling = true;
	SendMessageW (list, WM_SETREDRAW, FALSE, 0);
	SendMessageW (list, LVM_DELETEALLITEMS, 0, 0);
	rowlist.clear();
	auto add = [&] (int c, int r, const std::string &name, const wchar_t *mark, int check, const std::string &val) {
	    std::wstring w = vw_latin (name);
	    LVITEMW it = {};
	    it.mask = LVIF_TEXT;
	    it.iItem = (int)rowlist.size();
	    it.pszText = &w[0];
	    SendMessageW (list, LVM_INSERTITEMW, 0, (LPARAM)&it);
	    it.stateMask = LVIS_STATEIMAGEMASK;
	    it.state = INDEXTOSTATEIMAGEMASK (check);		/* 0: no check box */
	    SendMessageW (list, LVM_SETITEMSTATE, (WPARAM)it.iItem, (LPARAM)&it);
	    if (*mark) {
		it.iSubItem = 1;
		it.pszText = const_cast<wchar_t *>(mark);
		SendMessageW (list, LVM_SETITEMTEXTW, (WPARAM)it.iItem, (LPARAM)&it);
	    }
	    if (!val.empty())
		cell (it.iItem, 2, val);
	    rowlist.push_back (Row {c, r});
	};
	for (size_t i = 0; i < reslist.size(); i++) {
	    const Res &r = reslist[i];
	    int c = catof ((int)i);
	    const Cat &ct = catlist[(size_t)c];
	    if (c != cat) {
		cat = c;
		add (c, -1, std::string (ct.exp ? "[-]  " : "[+]  ") + ct.name, ct.nanew > 0 ? major : ct.ntnew > 0 ? minor : L"", 0, "");
		lastas = true;
	    }
	    if (ct.exp) {
		if (!r.t->autosav && lastas) {
		    add (c, -2, "        Minor Preferences:", L"", 0, "");
		    lastas = false;
		}
		/* without the class, as crackNam */
		add (c, (int)i, r.t->name + strlen (W32_APPCLASS) + 1, r.isnew ? (r.t->autosav ? major : minor) : L"",
		    r.save ? 2 : 1, r.val);
	    }
	}
	/* the same place again */
	if (top > 0 && !rowlist.empty()) {
	    SendMessageW (list, LVM_ENSUREVISIBLE, rowlist.size() - 1, FALSE);
	    SendMessageW (list, LVM_ENSUREVISIBLE, (WPARAM)std::min (top, (int)rowlist.size() - 1), FALSE);
	}
	SendMessageW (list, WM_SETREDRAW, TRUE, 0);
	filling = false;
}

/* sr_save: write the chosen ones to the user's file; false if that failed */
bool
save (bool talk)
{
	std::vector<RFEntry> ents (reslist.size());
	std::vector<std::string> fb (reslist.size());
	char msg[2048];
	int nrepl = 0, nnew = 0, r = 0;

	watch ([&] () {
	    for (size_t i = 0; i < reslist.size(); i++) {
		fb[i] = std::string (reslist[i].t->name) + ":";
		ents[i].fb = fb[i].c_str();
		ents[i].val = reslist[i].val.c_str();
		ents[i].save = reslist[i].save;
	    }
	    r = rf_save (w32_resfile(), W32_APPCLASS, ents.data(), (int)ents.size(), &nrepl, &nnew, msg, (int)sizeof(msg));
	});
	if (r < 0) {
	    host_msg (1, "%s", msg);
	    return (false);
	}

	/* all saved; mark all as current */
	for (Res &e : reslist) {
	    e.save = false;
	    if (e.isnew) {
		e.lsv = e.val;
		e.haslsv = true;
		e.isnew = false;
	    }
	}
	if (talk)
	    host_msg (1, "%s:\n%3d replaced\n%3d added", w32_resfile(), nrepl, nnew);
	return (true);
}

void
layout (void)
{
	RECT c;

	GetClientRect (win, &c);
	const int M = 12, BW = 90, BH = 26, top = 144;
	MoveWindow (list, M, top, std::max (50, (int)c.right - 2*M), std::max (50, (int)c.bottom - top - BH - 2*M), TRUE);
	int gap = std::max (4, ((int)c.right - 4*BW)/5), x = gap, y = c.bottom - BH - M;
	for (int id : {(int)IDOK, (int)SA_REFRESH, (int)IDCANCEL, (int)IDHELP}) {
	    MoveWindow (GetDlgItem (win, id), x, y, BW, BH, TRUE);
	    x += BW + gap;
	}
	int w = c.right - 2*M - 28 - GetSystemMetrics (SM_CXVSCROLL) - 4;
	SendMessageW (list, LVM_SETCOLUMNWIDTH, 0, MAKELPARAM (2*w/3, 0));
	SendMessageW (list, LVM_SETCOLUMNWIDTH, 2, MAKELPARAM (w - 2*w/3, 0));
}

LRESULT
message (HWND, UINT m, WPARAM w, LPARAM l, bool &done)
{
	switch (m) {
	case WM_SIZE:
	    if (list)
		layout();
	    return (0);
	case WM_GETMINMAXINFO:
	    done = true;
	    ((MINMAXINFO *)l)->ptMinTrackSize = POINT {430, 330};
	    return (0);
	case WM_COMMAND:
	    done = true;
	    switch (LOWORD (w)) {
	    case SA_MAJOR: case SA_MINOR: case SA_REFRESH:	/* sr_refresh_cb */
		refresh();
		display();
		break;
	    case IDOK:						/* sr_save_cb */
		if (pendingexit) {
		    if (save (false)) {
			DestroyWindow (w32_main);
			return (0);
		    }
		    pendingexit = false;	/* trouble saving, so stand down */
		} else {
		    save (true);
		    refresh();
		    display();
		}
		break;
	    case IDCANCEL:					/* sr_close_cb */
		pendingexit = false;
		ShowWindow (win, SW_HIDE);
		break;
	    default:
		done = false;
	    }
	    return (0);
	case WM_CLOSE:
	    pendingexit = false;
	    return (0);
	case WM_NOTIFY:
	    {
		NMHDR *n = (NMHDR *)l;
		if (n->hwndFrom != list)
		    return (0);
		if (n->code == NM_CLICK || n->code == NM_RETURN) {	/* sr_catexp_cb */
		    int i = n->code == NM_CLICK ? ((NMITEMACTIVATE *)l)->iItem :
				    (int)SendMessageW (list, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_FOCUSED);
		    if (i >= 0 && i < (int)rowlist.size() && rowlist[(size_t)i].res == -1) {
			Cat &c = catlist[(size_t)rowlist[(size_t)i].cat];
			c.exp = !c.exp;
			display();
		    }
		} else if (n->code == LVN_ITEMCHANGED && !filling) {	/* sr_ressav_cb */
		    NMLISTVIEW *v = (NMLISTVIEW *)l;
		    if ((v->uChanged & LVIF_STATE) && ((v->uNewState ^ v->uOldState) & LVIS_STATEIMAGEMASK) && v->iItem >= 0 &&
				v->iItem < (int)rowlist.size() && rowlist[(size_t)v->iItem].res >= 0)
			reslist[(size_t)rowlist[(size_t)v->iItem].res].save =
							(v->uNewState & LVIS_STATEIMAGEMASK) == INDEXTOSTATEIMAGEMASK (2);
		}
		done = true;
		return (0);
	    }
	}
	return (0);
}

/* create_srshell */
void
create (void)
{
	const int M = 12, W = 533;
	int y = 10;

	win = vw_window (w32_main, "xephem Save", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_CLIPCHILDREN,
	    std::max (420, vr_int ({"SaveRes", "width"}, W)), std::max (300, vr_int ({"SaveRes", "height"}, 500)), message);
	auto add = [&] (const wchar_t *cls, const char *s, DWORD st, int x, int w, int id, const char *tip) {
	    vw_control (win, cls, s, st, M + x, y, w, 22, id, tip);
	    y += 24;
	};
	add (L"BUTTON", "Automatically save all tagged preferences when Quitting", CB, 0, 480, SA_AUTO,
	    "Silently save all tagged preferences when Quit");
	y += 4;
	add (L"STATIC", "", LB, 0, 480, SA_NMAJOR, "Marked * in the list");
	add (L"BUTTON", "Automatically tag modified Major preferences for saving", CB, 24, 456, SA_MAJOR,
	    "Whether modified Major preferences are selected for Saving");
	add (L"STATIC", "", LB, 0, 480, SA_NMINOR, "Marked + in the list");
	add (L"BUTTON", "Automatically tag modified Minor preferences for saving", CB, 24, 456, SA_MINOR,
	    "Whether modified Minor preferences are selected for Saving");
	list = vw_control (win, WC_LISTVIEWW, "", LVS_REPORT | LVS_NOCOLUMNHEADER | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER |
	    WS_TABSTOP, 0, 0, 10, 10, SA_LIST, NULL);
	SendMessageW (list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_CHECKBOXES);
	const struct { const wchar_t *n; int w; } cols[] = {{L"Preference", 300}, {L"", 24}, {L"Value", 160}};
	for (int i = 0; i < 3; i++) {
	    LVCOLUMNW c = {};
	    c.mask = LVCF_TEXT | LVCF_WIDTH;
	    c.pszText = const_cast<wchar_t *>(cols[i].n);
	    c.cx = cols[i].w;
	    SendMessageW (list, LVM_INSERTCOLUMNW, (WPARAM)i, (LPARAM)&c);
	}
	int order[] = {1, 0, 2};
	SendMessageW (list, LVM_SETCOLUMNORDERARRAY, 3, (LPARAM)order);
	vw_control (win, L"BUTTON", "Save now", PB | WS_GROUP, 0, 0, 10, 10, IDOK, "Write all tagged preferences to disk");
	vw_control (win, L"BUTTON", "Refresh", PB, 0, 0, 10, 10, SA_REFRESH, "Tag preferences which now differ from those last saved");
	vw_control (win, L"BUTTON", "Close", PB, 0, 0, 10, 10, IDCANCEL, "Close this window");
	helpButton (win, 0, 0, 10, 10, "Save");
	const struct { int id; const char *n; } tb[] = {{SA_AUTO, "AutoSave"}, {SA_MAJOR, "AutoSel"}, {SA_MINOR, "AutoMinorSel"}};
	for (const auto &t : tb) {
	    set (win, t.id, vr_flag ({"SaveRes", t.n, "set"}));
	    keep ({"SaveRes", t.n, "set"}, win, t.id);
	}
	place (win, "SaveRes");
	layout();
}

} // namespace

/* what the resources say now is what was last saved */
void
save_start ()
{
	for (int i = 0; i < nsavetab; i++) {
	    Res r;
	    r.t = &savetab[i];
	    for (const char *p = r.t->name + strlen (W32_APPCLASS) + 1; *p; ) {
		size_t n = strcspn (p, ".*");
		r.path.emplace_back (p, n);
		p += n + (p[n] != '\0');
	    }
	    r.lsv = vr_res (r.path);
	    reslist.push_back (r);
	    if (catlist.empty() || strcmp (catlist.back().name, r.t->cat)) {
		Cat c;
		c.name = r.t->cat;
		catlist.push_back (c);
	    }
	}
	create();
}

/* sr_manage */
void
save_open ()
{
	refresh();
	display();
	raise (win);
}

/* a resource's last saved value; "" if there is none */
std::string
save_was (const std::string &name)
{
	for (const Res &r : reslist)
	    if (name == r.t->name)
		return (r.lsv);
	return ("");
}

/* x_quit: false: the program goes on */
bool
save_quit (HWND w)
{
	int nchg = refresh();
	bool aut = isset (win, SA_AUTO);

	if (confirm()) {
	    if (!nchg || (aut && save (false)) || IsWindowVisible (win))
		return (ask (w, "Exit xephem?", {"Yes", "No"}) == 0);
	    if (ask (w, "Review unsaved Major\nresources before exiting?", {"Yes", "No"}) != 0)
		return (true);
	    pendingexit = true;		/* sr_xmanage */
	    save_open();
	    return (false);
	}
	return (!(nchg > 0 && aut && !save (false)));	/* abort exit if save failed */
}
