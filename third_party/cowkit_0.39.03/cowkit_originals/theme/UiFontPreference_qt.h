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
// UiFontPreference_qt.h -- CowKit 0.16.6 (requested by Forrest Cowcat), from the Consed Qt port
// (UiFontPreference_qt, 29, from 26 v475-v482), written anew without Consed's names: Options >
// Use Modern UI Font, the font of the menus, buttons and labels.
//   on (the default): Qt's font for the desktop (the system's dialog font; Windows 11 with
//     win11_qt: Segoe UI Variable; Android: the system font at 15 pixels);
//   off: the program's original font (setOriginalFont; Consed: the X font 7x13B, as X drew it).
// The choice is kept in UiSettings::settings() as "useModernUiFont" (Consed: its own QSettings,
// the same key, so Consed's users keep their choice).
// The program wires setFontForThemeClasses into UiSettings::Config::fnAfterStyleChange (UiTheme
// calls it after changing the style), as Consed does.
#ifndef COWKIT_ORIGINALS_THEME_UIFONTPREFERENCE_QT_H
#define COWKIT_ORIGINALS_THEME_UIFONTPREFERENCE_QT_H

#include <QFont>
#include <functional>

namespace cowkit::originals {

class UiFontPreference {
public:
   // the saved choice; true (modern) when never set
   static bool bIsModernFontEnabled();

   // saves the choice and gives the application its font (the open windows change at once; a
   // window sized for the other font may need to be opened again to fit)
   static void setModernFontEnabled( bool bOn );

   // the menu / button / label font for the saved choice
   static QFont fontForUi();

   // the font for "off": the program's (e.g. an X font through cowkit_motif's XLoadQueryFont,
   // falling back to fallbackOriginalFont()); not set: fallbackOriginalFont()
   static void setOriginalFont( std::function<QFont()> fnOriginalFont );
   // the system's fixed font, bold, 13 pixels (Consed's when its 7x13B did not load)
   static QFont fallbackOriginalFont();

   // gives the application the font for the saved choice (once there is a QApplication; the
   // program adds its font files before)
   static void setUpApplicationFont();

   // Android: the UI font for every widget class (Qt for Android's style sets Android's fonts per
   // widget class when it is made, and QApplication::setStyle() refills them); nothing on the
   // other platforms
   static void setFontForThemeClasses();
};

}   // namespace cowkit::originals

#endif
