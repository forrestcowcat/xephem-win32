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
/* Scale_win32.h: XmScale for a native Windows program.  CowKit 0.37.35.04, requested by Forrest Cowcat.
 * A trackbar has no value next to its slider and other rules for a click in the trough; this is
 * XmScale's: the value beside the slider (XmNshowValue), button 1 in the trough moves by
 * XmNscaleMultiple, held down it repeats, the slider drags, the wheel and the arrow keys move by
 * one (with Ctrl by the multiple), Home / End.  The largest value is at the top or right
 * (XmMAX_ON_TOP, XmMAX_ON_RIGHT), or at the left (0.37.35.06: XmMAX_ON_LEFT).
 */
#ifndef COWKIT_MOTIF_XM_SCALE_WIN32_H
#define COWKIT_MOTIF_XM_SCALE_WIN32_H

#include <windows.h>

#include <functional>

namespace cowkit::motif::win32 {

struct ScaleArgs {
    bool vertical = true;		/* XmNorientation */
    int minimum = 0, maximum = 100, value = 0;
    int multiple = 0;			/* XmNscaleMultiple; 0: a tenth of the range */
    int decimalPoints = 0;
    bool showValue = false;
    bool maxOnLeft = false;		/* XmNprocessingDirection XmMAX_ON_LEFT; not vertical */
    const wchar_t *tip = nullptr;	/* tool tip */
    std::function<void (int value)> valueChanged;	/* the slider was let go, or moved by a step */
    std::function<void (int value)> drag;		/* while it is dragged */
};

HWND createScale (HWND parent, int id, const ScaleArgs &);
int scaleGetValue (HWND);
void scaleSetValue (HWND, int value);	/* XmScaleSetValue: no callback */
void scaleSetRange (HWND, int minimum, int maximum);	/* (0.37.35.16) the value stays within: no callback */
/* (0.37.35.07) XmNprocessingDirection: the largest value at the left */
void scaleSetMaxOnLeft (HWND, bool left);
/* its thickness across, as wide as the value needs */
int scaleThickness (HWND);

} // namespace cowkit::motif::win32

#endif /* COWKIT_MOTIF_XM_SCALE_WIN32_H */
