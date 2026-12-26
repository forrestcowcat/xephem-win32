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
// CowcatBlue_qt.h -- CowKit 0.3.0 (requested by Forrest Cowcat): Cowcat
// Blue, the colors of the Cowcat family's programs, in one place.  Set by
// Forrest Cowcat on 2026-11-25 for Ardour Florida Edition, from the Glass
// theme of his Consed Qt port (UiTheme_qt.cpp); "Glass" is the look (Fusion,
// the see-through rounded menus, the glass panels), Cowcat Blue its colors.
//
// Header only; QRgb values (QColor( CowcatBlue::rgbButton )).  The Glass
// theme still keeps its own copies (UiTheme_qt.cpp, as in Consed); the
// tests check that the ones it shares with this file are the same.
#ifndef COWKIT_ORIGINALS_COWCAT_BLUE_QT_H
#define COWKIT_ORIGINALS_COWCAT_BLUE_QT_H

#include <QRgb>

namespace cowkit::originals {
namespace CowcatBlue {

// the layers, darkest first
constexpr QRgb rgbDeepest      = 0xFF0F131B;   // borders, rulers, clocks; Glass: the text fields (Base)
constexpr QRgb rgbPanel        = 0xFF161B24;   // windows, panels, side bars; Glass: Window
constexpr QRgb rgbMenuBar      = 0xFF181E28;   // the menu bar (from Consed's screenshots)
constexpr QRgb rgbButton       = 0xFF232B39;   // buttons, tabs: Cowcat Blue itself (Glass's button
                                               // gradient #2B3443 -> #1C2330, flattened)
constexpr QRgb rgbHoverLow     = 0xFF2B3443;   // Glass: the button gradient's top
constexpr QRgb rgbHover        = 0xFF334055;   // the mouse over a button; Glass: the same
constexpr QRgb rgbPressed      = 0xFF46A0FF;   // pressed, selected, progress; Glass: rgba(70, 160, 255)
// text
constexpr QRgb rgbText         = 0xFFE6EDF5;   // Glass: the same
constexpr QRgb rgbTextDisabled = 0xFF68707C;   // gray text on Cowcat Blue (Glass's palette: #6B7686)
// the glass look's light (the glow, links); "one step brighter" for hover / focus
// is not decided yet (Forrest Cowcat)
constexpr QRgb rgbGlow         = 0xFF6EC8FF;   // Glass: rgba(110, 200, 255), its Link
// Ardour Florida Edition's own (2026-11-25)
constexpr QRgb rgbNavy         = 0xFF304057;   // the track headers: Ardour 4's gtk_audio_track
constexpr QRgb rgbWaveform     = 0xFF41CD52;   // Qt's green
constexpr QRgb rgbSelected     = 0xFFFFC400;   // LED amber: a selected waveform
// the performance display's and the HDR switch's triangles (rhiCornerSwitch_qt.h)
constexpr QRgb rgbHdrOn        = 0xFF32BE5A;   // green: HDR on, floating
constexpr QRgb rgbPerfShown    = 0xFFA020F0;   // X11's purple
constexpr QRgb rgbPerfHidden   = 0xFFFFDC00;   // yellow

}   // namespace CowcatBlue
}   // namespace cowkit::originals

#endif
