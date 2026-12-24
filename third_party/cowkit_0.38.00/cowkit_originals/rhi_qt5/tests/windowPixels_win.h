/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals/rhi_qt5: GPU drawing in widgets with Qt 5.15's QRhi, first written for Forrest
 * Cowcat's Qt port of Consed, where it was the port's own code; no Consed code and no Qt code is
 * in it.  It needs Qt 5.15.2 patched with not_cowkit's not_cowkit_qtbase/5.15.2 (public QRhi).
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
// windowPixels_win.h -- From the Consed Qt port's run test (29.1.0.19), requested
// by Forrest Cowcat.  What the screen shows of a window, and comparing two
// such pictures pixel by pixel.  Windows only; for tests.
#ifndef COWKIT_WINDOW_PIXELS_WIN_H
#define COWKIT_WINDOW_PIXELS_WIN_H
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <QImage>

namespace cowkit::originals {

// the window's client area as on the screen.  Alpha 0: not this window's own
// pixels (other windows of its program in front of it, with 24 pixels around
// them for Windows' shadow; the shadow edge of a menu), so not compared.
// Windows of OTHER programs are not seen: nothing else may lie in front.
QImage windowPicture( HWND hwnd );

// pixels that differ by more than nTolerance in a channel; -1: other sizes.
// pDifference: white where they differ
int nPixelsDifferent( const QImage& imageA, const QImage& imageB, QImage* pDifference = nullptr, int nTolerance = 0 );

}   // namespace cowkit::originals

#endif
