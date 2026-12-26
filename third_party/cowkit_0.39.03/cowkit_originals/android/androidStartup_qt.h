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
// from Consed's Qt 6 GUI (gui/qt6/androidStartup_qt.h, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidStartup_qt.h -- Qt port only (29.2.5.53), requested by Forrest
// Cowcat: the Android build (APK).  Compiled only in the android scope of
// skeleton.pro; every call to it is inside #ifdef Q_OS_ANDROID.
#ifndef COWKIT_ORIGINALS_ANDROID_STARTUP_QT_H
#define COWKIT_ORIGINALS_ANDROID_STARTUP_QT_H

#include <QString>
QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QWidget;
QT_END_NAMESPACE

namespace cowkit::originals {

// at the very start of main(), before anything reads or writes the current
// folder: an Android app starts in "/", which it cannot write; this changes
// to the app's own folder ($HOME, which Qt sets to it).  (29.2.5.54) Also:
// menu bars in their windows, not in Android's app bar.  (29.3.0.05) And
// the UI size (androidUiScale_qt.h).
void androidEarlyStartup_qt();

// after the QApplication exists (GuiApp's constructor), before the first ace
// file window: asks for "All files access" until it is allowed (Consed reads
// and writes its projects as ordinary files: edit_dir, phd_dir,
// chromat_dir), then changes to the last project folder, or to
// /storage/emulated/0/Consed (made if missing), and (29.2.5.54) starts the
// desktop that holds Consed's windows (androidDesktop_qt.h); (29.3.0.05)
// the touchpad, the keyboard and UI Size with their menus.  Returns false
// if the user chose "Exit Consed".
bool bAndroidStartup_qt();

// Android's own folder / file picker gives a content:// address; Consed
// needs the real path.  "" if it has none (e.g. a Recent or Downloads entry
// that is not a path: "msf:123").
QString soAndroidRealPath_qt( const QString& soFromPicker );

// the folder the user picked in filePopupAndGetAceFilename.cpp's window:
// its real path; "" (and a message saying to pick it through the phone's
// storage) if it has none, or if the user cancelled ("" in, "" out, no
// message)
QString soAndroidPickedFolder_qt( QWidget* pParent, const QString& soFromPicker );

}   // namespace cowkit::originals

#endif
