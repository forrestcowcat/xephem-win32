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
// androidInputAndroidZoom3dr_qt.h -- CowKit 0.37.41.00, requested by Forrest Cowcat: the 3dr of
// androidInput_qt and androidZoom_qt (his rule for two parts that call each other: a third one, in a
// file of its own named after both, through which the calls go; "3dr" is short for "thrider").
//
// In Consed's Qt 6 GUI the two files include each other's headers: the touch input calls the zoom
// (two fingers pinching, a finger on the joystick, the screen's pixel ratio) and the zoom calls the
// input back (the pointer keeps its place on the screen when the zoom changes).  Here neither
// includes the other; both include this, and this includes both.
#ifndef COWKIT_ORIGINALS_ANDROID_INPUT_ANDROID_ZOOM_3DR_QT_H
#define COWKIT_ORIGINALS_ANDROID_INPUT_ANDROID_ZOOM_3DR_QT_H

#include <QPointF>

namespace cowkit::originals {

class AndroidInputAndroidZoom3dr {
public:
   // androidInput_qt.cpp -> androidZoom_qt.cpp
   static void zoomPinchBegin();                                       // androidZoomPinchBegin_qt
   static void zoomPinch( qreal dRatio, QPointF posCentrePhysical );   // androidZoomPinch_qt
   static void zoomPinchEnd();                                         // androidZoomPinchEnd_qt
   static bool bJoystickAt( const QPointF& posGlobal );                // bAndroidJoystickAt_qt
   static void joystickTouch( int nPhase, const QPointF& posGlobal );  // androidJoystickTouch_qt
   static qreal dPixelRatio();                                         // dAndroidPixelRatio_qt
   // androidZoom_qt.cpp -> androidInput_qt.cpp
   static void inputZoomChanged( double dRatioOldOverNew );            // androidInputZoomChanged_qt
};

}   // namespace cowkit::originals

#endif
