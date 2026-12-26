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
// CowKit 0.3.0: moved from the Consed Qt port (29.2.5.60), where it was the
// port's own code.  The comments still tell of Consed, where it was first
// used: its "CONSED_..." variables, "Consed / QtPort" settings and
// "consed:" log lines are UiSettings' (UiSettings_qt.h) with Consed's
// configuration; with another program's they carry its names.
// win11_qt.h -- Qt port only (29.2.5.51, requested by Forrest Cowcat): the
// Windows 11 build's touches.  Only in the Windows 11 build (qmake
// "CONFIG+=win11", Qt 6.7 or later, which defines CONSED_WIN11_QT); the
// other builds never compile it, and the calls to it are inside
// #ifdef CONSED_WIN11_QT.  The original has nothing of this.
//
// CowKit 0.16.4, from Consed 29.2.5.61 (requested by Forrest Cowcat): no separate Windows 11 build.  It is
// decided at start: on Windows 11 (build 22000 or later) everything below is on; on Windows 10
// none of it is, and the program looks as without it (Qt's own style, the system font).  It
// no longer stops on Windows 10.  The environment variable <prefix>WIN11_LOOK overrides
// (UiSettings: CONSED_WIN11_LOOK in Consed): off = the Windows 10 look on Windows 11 too
// (Qt's "windowsvista" style, no DWM touches); on = the Windows 11 look on Windows 10 too
// (testing only).  <prefix>WIN11_CHECK is gone.
// With the Windows 11 look:
// - Classic theme: Qt's own Windows 11 style ("windows11"), which follows
//   Windows' light / dark setting by itself.
// - Every window's frame (DWM): rounded corners; the Mica backdrop in the
//   title bar (Windows 11 22H2 and later); the title bar dark when Windows
//   is dark, or always with Options > Glass Theme; with Glass, a thin blue
//   border as the glass menus'.  When the user switches Windows between
//   light and dark, or switches Glass Theme, every open window follows.
//   Consed's own drawing (reads, traces, Assembly View ...) is not changed.
// - Use Modern UI Font: Segoe UI Variable Text, Windows 11's own UI font,
//   at the system font's size (if it is not there: the system font, as
//   before).
//
// The window contents stay opaque: Mica shows in the title bar only.  Mica
// behind the forms needs see-through windows, which has to be measured on
// a real Windows 11 machine with the RHI drawing areas first.

#ifndef COWKIT_ORIGINALS_WIN11_QT_H
#define COWKIT_ORIGINALS_WIN11_QT_H   // CowKit 0.3.0: was win11_qt_included

#include <QtGlobal>   // CowKit 0.4.0: QT_FORWARD_DECLARE_CLASS

QT_FORWARD_DECLARE_CLASS(QFont)

namespace cowkit::originals {

// CowKit 0.16.4, from Consed 29.2.5.61 (requested by Forrest Cowcat): true when the Windows 11 look is on
// (Windows 11, or <prefix>WIN11_LOOK=on; not with <prefix>WIN11_LOOK=off).  Decided once, the
// first time it is asked.  (Replaces win11CheckWindowsVersion_qt(), which stopped on Windows 10.)
bool win11LookActive_qt();

// GuiApp, before the theme is set up (UiTheme::setUpApplicationTheme): with the Windows 11 look,
// the windows11 style as the Classic theme's system style, and the frames of every window from
// now on; without it, nothing (on Windows 11 with <prefix>WIN11_LOOK=off: the windowsvista style).
// CowKit 0.37.35.55.04: with UiSettings' bWin11VistaStyle the windowsvista style with the Windows 11 look too
void win11SetUpApplication_qt();

// UiTheme, after Glass Theme was switched: the frames of the open windows (nothing without the
// Windows 11 look)
void win11ThemeChanged_qt();

// UiFontPreference, Use Modern UI Font on, with the Windows 11 look (the caller asks
// win11LookActive_qt()): Segoe UI Variable Text if Windows has it; otherwise the font given
QFont win11ModernUiFont_qt( const QFont& fontSystem );

}   // namespace cowkit::originals

#endif
