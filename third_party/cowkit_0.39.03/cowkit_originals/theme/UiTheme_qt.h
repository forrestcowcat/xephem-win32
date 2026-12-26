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
// UiTheme_qt.h -- Qt port only (29.2.5.25).  Options > Glass Theme (the
// user: the whole program in the style of the performance display's menu,
// as a choice; the original has no such choice):
//   off (the default): Classic: the system's own look, as before;
//   on: Glass: Qt's Fusion style with a dark palette (deep blue-gray
//     windows, near-black text fields, light text, a blue selection) and
//     the glass look of the performance display's menu on the menu bar,
//     menus, tool tips, push buttons and progress bars (rounded, a thin
//     cyan border, cyan-to-purple highlights).
// Only what the palette and those widgets show changes: Consed's own
// drawing (the reads, traces, Assembly View ...) keeps its colors, and the
// colors Consed sets itself (Edit Parameters' changed values, Show Tags'
// changed rows, the scroll bar scrolled down) keep working, because they
// are palette colors and the style sheet never sets a color on those
// widgets.  Switched at once; kept by QSettings (Consed / QtPort, uiTheme:
// "classic" or "glass"); CONSED_UI_THEME=classic / glass wins.
#ifndef COWKIT_ORIGINALS_UI_THEME_QT_H
#define COWKIT_ORIGINALS_UI_THEME_QT_H   // CowKit 0.3.0: was UiTheme_qt_included

#include <QString>

namespace cowkit::originals {

class UiTheme {
public:
   static bool bIsGlassEnabled();
   // saves the choice and switches the whole program
   static void setGlassEnabled( bool bOn );
   // once, after the QApplication is made (guiapp.cpp): the saved theme
   static void setUpApplicationTheme();
   // the glass menu's style sheet (the menus here and the performance
   // display's menu, rhiCornerSwitch_qt.cpp)
   static QString soGlassMenuStyleSheet();
   // [patched] Qt port (29.2.5.30): after the application font changed
   // (Options > Use Modern UI Font): with Glass, the style sheet set again,
   // so that every widget takes the new font
   static void reapplyStyleSheet();
   // switch at once, without saving (CowKit 0.37.35.55.04, from Nestopia Qt 1.540.103: public, for the tests; was
   // private)
   static void apply( bool bGlass );
};

}   // namespace cowkit::originals

#endif
