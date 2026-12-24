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
// androidConfig_qt.h -- CowKit 0.37.41.00, requested by Forrest Cowcat (2026-12-23 14:13: the Android
// line's own parts join CowKit): what the Android parts need to know about the program they are in.
//
// The parts were written for the Android build of his Qt port of Consed ("Consed to go", 29.2.5.53 -
// 29.3.0.28), where the program's name, its folder on the phone, its settings and its file names were
// written into each file.  Here they come from two places:
//   - UiSettings (settings/UiSettings_qt.h), as for every part of cowkit_originals: the product's name
//     (soProductName), the short name files and log lines start with (abLogPrefix), the version
//     (soVersion), the settings (organization / application, or fnSettings);
//   - AndroidConfig, below: what only the Android parts ask.
// Both are set first thing in main(), before androidEarlyStartup_qt() -- that call already needs the
// short name (the UI size's file, the console).  With Consed's values every name is as it was there:
//      UiSettings: soProductName "Consed", abLogPrefix "consed", soVersion, "Consed" / "QtPort"
//      AndroidConfig: soStartFolderKey "lastAceDir", aToolNames phred phd2fasta phrap cross_match swat,
//                     aToolFiles { "assets:/consed_tools/phredpar.dat", "phredpar.dat",
//                     "PHRED_PARAMETER_FILE" }, soAllFilesReason "Consed opens and saves its projects
//                     (edit_dir, phd_dir, chromat_dir) as ordinary files, so it needs \"All files access\"."
#ifndef COWKIT_ORIGINALS_ANDROID_CONFIG_QT_H
#define COWKIT_ORIGINALS_ANDROID_CONFIG_QT_H

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

namespace cowkit::originals {

struct AndroidConfig {
   // the folder the user sees in the phone's Files app: the program starts there, and its console
   // log and its reports go there.  Empty: /storage/emulated/0/<the product's name>
   QString soSharedFolder;
   // the settings key under which the program keeps the folder it last worked in; androidStartup
   // starts there when it still exists.  Empty: always the shared folder
   QString soStartFolderKey;
   // androidStartup asks for Android's "All files access" until it is given (a program that reads and
   // writes its projects as ordinary files, anywhere on the phone).  false: not asked
   bool bAllFilesAccess = true;
   // the first sentence of that question: why the program needs it.  Empty: a general one
   QString soAllFilesReason;
   // command-line programs in the APK as lib<name>.so (androidTools_qt.h)
   QStringList aToolNames;
   // a file those programs read: copied from the APK (soFrom, e.g. "assets:/tools/x.dat") to
   // $HOME/<short name>_tools/<soName>; its path put into the environment variable abEnv (unless
   // that is set already; empty: none)
   struct ToolFile {
      QString soFrom;
      QString soName;
      QByteArray abEnv;
   };
   QList<ToolFile> aToolFiles;
   // the desktop's picture, a Qt resource or a file (androidWallpaper_qt.h).  Empty: the plain colour.
   // The one here is Forrest Cowcat's DJ logo, in CowKit's resources (res/wallpaper_qt.png)
   QString soWallpaper = QStringLiteral( ":/cowkit/android/wallpaper_qt.png" );
};

void setAndroidConfig_qt( const AndroidConfig& config );
const AndroidConfig& androidConfig_qt();

// the product's name as the user reads it: UiSettings' soProductName (which is the application's
// name, QCoreApplication's, when the program gives none); without either "App"
QString soAndroidProduct_qt();
// the short name that the parts' files and log lines start with: UiSettings' abLogPrefix ("cowkit"
// when the program gives none)
QString soAndroidFilePrefix_qt();
// AndroidConfig's soSharedFolder, or /storage/emulated/0/<the product's name>
QString soAndroidSharedFolder_qt();
// UiSettings' soVersion; without one the application's version (QCoreApplication), without that "?"
QString soAndroidVersion_qt();

}   // namespace cowkit::originals

#endif
