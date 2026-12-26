/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types (QPainterPath, QWidget): Qt 6 (Gui, Widgets).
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

#pragma once

// Small JUCE things more than one cowkit_juce _qt class uses (CowKit 0.12.0; until 0.11.0 they were in
// Slider_qt.h, which still includes this, so code that includes Slider_qt.h for them still builds).

namespace cowkit::juce {

  // JUCE's NotificationType
  enum NotificationType {
    dontSendNotification = 0,
    sendNotification = 1,        // (as sendNotificationAsync)
    sendNotificationSync,
    sendNotificationAsync
  };

  // JUCE's roundToInt: to the nearest, halves to even (the FPU's rounding), for |value| < 2^31.
  int roundToInt(double value);

} // namespace cowkit::juce
