/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif, the half without Qt (0.37.35.03): things Motif, Xt and Xlib give a program and
 * Win32 does not, written for Forrest Cowcat's native Windows version of XEphem. No Motif code is
 * used, in namespace cowkit::motif. No Qt, no X server; portable C++17.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
/* GraphicsMenu_win32.cpp: see GraphicsMenu_win32.h.  CowKit 0.37.35.08, requested by Forrest Cowcat. */

#include "GraphicsMenu_win32.h"

#include <cstdlib>
#include <string>
#include <vector>

#include "../../cowkit_x11/graphics/gfxhud.h"
#include "../Xlib/XPresenter.h"

namespace cowkit::motif::win32 {

namespace gfx = cowkit::graphics;

namespace {

enum { API = 0, HUD = 16, HDR, SHADOWS, VSYNC, HIDE, FLOAT, COLUMN, THIS_HDR, NOTE, GPU, MSAA0, MSAA2, MSAA4, MSAA8 };

int base = 0;
HMENU top = NULL, apis = NULL, smooth = NULL;
std::vector<std::string> keys;		/* of the Graphics API items */

std::wstring
wide (const std::string &s)
{
	int n = MultiByteToWideChar (CP_UTF8, 0, s.c_str(), -1, NULL, 0);
	std::wstring w (n > 0 ? (size_t)n : 1, L'\0');
	MultiByteToWideChar (CP_UTF8, 0, s.c_str(), -1, &w[0], n);
	w.resize (w.size() - 1);
	return (w);
}

void
item (HMENU m, int id, const std::string &s, bool on = false, bool enabled = true)
{
	AppendMenuW (m, MF_STRING | (on ? MF_CHECKED : 0u) | (enabled ? 0u : MF_GRAYED), (UINT_PTR)(base + id),
									wide (s).c_str());
}

void
radio (HMENU m, int id, const std::string &s, bool on)
{
	item (m, id, s);
	if (on) {
	    MENUITEMINFOW i;
	    ZeroMemory (&i, sizeof(i));
	    i.cbSize = sizeof(i);
	    i.fMask = MIIM_FTYPE | MIIM_STATE;
	    i.fType = MFT_STRING | MFT_RADIOCHECK;
	    i.fState = MFS_CHECKED;
	    SetMenuItemInfoW (m, (UINT)(base + id), FALSE, &i);
	}
}

void
empty (HMENU m)
{
	while (GetMenuItemCount (m) > 0)
	    RemoveMenu (m, 0, MF_BYPOSITION);
}

const char *
apiName (const std::string &k)
{
	return (k == "d3d11" ? "Direct3D 11" : k == "d3d12" ? "Direct3D 12" : k == "d3d9" ? "Direct3D 9" :
		k == "opengl" ? "OpenGL" : k == "vulkan" ? "Vulkan" : k == "gles" ? "OpenGL ES" : NULL);
}

void
fillApis (HMENU m)
{
	std::string list = XPresenter::apis(), k;
	const char *env = getenv ("COWKIT_X11_RHI");

	empty (m);
	keys.assign (1, "");
	for (size_t i = 0; i <= list.size(); i++)
	    if (i == list.size() || list[i] == ' ') {
		if (apiName (k))
		    keys.push_back (k);
		k.clear();
	    } else
		k += list[i];
	if (keys.size() == 1) {
	    item (m, NOTE, "This build draws with the CPU only", false, false);
	    return;
	}
	keys.push_back ("off");
	for (size_t i = 0; i < keys.size(); i++)
	    radio (m, API + (int)i, keys[i].empty() ? "Automatic" : keys[i] == "off" ? "Off (draw with the CPU)" :
					apiName (keys[i]), gfx::options().api == keys[i]);
	AppendMenuW (m, MF_SEPARATOR, 0, NULL);
	if (!XPresenter::trouble().empty()) {	/* 0.37.35.19 */
	    std::string t = "Drawn with the CPU: " + XPresenter::trouble();
	    item (m, NOTE, t.size() > 160 ? t.substr (0, 157) + "..." : t, false, false);
	}
	item (m, NOTE, env && *env ? std::string ("COWKIT_X11_RHI=") + env + " is set: it is used instead" :
		std::string ("Takes effect when ") + gfx::productName() + " starts again", false, false);
}

/* 0.37.35.10: anti-aliasing, for pictures drawn by the graphics card */
void
fillSmooth (HMENU m)
{
	const gfx::Options &o = gfx::options();
	bool can = o.gpu && gfx::gpuCapable();
	struct { int id, n; const char *s; } k[] = {{MSAA0, 0, "Off"}, {MSAA2, 2, "MSAA 2x"}, {MSAA4, 4, "MSAA 4x"},
							{MSAA8, 8, "MSAA 8x"}};

	empty (m);
	for (auto &i : k) {
	    radio (m, i.id, i.s, o.msaa == i.n);
	    if (!can)
		EnableMenuItem (m, (UINT)(base + i.id), MF_BYCOMMAND | MF_GRAYED);
	}
	if (!can) {
	    AppendMenuW (m, MF_SEPARATOR, 0, NULL);
	    item (m, NOTE, gfx::gpuCapable() ? "For \"Drawn by the GPU\"" : "Needs Direct3D 11, or QRhi", false, false);
	}
}

void
fill (HMENU m, HMENU a, HMENU aa, gfx::View *v)
{
	const gfx::Options &o = gfx::options();

	fillApis (a);
	fillSmooth (aa);
	if (v) {
	    if (v->mode() != gfx::View::Floating)
		item (m, HIDE, v->mode() == gfx::View::Shown ? "Hide performance display" : "Show performance display");
	    item (m, FLOAT, v->mode() == gfx::View::Floating ? "Dock performance display" : "Float performance display");
	    if (v->mode() != gfx::View::Hidden)
		item (m, COLUMN, "One column", v->narrow());
	    if (o.hdrSwitch)
		item (m, THIS_HDR, "HDR here", v->hdrOn());
	    AppendMenuW (m, MF_SEPARATOR, 0, NULL);
	}
	AppendMenuW (m, MF_POPUP, (UINT_PTR)a, L"Graphics API");
	item (m, GPU, "Drawn by the GPU", o.gpu && gfx::gpuCapable(), gfx::gpuCapable());
	AppendMenuW (m, MF_POPUP, (UINT_PTR)aa, L"Anti-aliasing");
	AppendMenuW (m, MF_SEPARATOR, 0, NULL);
	item (m, HUD, "Performance display in every window", o.hud);
	item (m, HDR, "HDR in every window", o.hdrSwitch);
	AppendMenuW (m, MF_SEPARATOR, 0, NULL);
	item (m, SHADOWS, "Shadows", o.shadows);
	item (m, VSYNC, "Vertical sync", o.vsync);
}

/* one view's menu, at the mouse */
void
popup (gfx::View &v, int x, int y)
{
	HMENU m = CreatePopupMenu(), a = CreatePopupMenu(), aa = CreatePopupMenu();
	HWND h = GetActiveWindow();
	int was = base, id;

	if (!base)
	    base = 0x7e00;
	fill (m, a, aa, &v);
	if (h)
	    SetForegroundWindow (h);
	id = TrackPopupMenuEx (m, TPM_RETURNCMD | TPM_RIGHTBUTTON, x, y, h ? h : GetDesktopWindow(), NULL);
	DestroyMenu (m);		/* and its submenus */
	bool there = false;		/* the window may have gone meanwhile */
	gfx::allViews ([&] (gfx::View &w) { there = there || &w == &v; });
	if (id == base + HIDE && there)
	    v.hideOrShow();
	else if (id == base + FLOAT && there)
	    v.floatOrDock();
	else if (id == base + COLUMN && there)
	    v.narrowOrWiden();
	else if (id == base + THIS_HDR && there)
	    v.clickHdr (24, 24);
	else if (id)
	    graphicsMenuCommand (id);
	base = was;
}

struct Hook {
    Hook () { gfx::menuHook() = popup; }
} hook;

} // namespace

HMENU
graphicsMenu (int idBase)
{
	base = idBase;
	if (!top) {
	    top = CreatePopupMenu();
	    apis = CreatePopupMenu();
	    smooth = CreatePopupMenu();
	    fill (top, apis, smooth, NULL);
	}
	return (top);
}

bool
graphicsMenuOpening (HMENU m)
{
	if (!top || (m != top && m != apis && m != smooth))
	    return (false);
	if (m == top) {
	    empty (top);
	    fill (top, apis, smooth, NULL);
	}
	return (true);
}

bool
graphicsMenuCommand (int id)
{
	const gfx::Options o = gfx::options();
	auto set = [] (const char *name, bool on) { gfx::changeOption (name, on ? "on" : "off"); };

	id -= base;
	if (id < 0 || id >= GRAPHICS_MENU_IDS)
	    return (false);
	if (id < HUD) {
	    if (id < (int)keys.size())
		gfx::changeOption ("api", keys[(size_t)id].empty() ? "auto" : keys[(size_t)id]);
	} else if (id == HUD)
	    set ("hud", !o.hud);
	else if (id == HDR)
	    set ("hdrswitch", !o.hdrSwitch);
	else if (id == SHADOWS)
	    set ("shadows", !o.shadows);
	else if (id == VSYNC)
	    set ("vsync", !o.vsync);
	else if (id == GPU)
	    gfx::changeOption ("draw", o.gpu ? "cpu" : "gpu");
	else if (id >= MSAA0 && id <= MSAA8)
	    gfx::changeOption ("msaa", id == MSAA0 ? "off" : id == MSAA2 ? "2" : id == MSAA4 ? "4" : "8");
	return (true);
}

const char *
graphicsMenuTip (int id)
{
	id -= base;
	if (id < 0 || id >= GRAPHICS_MENU_IDS)
	    return (NULL);
	return (id < HUD ? "How the pictures reach the screen, from the next start on" :
		id == HUD ? "Graphics API, frames per second, 1% low and the GPU's load in each picture's corner" :
		id == HDR ? "Colours brighter than the screen's white on an HDR display, with a switch in each picture's corners" :
		id == SHADOWS ? "Shadows under the corners' triangles" :
		id == VSYNC ? "While something moves: one frame for each refresh of the screen; off: as many as possible" :
		id == GPU ? "The graphics card draws the lines and shapes: smooth, not pixel for pixel as the original" :
		id >= MSAA0 && id <= MSAA8 ? "How smooth the edges are when the GPU draws" : "");
}

} // namespace cowkit::motif::win32
