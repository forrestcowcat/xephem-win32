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
// from Consed's Qt 6 GUI (gui/qt6/androidWallpaper_qt.h, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidWallpaper_qt.h -- Qt port only (29.3.0.20), requested by Forrest
// Cowcat: the Android desktop's wallpaper: his DJ Forrest Cowcat logo
// ("安卓那个壁纸你可以放这张图片 ... 宽高比不变 图中的黑你可以shift到跟这个app
// 现有风格一致的那个深蓝").
//
// android_qt/wallpaper_qt.png (the resource :/android/wallpaper_qt.png) is
// his 1440 x 1440 picture with its contrast lowered ("图片中的白可以不是纯白
// 可以把整张图片的对比度调低一点 这样看着比较低调"): black became the
// desktop's own blue-grey (#20242a, androidDesktop_qt.cpp), white a muted
// grey-blue (#a8b0bc; "那个白 再亮一点"), each channel in between on a straight line
// (c' = bg + c * ( top - bg ) / 255; made once, not at run time).  It is drawn
// in the middle of the desktop's area, scaled (smoothly, the aspect ratio
// kept) so that its height is the screen's short side -- the area's height
// at 100% zoom in landscape -- with the blue-grey around it.  Zoomed in, it
// zooms with the windows (it is part of the area).

#ifndef COWKIT_ORIGINALS_ANDROID_WALLPAPER_QT_H
#define COWKIT_ORIGINALS_ANDROID_WALLPAPER_QT_H


namespace cowkit::originals {

// once, after androidDesktopStart_qt
void androidWallpaperStart_qt();

}   // namespace cowkit::originals

#endif
