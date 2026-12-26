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
// from Consed's Qt 6 GUI (gui/qt6/androidZoom_qt.h, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidZoom_qt.h -- Qt port only (29.3.0.08), requested by Forrest Cowcat:
// the Android build's zoom: the whole desktop -- its windows, their text,
// the bases, the frames -- larger or smaller together, as a photo on a
// phone, from 100% to 400%:
//   two fingers pinching apart / together (touchpad mode)
//   Zoom > Zoom In / Zoom Out / Actual Size (100%) (also with a real mouse)
// Zoomed in, the desktop keeps its size, so only part of it is on the
// screen: the scroll bars on the right and at the bottom, and the joystick
// in the bottom right corner (a circle with a dot: push the dot the way
// the view should go, farther = faster) move the view.
//
// How: Qt's own per-screen scale factor (QHighDpiScaling, as
// QT_SCREEN_SCALE_FACTORS), changed while Consed runs, so everything is
// drawn again at the new size, sharp, not a picture stretched.  The zoom
// is on top of UI Size (androidUiScale_qt.h), which stays the starting
// size.  The area holding the windows keeps the size it had at 100% (its
// "desktop"); the point between the fingers stays where it is.
#ifndef COWKIT_ORIGINALS_ANDROID_ZOOM_QT_H
#define COWKIT_ORIGINALS_ANDROID_ZOOM_QT_H

#include <QPointF>
QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QMenuBar;
class QWidget;
QT_END_NAMESPACE

namespace cowkit::originals {

// once, after the desktop and the input (androidDesktop_qt.h,
// androidInput_qt.h): the joystick and the Zoom menu
void androidZoomStart_qt( QMenuBar* pMenuBar );

// the zoom now (1.0 = 100% ... 4.0 = 400%)
qreal dAndroidZoom_qt();
// set it; the point posAnchorPhysical (screen pixels) stays where it is;
// an invalid point: the middle of the view
void setAndroidZoom_qt( qreal dZoom, QPointF posAnchorPhysical = QPointF( -1, -1 ) );

// the pinch (from androidInput_qt.cpp): its start, then the fingers'
// distance as a ratio of the start's, around their middle (screen pixels);
// the zoom follows at most 30 times a second, and exactly at the end
void androidZoomPinchBegin_qt();
void androidZoomPinch_qt( qreal dRatio, QPointF posCentrePhysical );
void androidZoomPinchEnd_qt();

// the joystick, for touches the touchpad takes (androidInput_qt.cpp):
// is this point (logical, global) on the joystick, and a touch on it
// (0 begin, 1 move, 2 end)
bool bAndroidJoystickAt_qt( const QPointF& posGlobal );
void androidJoystickTouch_qt( int nPhase, const QPointF& posGlobal );

// the screen's device pixel ratio now (UI Size x zoom)
qreal dAndroidPixelRatio_qt();

// for the test program: the joystick widget, the view's scroll position
QWidget* pAndroidJoystickWidget_qt();

}   // namespace cowkit::originals

#endif
