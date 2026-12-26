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
// from Consed's Qt 6 GUI (gui/qt6/androidUiScale_qt.h, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidUiScale_qt.h -- Qt port only (29.3.0.05), requested by Forrest
// Cowcat: the Android build's UI Size menu, as Windows' display scaling:
// 100% 125% 150% 175% 200% ((29.3.0.07) also 225% ... 400%; (29.3.0.09)
// gone again, requested by Forrest Cowcat: 200% is right on the phone, and
// it is the size when none is kept).  The
// percent is of length, as Windows' (200%: twice as wide and twice as tall).
// Qt for Android draws one pixel per screen pixel, so 100% is Consed as on a
// desktop screen at 100%, on the phone's 2340 x 1080 (very small); about
// 250% matches the size of Android's own text.  (UiFontPreference_qt.cpp:
// on Android the UI font is 12 pixels, a desktop's size, so it grows with
// the rest.)  It is Qt's QT_SCALE_FACTOR,
// which must be set before the QApplication exists, so the choice is kept
// in a small file in the app's own folder ($HOME/.consed_ui_scale_qt, one
// number: 100 ... 200) and takes effect when Consed starts again.
#ifndef COWKIT_ORIGINALS_ANDROID_UISCALE_QT_H
#define COWKIT_ORIGINALS_ANDROID_UISCALE_QT_H

#include <string>
#include <QtGlobal>   // QT_BEGIN_NAMESPACE

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QMenuBar;
QT_END_NAMESPACE

namespace cowkit::originals {

// the percent kept in the file (200 if none or not one of the five)
int nAndroidUiScalePercent_qt();
// keeps it; false if the file could not be written
bool bAndroidSetUiScalePercent_qt( int nPercent );
// the file's path ($HOME/.consed_ui_scale_qt)
std::string soAndroidUiScaleFile_qt();

// at the very start of main(), before the QApplication: QT_SCALE_FACTOR
// from the file (not if QT_SCALE_FACTOR is set already)
void androidApplyUiScale_qt();

// the UI Size menu in the desktop's menu bar
void androidUiScaleMenu_qt( QMenuBar* pMenuBar );

}   // namespace cowkit::originals

#endif
