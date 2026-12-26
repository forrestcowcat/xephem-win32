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

// JUCE's MouseWheelDetails (0.14.0): what JUCE tells mouseWheelMove about a wheel turn, made from Qt's
// QWheelEvent. deltaX / deltaY as JUCE's Windows code makes them: half the angle delta (120 a notch),
// limited to +-1000, over 256 (JUCE's Linux code gives a notch as 50 / 256: the same, to rounding). On
// the Mac, for precise (touchpad) scrolling -- an event with a pixel delta -- the pixel delta over 256,
// and isSmooth true; JUCE's Mac code works from the system's deltas, so the Mac's numbers are near
// JUCE's, not the same. isSmooth is false on Windows and Linux, as JUCE. isReversed: Qt's inverted().
// isInertial: Qt's momentum phase.

#include <QWheelEvent>

#include <algorithm>

namespace cowkit::juce {

  struct MouseWheelDetails {
    float deltaX = 0.0f;
    float deltaY = 0.0f;
    bool isReversed = false;
    bool isSmooth = false;
    bool isInertial = false;

    static MouseWheelDetails fromQt(const QWheelEvent* event) {
      auto amount = [](int delta) {
        return std::min(1000.0f, std::max(-1000.0f, 0.5f * static_cast<float>(delta))) / 256.0f;
      };
      MouseWheelDetails details;
#if defined(Q_OS_MACOS)
      if (!event->pixelDelta().isNull()) {
        details.deltaX = static_cast<float>(event->pixelDelta().x()) / 256.0f;
        details.deltaY = static_cast<float>(event->pixelDelta().y()) / 256.0f;
        details.isSmooth = true;
      }
      else
#endif
      {
        details.deltaX = amount(event->angleDelta().x());
        details.deltaY = amount(event->angleDelta().y());
      }
      details.isReversed = event->inverted();
      details.isInertial = event->phase() == Qt::ScrollMomentum;
      return details;
    }
  };

} // namespace cowkit::juce
