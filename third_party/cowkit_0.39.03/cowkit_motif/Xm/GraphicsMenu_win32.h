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
/* GraphicsMenu_win32.h: Consed's Options > Graphics Settings for a Win32 program.  CowKit 0.37.35.08,
 * requested by Forrest Cowcat ("consed 带的那些 graphic options hdr hud 都加上").  The items: Graphics API (for the
 * next start), Performance display, HDR, Shadows, Vertical sync, for every window; the
 * same menu, with this window's own items on top, opens by a right click on a performance display.
 * The settings are cowkit_x11/graphics/gfxhud.h's; the program keeps them (graphics::setKeeper).
 */
#ifndef COWKIT_MOTIF_XM_GRAPHICSMENU_WIN32_H
#define COWKIT_MOTIF_XM_GRAPHICSMENU_WIN32_H

#include <windows.h>

namespace cowkit::motif::win32 {

/* how many command ids the menu uses, from idBase on */
const int GRAPHICS_MENU_IDS = 40;

/* the menu, to be put into the program's (AppendMenu MF_POPUP), filled each time it opens: the window that
 * has it must hand WM_INITMENUPOPUP to graphicsMenuOpening and WM_COMMAND to graphicsMenuCommand (true: it
 * was one of its items) */
HMENU graphicsMenu (int idBase);
bool graphicsMenuOpening (HMENU);
bool graphicsMenuCommand (int id);
/* the text of an item, for a status line; NULL: not one of its items */
const char *graphicsMenuTip (int id);

} // namespace cowkit::motif::win32

#endif /* COWKIT_MOTIF_XM_GRAPHICSMENU_WIN32_H */
