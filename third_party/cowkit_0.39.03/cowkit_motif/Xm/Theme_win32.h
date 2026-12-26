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
/* Theme_win32.h: a colour theme for a native Windows program's own windows -- what Motif's resources
 * (XmNbackground, XmNforeground ...) do and Windows' controls have no way to.  The program's windows
 * are made as always; every one the thread makes afterwards is dressed by itself: background, menu
 * bar and menus, buttons, check boxes, radio buttons, group boxes, texts, lists, status bar, tool
 * tips, title bar (Windows 10 2004 on), and CowKit's own controls through their palette.  Not
 * message boxes and other windows of Windows' own (#32770).
 * 0.37.35.14: colours and fonts by kind of control.
 * 0.37.35.11: also list views with their headers, drop-down lists and progress bars.
 * CowKit 0.37.35.06, requested by Forrest Cowcat ("win32的 glass 主题带上").
 */
#ifndef COWKIT_MOTIF_XM_THEME_WIN32_H
#define COWKIT_MOTIF_XM_THEME_WIN32_H

#include <windows.h>

#include "Palette_win32.h"

namespace cowkit::motif::win32 {

struct Theme {
    bool dark;				/* the title bar's and the scroll bars' kind */
    COLORREF window, text, disabled;	/* windows and what is written on them */
    COLORREF base;			/* text fields and lists */
    COLORREF button1, button2;		/* a button from top to bottom */
    COLORREF hot1, hot2;		/* with the pointer over it */
    COLORREF select1, select2;		/* pressed, or the chosen menu entry, from left to right */
    COLORREF selectText;
    COLORREF edge, hotEdge, defaultEdge;	/* a button's edge */
    COLORREF menu, separator;		/* menus */
    COLORREF tip;			/* tool tips */
    COLORREF highlight;			/* a chosen day, a check mark's box */
    Palette palette;			/* CowKit's controls */
    /* 0.37.35.14: Motif's resources by class (XmLabel.foreground, XmList.background ...); CLR_INVALID:
     * text, base.  field: one line of text; box: more of them; list: list boxes and tables */
    COLORREF labelText = CLR_INVALID, buttonText = CLR_INVALID, toggleText = CLR_INVALID, menuText = CLR_INVALID,
	fieldText = CLR_INVALID, boxText = CLR_INVALID, listText = CLR_INVALID, tipText = CLR_INVALID;
    COLORREF field = CLR_INVALID, box = CLR_INVALID, list = CLR_INVALID;
};

/* Glass: Cowcat Blue, the colours of Consed's and Chronos-28's Glass theme */
const Theme &glassTheme (void);

/* call once in the thread that makes the windows, before the first; then any time with another
 * theme (kept by the caller), NULL: Windows' own looks */
void themeStart (const Theme *t);
void setTheme (const Theme *t);
const Theme *theme (void);

/* GetSysColor for a program that paints itself: COLOR_BTNFACE, BTNTEXT, HIGHLIGHT ... as the theme says */
COLORREF themeColor (int sysColor);

/* 0.37.35.14: the scroll bars of windows are in the theme's colours too.  themeTrackPos: for a window that
 * scrolls itself, in WM_VSCROLL and WM_HSCROLL in place of SCROLLINFO's nTrackPos (which it passes);
 * themeBars: after a SetScrollInfo outside of any message to the window */
int themeTrackPos (HWND h, int nTrackPos);
void themeBars (HWND h);

/* another font in every control there is now (WM_SETFONT) */
void themeSetFont (HFONT f);
/* 0.37.35.14: other fonts for some kinds of controls (XmPushButton.fontList ...), those made later too;
 * NULL: themeSetFont's.  Controls the program gave a font of its own keep it */
struct ThemeFonts {
    HFONT button = NULL, toggle = NULL, menu = NULL, field = NULL, box = NULL, list = NULL, label = NULL, scale = NULL, tip = NULL;
};
void themeSetFonts (const ThemeFonts &f);

} // namespace cowkit::motif::win32

#endif /* COWKIT_MOTIF_XM_THEME_WIN32_H */
