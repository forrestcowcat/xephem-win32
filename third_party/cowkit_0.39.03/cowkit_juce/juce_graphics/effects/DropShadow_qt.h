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

// JUCE's DropShadow (CowKit 0.13.0): a soft shadow of a path, drawn as JUCE draws it -- the path
// filled white into an 8-bit mask a radius + 1 larger around (only as far as the painter's clip
// reaches, also widened by radius + 1), the mask blurred 2 * radius times across and down with JUCE's
// three-pixel average ((left + self + right + 1) / 3, the ends of a line with their one neighbour),
// then the colour drawn through the mask. Only drawForPath (what Vital uses).

#include <QColor>
#include <QPoint>

QT_FORWARD_DECLARE_CLASS(QPainter)
QT_FORWARD_DECLARE_CLASS(QPainterPath)
QT_FORWARD_DECLARE_CLASS(QImage)

namespace cowkit::juce {

  class DropShadow {
    public:
      DropShadow() = default;
      DropShadow(const QColor& shadow_colour, int radius, QPoint offset) noexcept
          : colour(shadow_colour), radius(radius), offset(offset) { }

      void drawForPath(QPainter& g, const QPainterPath& path) const;

      // (as JUCE: public members)
      QColor colour = QColor::fromRgba(0x90000000);
      int radius = 4;
      QPoint offset;
  };

  // JUCE's blurSingleChannelImage (the mask blur above) on a Format_Alpha8 / Format_Grayscale8
  // image, repetitions times each way. The image is at least 3 x 3.
  void blurSingleChannelImage(QImage& image, int repetitions);

} // namespace cowkit::juce
