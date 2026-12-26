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
// UiSettings_qt.h -- CowKit 0.3.0 (requested by Forrest Cowcat): what the
// cowkit_originals parts took from Consed, given by the program that uses them:
// the QSettings place, the environment variables' prefix, the log lines'
// prefix, the program's name in the texts the user reads, its version and
// package name (win11_qt), the HDR notice's title color, and what to do
// after the theme changed the style (Consed: UiFontPreference's per-class
// fonts on Android).
//
// Set once, right after the QApplication is made, before any other
// cowkit_originals call.  The keys inside the QSettings (uiTheme, rhiShadows,
// rhiBackend, rhiAntiAliasing, rhiVsync ...) and the variables' names after
// the prefix (UI_THEME, RHI_HDR, RHI_AA, RHI_VSYNC, RHI_OVERLAY,
// WIN11_LOOK; until 0.16.3 WIN11_CHECK) are the same as in Consed, so with Consed's configuration
// (README.md shows it) everything reads and writes what Consed
// did.  Not set: QCoreApplication's organization and application names,
// "COWKIT_", "cowkit", the application name.
#ifndef COWKIT_ORIGINALS_UI_SETTINGS_QT_H
#define COWKIT_ORIGINALS_UI_SETTINGS_QT_H

#include <QByteArray>
#include <QColor>
#include <QSettings>
#include <QString>
#include <functional>

namespace cowkit::originals {

class UiSettings {
public:
   struct Config {
      QString soOrganization;        // QSettings( organization, application )
      QString soApplication;
      // NativeFormat as Consed (Windows: the registry, HKCU\Software\<organization>\<application>);
      // IniFormat: a file, which QSettings::setPath can put elsewhere (the tests: a temporary folder)
      QSettings::Format format = QSettings::NativeFormat;
      QByteArray abEnvPrefix;        // e.g. "CONSED_": CONSED_UI_THEME
      QByteArray abLogPrefix;        // e.g. "consed": "consed: theme glass ..."
      QString soProductName;         // e.g. "Consed": "HDR is turned off for Consed ..."
      QString soVersion;             // appLog_qt's first line (0.16.6; until 0.16.3 also win11_qt's message)
      QString soPackagePrefix;       // e.g. "consed_qt6": consed_qt6-<version>-win_amd64
      QColor colorNoticeTitle;       // the HDR notice's title (invalid: QColor( 255, 214, 120 ))
      std::function<void()> fnAfterStyleChange;   // after UiTheme set the style / style sheet
      // CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt 1.540.103:
      // the program's own QSettings (not set: one made from soOrganization / soApplication / format)
      std::function<QSettings&()> fnSettings;
      // the log lines (UiTheme, win11_qt, RhiHdrQt ...), without the prefix (not set: qInfo, "<abLogPrefix>: line")
      std::function<void( const QString& )> fnLog;
      // win11_qt with the Windows 11 look: the Classic theme in Qt's Windows 10 style ("windowsvista") instead of
      // Qt's Windows 11 style; the frames (rounded corners, Mica, dark title bars) as before. Nestopia Qt 1.540.85:
      // the Windows 11 style's menus came out black and empty on the see-through menu windows
      bool bWin11VistaStyle = false;
   };

   // once, after the QApplication is made
   static void setConfig( const Config& config );
   static const Config& config();

   // the QSettings everything is kept in
   static QSettings& settings();
   // abEnvPrefix + szName ("UI_THEME" -> "CONSED_UI_THEME")
   static QByteArray envName( const char* szName );
   // the log lines' prefix, without ": "
   static const char* logPrefix();
   static QString productName();
   static QColor colorNoticeTitle();
   static void afterStyleChange();
   // CowKit 0.37.35.55.04: one log line (Config::fnLog, else qInfo with the prefix)
   static void log( const QString& soLine );
};

}   // namespace cowkit::originals

#endif
