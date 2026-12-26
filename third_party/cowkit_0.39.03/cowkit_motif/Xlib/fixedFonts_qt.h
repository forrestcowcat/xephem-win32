/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif: things Motif, Xt and Xlib give a program and Qt does not, written from scratch
 * (first for Forrest Cowcat's Qt port of Consed, where they were the port's own code; no Consed,
 * Motif or X code is used). Names are Motif's / X's own (XmDrawingArea, XSetFunction ...),
 * in namespace cowkit::motif, so that ported code keeps its call sites. Needs Qt (Widgets).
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
// fixedFonts_qt.h -- CowKit 0.16.4 (requested by Forrest Cowcat): X's bitmap fonts drawn as the X
// server draws them: a TrueType copy of the bitmap font (made by tools/bdf2ttf.py, each pixel a
// square) at its own pixel size, without antialiasing and without other fonts' glyphs filling
// in.  First done in the Consed Qt port (29.0.0.18, its fonts "Consed 9x15" and "Consed 7x13B").
// Two of X's "fixed" fonts are built in: 9x15 and 7x13B ("CowKit 9x15", "CowKit 7x13B"; X's
// misc-fixed glyphs, public domain, not Forrest Cowcat's work -- kept in CowKit by his choice,
// fonts/NOTICE.txt).  CowKit 0.16.5: a program can also bring its own TrueType copies (added with
// QFontDatabase::addApplicationFont) and get the QFont that draws them right.
#ifndef COWKIT_MOTIF_XLIB_FIXEDFONTS_QT_H
#define COWKIT_MOTIF_XLIB_FIXEDFONTS_QT_H

#include <QtGlobal>   // QT_FORWARD_DECLARE_CLASS

QT_FORWARD_DECLARE_CLASS(QFont)
QT_FORWARD_DECLARE_CLASS(QString)

namespace cowkit::motif {

// As XLoadQueryFont( display, "9x15" ): szName "9x15" or "7x13B" (X's names; any case): true, and
// font is the built-in font (added to the application's fonts on the first call; a
// QGuiApplication must exist).  Any other name, or the font could not be loaded: false, font
// unchanged.
bool XLoadQueryFont( const char* szName, QFont& font );

// 0.16.5: the same for a font the program added itself: true, and font is soFamily at nPixelSize
// pixels (the bitmap's own height) -- if the application has a font of that family.  Otherwise
// false, font unchanged (the program picks its own fallback, as Consed takes the system's fixed
// font).
bool XLoadQueryFont( const QString& soFamily, int nPixelSize, QFont& font );

// Both: no antialiasing, no font merging, fixed pitch, no kerning, the TypeWriter style hint.
// tools/bdf2ttf.py (0.16.5) makes fonts whose letters are drawn on the bitmap's own pixels and
// whose widths are whole pixels; fonts made by older copies of the script (Consed's of 29.2.5.64)
// draw letters that do not start at the cell's left too far left, and lay a line out short when
// 1000 / height is not a whole number (7x13B).

}   // namespace cowkit::motif

#endif
