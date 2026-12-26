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
// CowKit 0.16.3: moved from the Consed Qt port (29.2.5.63, x11ColorNames_qt.h), where it was
// the port's own code (Consed's original code has nothing of it).  The comments still tell
// of Consed, where it was first used.
// x11ColorNames_qt.h -- Qt port only (29).  The X11 color names (from the
// X.Org rgb.txt, MIT/X license), lower case without spaces, so the color
// names Consed uses (consedrc colors, colorDefaults.cpp, e.g. "Grey77" or
// "navy blue") give the same colors as on X.  Data and one lookup function
// only; used where the original called XAllocNamedColor.
// CowKit 0.16.5 (requested by Forrest Cowcat): the table is X.Org's rgb.txt, not Forrest Cowcat's
// work -- the one thing in CowKit that is not; kept by his choice, under its own licence (the X11
// licence of The Open Group, MIT-like), whose notice is in x11ColorNames_qt.cpp above the table
// and in x11ColorNames_LICENSE.txt.  The lookup function is his port's own code (MIT).
#ifndef COWKIT_MOTIF_XLIB_X11COLORNAMES_QT_H
#define COWKIT_MOTIF_XLIB_X11COLORNAMES_QT_H

#include <QColor>
#include <QString>


namespace cowkit::motif {

struct x11NamedColor { const char* szName; unsigned char ucRed, ucGreen, ucBlue; };

// the table (in x11ColorNames_qt.cpp; CowKit 0.16.3: was static in this header), ended by
// an entry whose name is 0
extern const x11NamedColor ax11NamedColors[];

// The X11 lookup rules: case and spaces don't matter ("Navy Blue" ==
// "navyblue"); "#rrggbb" is accepted; anything else Qt knows is a last
// resort.  Returns false for an unknown name, as XAllocNamedColor did.
// (CowKit 0.16.8: named after Xlib's XParseColor, which also turns a colour name
// into a colour; was the Consed port's ::bLookUpX11ColorName.  The arguments are
// CowKit's: no Display, Colormap or XColor.)
bool XParseColor( const char* szColorName, QColor& color );

}   // namespace cowkit::motif

#endif
