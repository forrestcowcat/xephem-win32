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
// from Consed's Qt 6 GUI (gui/qt6/androidDesktop_qt.h, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidDesktop_qt.h -- Qt port only (29.2.5.54), requested by Forrest
// Cowcat: the Android build's desktop.  Qt for Android has no window
// manager: every Consed window (the main window, Aligned Reads, traces,
// Assembly View, the dialogs that stay open) would fill the screen, one
// at a time, with no frame to move, resize or close it by.  This gives
// them one: a single full-screen window holding a QMdiArea, in which each
// of Consed's windows gets a frame with a title bar (move, resize,
// minimize, maximize, close), as on a desktop; a Windows menu tiles or
// cascades them and brings any of them to the front.
//
// Nothing in Consed's own files changes for it: an event filter on the
// application puts each window into the desktop when it is first shown,
// and keeps the frame in step with what Consed does to the window
// (show / hide / close / raise / resize / move / title / delete).
// Not put on the desktop: modal dialogs (message boxes, exec()'d
// dialogs; Android shows them centered above it), menus, tool tips, and
// the frameless / see-through windows (the performance display's).
#ifndef COWKIT_ORIGINALS_ANDROID_DESKTOP_QT_H
#define COWKIT_ORIGINALS_ANDROID_DESKTOP_QT_H

#include <QtGlobal>   // QT_BEGIN_NAMESPACE

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QMainWindow;
class QMdiArea;
class QScrollArea;
class QWidget;
QT_END_NAMESPACE

namespace cowkit::originals {

// makes the desktop (shown maximized) and installs the filter; once,
// after the QApplication exists and before Consed shows its first window
void androidDesktopStart_qt();

// the desktop and its area (nullptr before androidDesktopStart_qt)
QMainWindow* pAndroidDesktop_qt();
QMdiArea* pAndroidDesktopArea_qt();
// (29.3.0.08) the scroll area holding the area (the desktop's central
// widget; zoom: androidZoom_qt.h)
QScrollArea* pAndroidDesktopScroll_qt();

// would this window go onto the desktop when shown?  (the rules above)
bool bAndroidDesktopCandidate_qt( QWidget* pWidget );

}   // namespace cowkit::originals

#endif
