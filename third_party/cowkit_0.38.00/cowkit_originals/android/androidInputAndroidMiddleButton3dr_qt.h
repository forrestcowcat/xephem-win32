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
// androidInputAndroidMiddleButton3dr_qt.h -- CowKit 0.37.41.00, requested by Forrest Cowcat: the 3dr of
// androidInput_qt and androidMiddleButton_qt (his rule for two parts that call each other; see
// androidInputAndroidZoom3dr_qt.h).  The touch input asks the middle button's sector whether a finger
// is on it and tells it that it is held; the sector asks the input for the phone's short click.
#ifndef COWKIT_ORIGINALS_ANDROID_INPUT_ANDROID_MIDDLE_BUTTON_3DR_QT_H
#define COWKIT_ORIGINALS_ANDROID_INPUT_ANDROID_MIDDLE_BUTTON_3DR_QT_H

#include <QPointF>

namespace cowkit::originals {

class AndroidInputAndroidMiddleButton3dr {
public:
   // androidInput_qt.cpp -> androidMiddleButton_qt.cpp
   static bool bMiddleSectorAt( const QPointF& posGlobal );   // bAndroidMiddleSectorAt_qt
   static void setMiddleSectorHeld( bool bHeld );             // setAndroidMiddleSectorHeld_qt
   // androidMiddleButton_qt.cpp -> androidInput_qt.cpp
   static void hapticClick();                                 // androidHapticClick_qt
};

}   // namespace cowkit::originals

#endif
