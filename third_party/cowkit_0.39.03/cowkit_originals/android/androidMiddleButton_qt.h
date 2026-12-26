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
// from Consed's Qt 6 GUI (gui/qt6/androidMiddleButton_qt.h, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidMiddleButton_qt.h -- Qt port only (29.3.0.20), requested by Forrest
// Cowcat: the middle mouse button on the touch screen ("屏幕左下角你搞一个90度
// 扇形的区域 拿手点住 另一只手再拖 就是鼠标中键 ... 按上以后 也可以颜色变浅 也有
// 个震动反馈 变浅以后可以用另外一根手指拖选别的东西 那个扇形区域 拖不进已经最小化
// 的窗口 那个区域就是给中键的组合键预留 默认的最小化的terminal放在那个扇形的右边").
//
// The sector: a quarter of a circle in the bottom left corner of the view
// (the desktop's visible part), the same size on the screen at any zoom
// (29.3.0.21: half the distance from the view's floor to the wallpaper's
// COWCAT line, about 1.4 cm on the S23+); (29.3.0.22) invisible at rest.
// A finger on it holds the middle button "ready": the sector turns lighter
// and the phone gives one short click (androidHapticClick_qt).  While it is
// held, another finger is the mouse with the middle button down
// (androidInput_qt.cpp): in Direct Touch where it touches, as a touchpad
// at the pointer; it moving drags with the middle button, it lifted
// releases the button (a tap: a middle click).  Lifting the finger on the
// sector ends it (the button released if still down).
// Mouse events (DeX, a real mouse) go through it.
// Minimized windows keep out of it: a minimized frame that would lie on
// the sector (where QMdiArea puts minimized windows, bottom left, or
// dragged there) is moved to its right, in the first free place in its
// row -- so the Console, minimized at start, sits right of the sector.

#ifndef COWKIT_ORIGINALS_ANDROID_MIDDLEBUTTON_QT_H
#define COWKIT_ORIGINALS_ANDROID_MIDDLEBUTTON_QT_H

#include <QtGlobal>   // QT_BEGIN_NAMESPACE

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QPointF;
class QWidget;
QT_END_NAMESPACE

namespace cowkit::originals {

// once, after androidDesktopStart_qt and androidZoomStart_qt
void androidMiddleButtonStart_qt();

// is this point (logical, global) on the sector?
bool bAndroidMiddleSectorAt_qt( const QPointF& posGlobal );
// the sector held (lighter) or not; the click when it is pressed
void setAndroidMiddleSectorHeld_qt( bool bHeld );

// for the test program
QWidget* pAndroidMiddleSectorWidget_qt();

}   // namespace cowkit::originals

#endif
