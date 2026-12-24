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
// CowKit 0.37.41.00, requested by Forrest Cowcat (2026-12-23 14:13: the Android line's own parts join CowKit):
// from Consed's Qt 6 GUI (gui/qt6/androidTools_qt.h, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidTools_qt.h -- Qt port only (29.3.0.10), requested by Forrest
// Cowcat: the external programs on the phone (phred, phd2fasta, phrap,
// cross_match, swat).
//
// They are built from their unchanged sources by
// android_qt/build_android_tools_qt.sh as Android programs named
// lib<tool>.so, put in the APK's lib/arm64-v8a/, and unpacked by Android at
// install into the app's native-library folder (the only folder an app may
// run programs from).  Consed runs its programs through the shell
// (system(), popen(): "cross_match ...", "phred ..."), which finds them on
// PATH, as on Linux.  So at start:
//   - $HOME/bin gets a link per program: phred -> <native-library
//     folder>/libphred.so, phrap -> .../libphrap.so ... (made again when the
//     APK changes, so they always point at the installed ones);
//   - $HOME/bin goes first on PATH;
//   - phred's parameter file (phredpar.dat, in the APK's assets) is copied
//     to $HOME/consed_tools/ and PHRED_PARAMETER_FILE set to it (if not set
//     already);
//   - once per APK: each program is run once without arguments (it prints
//     its usage) to show it runs on this phone; what was found, linked and
//     run is written to /storage/emulated/0/Consed/consed_android_tools_qt.txt.
// Consed's own code that runs the programs is not changed.
#ifndef COWKIT_ORIGINALS_ANDROID_TOOLS_QT_H
#define COWKIT_ORIGINALS_ANDROID_TOOLS_QT_H

#include <QString>
#include <QStringList>
#include "androidConfig_qt.h"

namespace cowkit::originals {

// the programs (lib<name>.so in the native-library folder, <name> on PATH)
QStringList aAndroidToolNames_qt();

// the work, without Android: links in soHome/bin to soNativeLibDir's
// lib<tool>.so, PATH, phredpar.dat from soPhredParFrom (if it exists);
// returns the report's lines.  (androidToolsStart_qt() calls it with
// Android's folders; the container's test calls it with its own.)
QStringList aAndroidToolsSetUp_qt( const QString& soNativeLibDir, const QString& soHome,
                                   const QList<AndroidConfig::ToolFile>& aToolFiles, bool bRunEachOnce );

#ifdef __ANDROID__
// once, at start, after "All files access" (androidStartup_qt.cpp)
void androidToolsStart_qt();
#endif

}   // namespace cowkit::originals

#endif
