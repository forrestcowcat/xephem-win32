/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; Win32 in cowkit_x11/win32). Written from
 * scratch; the libX11 source files that do not talk to an X server are compiled as they are, and
 * these files take the place of the ones that do, one file each, under the same names.
 * Its first use: porting Consed to Windows with its own Motif code unchanged (the Consed 29 Motif
 * line, tier 3b). Consed was written by David Gordon in Phil Green's group at the University of
 * Washington (Department of Genome Sciences). With thanks to the University of Washington, and
 * to Phil Green, David Gordon and Brent Ewing, whose permission to port Consed made all of this
 * possible. Consed first came to its author in Gerard McNeil's bioinformatics course at York
 * College, City University of New York -- a course its author then dropped.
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
// surf_qt.h -- [patched] CowKit 0.37.11 (tier 3a-M1), requested by Forrest Cowcat: what the Qt halves of cowkit_x11's backend share --
// a surface is a QImage (qt/draw_qt.cpp draws into it; qt/backend_qt.cpp presents it), and X's values
// both need (X.h; the X headers are not included on the Qt side).  Was the top of backend_qt.cpp.
#ifndef COWKIT_X11_QT_SURF_QT_H
#define COWKIT_X11_QT_SURF_QT_H

#include <QImage>
#include <QRgb>

#include <cstdint>

namespace cowx11 {
namespace be {

// ---- X's values this file needs (X.h); the X headers are not included here
enum { xShiftMask = 1 << 0, xLockMask = 1 << 1, xControlMask = 1 << 2, xMod1Mask = 1 << 3, xMod2Mask = 1 << 4,
       xMod4Mask = 1 << 6, xButton1Mask = 1 << 8, xButton2Mask = 1 << 9, xButton3Mask = 1 << 10 };
enum { xGXclear, xGXand, xGXandReverse, xGXcopy, xGXandInverted, xGXnoop, xGXxor, xGXor, xGXnor, xGXequiv,
       xGXinvert, xGXorReverse, xGXcopyInverted, xGXorInverted, xGXnand, xGXset };
enum { xLineSolid, xLineOnOffDash, xLineDoubleDash };
enum { xCapNotLast, xCapButt, xCapRound, xCapProjecting };
enum { xJoinMiter, xJoinRound, xJoinBevel };
enum { xFillSolid, xFillTiled, xFillStippled, xFillOpaqueStippled };
enum { xEvenOddRule, xWindingRule };
enum { xArcChord, xArcPieSlice };

struct Surf {
    QImage img;   // Format_RGB32; a pixel's low 24 bits are the X pixel value (depth 1: 0 or 1)
    int depth;
};

inline QRgb rgbOf(uint32_t pixel)
{
    return 0xff000000u | (pixel & 0xffffffu);
}

}  // namespace be
}  // namespace cowx11

#endif
