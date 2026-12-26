/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts (Cowcat Blue, the Glass theme, the
 * performance display, the HDR switch), first written for his Qt port of Consed, where they
 * were the port's own code (Consed has nothing of them); no Consed code is used.
 * cowkit_originals needs Qt 6 (Widgets; the HDR window: Qt 6.7 or later).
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
// guicolortext.h -- CowKit 0.3.0, consed_diff only: stands in for Consed's
// GuiColorText (a pen of the foreground color).  Not Consed's code.
#ifndef COWKIT_TEST_GUICOLORTEXT_H
#define COWKIT_TEST_GUICOLORTEXT_H
#include <QColor>
#include <QPen>
class GuiColorText {
public:
   GuiColorText( const char* szForeground, const char* ) : pen_( QColor( QString::fromLatin1( szForeground ) ) ) {}
   const QPen& gcGet() { return pen_; }
private:
   QPen pen_;
};
#endif
