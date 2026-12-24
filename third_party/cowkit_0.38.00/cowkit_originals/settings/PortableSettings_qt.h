/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt port of
 * Nestopia (nestopia-qt), where it was the port's own code (Nestopia has nothing of it); no
 * Nestopia code is used.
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

// PortableSettings_qt.h -- CowKit 0.37.35.55.05 (requested by Forrest Cowcat), from Nestopia Qt (Settings, NstQtSettings:
// 1.540.49 a file next to the program, 1.540.62 a folder from an environment variable, 1.540.77 the registry), where it
// was the port's own code. Where a program keeps its own settings, the same rules each time:
//   * the folder: the program's own (a portable program: its files beside it), or the one the environment variable
//     names when it is set (a test program points it at a folder of its own, so it never touches the user's);
//   * Windows, the folder not moved: the registry (HKEY_CURRENT_USER\Software\..., so the settings stay when a new
//     version is unpacked into a new folder); the first time, a settings file next to the program is copied in;
//   * otherwise (other systems, or the folder moved): an INI file in the folder.
// Hand settings() to UiSettings (Config::fnSettings) and the cowkit_originals parts keep theirs there too.
// Qt 6 Core.
#ifndef COWKIT_ORIGINALS_PORTABLE_SETTINGS_QT_H
#define COWKIT_ORIGINALS_PORTABLE_SETTINGS_QT_H

#include <QByteArray>
#include <QString>

QT_FORWARD_DECLARE_CLASS(QSettings)

namespace cowkit::originals
{
class PortableSettingsQt {
public:
   struct Config {
      QString soFileName = QStringLiteral( "settings.ini" );   // e.g. "nestopia-qt.ini"
      QByteArray abFolderEnv;                                   // e.g. "NST_CONFIG_DIR"; empty: none
      // Windows: the registry key, e.g. "HKEY_CURRENT_USER\\Software\\Forrest Cowcat\\Nestopia Qt\\qt"; empty: the
      // file there too
      QString soRegistryKey;
   };
   // once, before the first settings() (later: no effect on the QSettings already made)
   static void setConfig( const Config& config );
   static const Config& config();

   // the environment variable is set
   static bool bFolderMoved();
   // the folder: the variable's (made absolute and clean), else the program's
   static QString soFolder();
   // the file in it
   static QString soFile();
   // the QSettings, made the first time (registry or file, as above; never deleted)
   static QSettings& settings();
};
}  // namespace cowkit::originals

#endif
