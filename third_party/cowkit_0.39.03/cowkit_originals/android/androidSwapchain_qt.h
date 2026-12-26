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
// from Consed's Qt 6 GUI (gui/qt6/androidSwapchain_qt.h, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidSwapchain_qt.h -- Qt port only (29.3.0.25), requested by Forrest
// Cowcat: the black screen after switching to another app and back ("刚才
// 切出来 再回去就这样了": the desktop black, only the pointer drawn).
//
// What the logs showed (consed_console_qt.txt 2026-11-06 02:53, and the
// session before it in consed_android_logcat_20261106_024725.txt, 02:22):
// from the moment Consed was back in front, every repaint failed with
//    [Qt WARNING] Failed to create swapchain: -1000000001
//    [Qt WARNING] Failed to create new swapchain
// thousands of times, and nothing else.  -1000000001 is Vulkan's
// VK_ERROR_NATIVE_WINDOW_IN_USE_KHR: Android gave the window a new surface,
// and the window's Vulkan swapchain (Qt's, in the backing store: what every
// QWidget is drawn into) was still connected to it from before -- Qt's
// QRhiVulkan::recreateSwapChain() then passes that old swapchain as
// oldSwapchain, Android refuses, and it is refused the same way at every
// repaint after (Qt's own comment there describes the Android case).  The
// pointer is a separate window (androidInput_qt.cpp), so it still showed.
// Not every return to Consed does it (a race in Qt's surface handling);
// it happened twice that night.
//
// What it does: when that warning is seen (androidConsole_qt.cpp's message
// handler calls androidSwapchainInUse_qt()), each shown top-level window
// gets the same pair of events Qt sends itself when Android takes a surface
// away and gives one back (QPlatformSurfaceEvent SurfaceAboutToBeDestroyed,
// then SurfaceCreated).  The first makes Qt's backing store delete that
// window's swapchain (QBackingStoreRhiSupportWindowWatcher), which lets go
// of the surface; the next repaint makes a new swapchain, without an old
// one.  Then every window is exposed and repainted again.  At most once per
// 300 ms; after 5 tries in a row that did not help, it stops and says so in
// the console.  Each try is written to the console ("swapchain: ...").
// The warnings themselves are not hidden.

#ifndef COWKIT_ORIGINALS_ANDROID_SWAPCHAIN_QT_H
#define COWKIT_ORIGINALS_ANDROID_SWAPCHAIN_QT_H

#include <QtGlobal>   // QT_BEGIN_NAMESPACE

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QString;
QT_END_NAMESPACE

namespace cowkit::originals {

// from the message handler (any thread): this Qt warning was printed
void androidSwapchainWarning_qt( const QString& soMessage );

}   // namespace cowkit::originals

#endif
