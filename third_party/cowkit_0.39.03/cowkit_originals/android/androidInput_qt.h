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
// from Consed's Qt 6 GUI (gui/qt6/androidInput_qt.h, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidInput_qt.h -- Qt port only (29.3.0.05), requested by Forrest
// Cowcat: the Android build's touch screen as a mouse, and Android's own
// keyboard for the text fields.
//
// Touchpad (the default; Touch menu): the screen works as a laptop's
// touchpad, with a mouse pointer drawn on the screen:
//   one finger moving             moves the pointer (faster when the finger
//                                 moves faster; Touch > Pointer Speed)
//   one-finger tap                left click where the pointer is, a
//                                 quarter second later (it waits to see
//                                 whether a drag follows); two taps: a
//                                 double click
//   tap, then touch again and move
//                                 left button held while moving (drag:
//                                 select bases, move a frame, a scroll bar)
//   two-finger tap                right click (Consed's pop-up menus)
//   three-finger tap              middle click
//   two fingers moving            the mouse wheel (up / down, left / right)
//   two fingers pinching          (29.3.0.08) zoom in / out (androidZoom_qt.h)
//   a touch on the joystick       (29.3.0.08) moves the zoomed-in view
// Touch > Direct Touch: a finger is the mouse where it touches, as in
// 29.2.5.54: a tap is a left click, a finger that moves drags with the
// left button.  [patched] Qt port (29.3.0.20), requested by Forrest Cowcat
// ("在触碰模式下单手指长按是鼠标右键 右键可以搞个震动马达反馈 就是咔一下就够了"):
// one finger held still for half a second is a right click there, with a
// short click of the phone's vibration motor (androidHapticClick_qt); the
// left button is pressed only once the finger moves (or lifted: a click),
// so a long press never presses it.
// Both modes (29.3.0.20): a finger on the middle button's sector, bottom
// left, and another finger: the middle button (androidMiddleButton_qt.h).  A real mouse (DeX, Bluetooth) always
// works as a mouse; moving it hides the drawn pointer until the screen is
// touched again.
//
// Keyboard: a click in a text field that can be typed in (a box, a list's
// filter, a dialog's field) brings up Android's keyboard; Keyboard > Show
// Keyboard / Hide Keyboard by hand.  With a hardware keyboard Android
// decides itself whether to show its own.
#ifndef COWKIT_ORIGINALS_ANDROID_INPUT_QT_H
#define COWKIT_ORIGINALS_ANDROID_INPUT_QT_H

#include <QtGlobal>   // QT_BEGIN_NAMESPACE

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QMenuBar;
class QWidget;
class QObject;
class QPoint;
QT_END_NAMESPACE

namespace cowkit::originals {

// once, after the desktop (androidDesktop_qt.h): installs the touch filter,
// makes the pointer, adds the Touch and Keyboard menus to the menu bar
void androidInputStart_qt( QMenuBar* pMenuBar );

// a click on pWidget should bring up the keyboard: it takes typed text
// (input methods) and is not read-only
bool bAndroidWantsKeyboard_qt( QWidget* pWidget );

// for the test program: the pointer's place, and touchpad mode on / off
QPoint posAndroidPointer_qt();
void setAndroidPointer_qt( const QPoint& posGlobal );
bool bAndroidTouchpadMode_qt();
void setAndroidTouchpadMode_qt( bool bTouchpad );
QWidget* pAndroidPointerWidget_qt();

// [patched] Qt port (29.3.0.20), requested by Forrest Cowcat: one short
// click of the vibration motor (Android's predefined EFFECT_CLICK through
// the Vibrator service; android.permission.VIBRATE, which needs no asking:
// make_android_manifest_qt.py puts it in).  Without a motor, or if
// Android refuses: nothing.
void androidHapticClick_qt();

// (29.3.0.08) the zoom changed (androidZoom_qt.h): the pointer stays on its
// screen pixel
void androidInputZoomChanged_qt( double dRatioOldOverNew );

}   // namespace cowkit::originals

#endif
