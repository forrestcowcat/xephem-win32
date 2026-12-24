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
#include <QPainterPath>

#include <cstddef>
#include <memory>

namespace cowkit::juce {

  // JUCE's Drawable, for what an SVG's outline needs: createFromImageData reads an SVG
  // document and getOutlineAsPath gives the shapes in it as one path (QSvgRenderer can draw an
  // SVG but cannot give its outline). Read as JUCE reads them: path, rect, circle, ellipse,
  // line, polyline, polygon, use (of those), g, nested svg, transform, style, the svg's viewBox
  // (applied when it has a preserveAspectRatio) and the units in, mm, cm, pc and %. A shape
  // with a visible stroke gives the outline of its stroke, otherwise the shape itself.
  // Not read (JUCE draws them but they have no outline here): text, image, gradients, clip paths,
  // CSS classes, dashes. Data that is not an SVG (JUCE: an image) gives nullptr.
  class Drawable {
    public:
      static std::unique_ptr<Drawable> createFromImageData(const void* data, size_t numBytes);

      // Every shape's outline, the transforms applied, filling with Qt::WindingFill.
      QPainterPath getOutlineAsPath() const { return outline_; }

    private:
      Drawable() = default;

      QPainterPath outline_;
  };

} // namespace cowkit::juce
