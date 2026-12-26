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
/* PushB_win32.h: XmPushButton and XmToggleButton with a bitmap (XmNlabelType XmPIXMAP) for a native
 * Windows program: a tool bar's buttons.  CowKit 0.37.35.07, requested by Forrest Cowcat.
 * The pictures are X bitmaps (.xbm: bits, width, height), drawn in the palette's foreground on its
 * background; XmNlabelInsensitivePixmap too.  A toggle has no indicator (XmNindicatorOn False): it
 * stays pressed in while it is set.  WM_COMMAND with BN_CLICKED when used, as Windows' own buttons;
 * a toggle has changed by then.
 */
#ifndef COWKIT_MOTIF_XM_PUSHB_WIN32_H
#define COWKIT_MOTIF_XM_PUSHB_WIN32_H

#include <windows.h>

namespace cowkit::motif::win32 {

struct PixmapButtonArgs {
    enum Kind { Push, Toggle, Label } kind = Push;	/* Label: XmLabel, no frame, no clicks */
    int width = 0, height = 0;			/* of the bitmaps */
    const unsigned char *bits = nullptr;	/* the caller's, kept */
    const unsigned char *insensitive = nullptr;	/* when disabled; nullptr: bits, every other pixel */
    const wchar_t *tip = nullptr;		/* tool tip */
};

HWND createPixmapButton (HWND parent, int id, const PixmapButtonArgs &);
bool pixmapButtonIsSet (HWND);			/* XmToggleButtonGetState */
void pixmapButtonSet (HWND, bool on);		/* XmToggleButtonSetState (w, on, False) */
/* its size: the bitmap and the frame */
SIZE pixmapButtonSize (HWND);

} // namespace cowkit::motif::win32

#endif /* COWKIT_MOTIF_XM_PUSHB_WIN32_H */
