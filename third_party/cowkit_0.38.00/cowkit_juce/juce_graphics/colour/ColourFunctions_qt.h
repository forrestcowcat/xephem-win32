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

#include <QtGlobal>
#include <QColor>

namespace cowkit::juce {

  // The parts of JUCE's Colour that QColor has no function for, worked out on 8-bit ARGB as JUCE
  // does (QColor's own blending and lightening use other arithmetic).

  // Colour::overlaidWith: src drawn over dest, as normal alpha blending gives it, the alphas
  // combined (an opaque src gives src; dest transparent gives src).
  QColor overlaidWith(const QColor& dest, const QColor& src);

  // Colour::interpolatedWith (0.12.0): the colour proportion_of_other of the way to other, worked
  // out as JUCE does -- both premultiplied, mixed in 1/256 steps, unpremultiplied -- so not the same
  // as mixing the four channels by the proportion.
  QColor interpolatedWith(const QColor& colour, const QColor& other, float proportion_of_other);

  // Colour::withMultipliedAlpha (0.12.0): alpha times the multiplier, rounded as JUCE's roundToInt
  // and at most 255 (the multiplier should not be negative).
  QColor withMultipliedAlpha(const QColor& colour, float alpha_multiplier);

  // Colour::withAlpha(float) (0.13.0): the alpha set to new_alpha * 255, rounded as JUCE's
  // roundToInt; 0 at or below 0, 255 at or above 1.
  QColor withAlpha(const QColor& colour, float new_alpha);

  // Colour::darker (0.17.0): red, green and blue each times 1 / (1 + amount), cut down to a whole
  // number as JUCE's (uint8) cast does; alpha kept. amount should not be negative (JUCE: a channel
  // past 255 is undefined).
  QColor darker(const QColor& colour, float amount);

  // Colour::brighter (0.17.0): red, green and blue each 255 - (255 - channel) / (1 + amount), cut down
  // to a whole number as JUCE's (uint8) cast does; alpha kept. amount should not be negative.
  QColor brighter(const QColor& colour, float amount);
  // Colour::getBrightness (0.18.0): JUCE's HSB brightness, the largest of red, green and blue / 255.
  float getBrightness(const QColor& colour);
  // Colour::withSaturation (0.18.0): the colour with JUCE's HSB hue and brightness kept and the
  // saturation set, turned back to 8-bit RGB as JUCE does (its own rounding: not QColor's HSV); alpha
  // kept. A saturation at or below 0 gives grey at the brightness.
  QColor withSaturation(const QColor& colour, float new_saturation);
  // Colour::withMultipliedSaturation (0.36.0): the HSB saturation times the amount, at most 1, turned back
  // as withSaturation.
  QColor withMultipliedSaturation(const QColor& colour, float amount);
  // Colour::getPerceivedBrightness (0.18.0): sqrt(0.241 r^2 + 0.691 g^2 + 0.068 b^2), r, g, b from 0 to 1.
  float getPerceivedBrightness(const QColor& colour);
  // Colour::contrasting(float) (0.18.0): black (perceived brightness 0.5 or more) or white, at alpha
  // amount, overlaid on the colour.
  QColor contrasting(const QColor& colour, float amount);

} // namespace cowkit::juce
