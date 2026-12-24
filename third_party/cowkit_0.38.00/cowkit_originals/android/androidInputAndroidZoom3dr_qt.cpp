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
// androidInputAndroidZoom3dr_qt.cpp -- CowKit 0.37.41.00, requested by Forrest Cowcat: see
// androidInputAndroidZoom3dr_qt.h.  Each function hands on to the one named beside it there.
#include "androidInputAndroidZoom3dr_qt.h"
#include "androidInput_qt.h"
#include "androidZoom_qt.h"

namespace cowkit::originals {

void AndroidInputAndroidZoom3dr :: zoomPinchBegin() { androidZoomPinchBegin_qt(); }
void AndroidInputAndroidZoom3dr :: zoomPinch( qreal dRatio, QPointF posCentrePhysical ) { androidZoomPinch_qt( dRatio, posCentrePhysical ); }
void AndroidInputAndroidZoom3dr :: zoomPinchEnd() { androidZoomPinchEnd_qt(); }
bool AndroidInputAndroidZoom3dr :: bJoystickAt( const QPointF& posGlobal ) { return bAndroidJoystickAt_qt( posGlobal ); }
void AndroidInputAndroidZoom3dr :: joystickTouch( int nPhase, const QPointF& posGlobal ) { androidJoystickTouch_qt( nPhase, posGlobal ); }
qreal AndroidInputAndroidZoom3dr :: dPixelRatio() { return dAndroidPixelRatio_qt(); }
void AndroidInputAndroidZoom3dr :: inputZoomChanged( double dRatioOldOverNew ) { androidInputZoomChanged_qt( dRatioOldOverNew ); }

}   // namespace cowkit::originals
