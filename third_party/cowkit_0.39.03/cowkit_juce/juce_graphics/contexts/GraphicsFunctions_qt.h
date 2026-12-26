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

// JUCE Graphics drawing calls that QPainter has no call for, or draws otherwise (CowKit 0.13.0):
// free functions on a QPainter, the brush (JUCE's current colour or gradient) given as an argument,
// as cowkit::juce::drawText takes the font. JUCE always smooths the edges of paths and of rectangles at
// fractional positions; these do as well (the painter's antialiasing turned on while they draw).
//
//   fillRoundedRectangle  JUCE's addRoundedRectangle corners (not QPainter::drawRoundedRect's), filled
//   drawRoundedRectangle  the same outline stroked as PathStrokeType(thickness): mitred joints,
//                         butt ends (QPen's defaults are bevel and square)
//   drawRect              the four sides as JUCE cuts them (top, bottom, then left and right of what
//                         is left), each filled: not QPainter::drawRect's line through pixel centres
//   fillPath / strokePath JUCE's fillPath / strokePath(PathStrokeType(thickness)); fillPath with the
//                         path's own fill rule (JUCE's setUsingNonZeroWinding; 0.18.0 -- before, always
//                         non-zero)
//   fillRect              a float rectangle with smoothed edges; an int one on whole pixels. Both draw
//                         nothing when the width or height is 0 or less, as JUCE (QPainter::fillRect
//                         fills a rectangle with a negative size, turned the other way)

#include <QBrush>
#include <QRectF>

QT_FORWARD_DECLARE_CLASS(QPainter)
QT_FORWARD_DECLARE_CLASS(QPainterPath)
QT_FORWARD_DECLARE_CLASS(QPainterPathStroker)

namespace cowkit::juce {

  void fillPath(QPainter& g, const QPainterPath& path, const QBrush& brush);
  // Graphics::fillAll (0.19.0): the painter's clip bounds as whole pixels (the whole device when there is
  // no clip), in the painter's coordinates, filled as JUCE's fillRect (Rectangle<int>)
  void fillAll(QPainter& g, const QBrush& brush);
  // Graphics::fillCheckerBoard (0.36.0): the area in squares of check_width x check_height, colour1 and
  // colour2 in turn, the square at the area's top left in colour1; only the squares the painter's clip
  // reaches are drawn (counted from the area's corner, as JUCE). One colour when the two are the same;
  // nothing when a size is 0 or less.
  void fillCheckerBoard(QPainter& g, const QRectF& area, float check_width, float check_height,
                        const QColor& colour1, const QColor& colour2);
  void strokePath(QPainter& g, const QPainterPath& path, float line_thickness, const QBrush& brush);
  // (0.14.0) with other joints and ends (JUCE's PathStrokeType(thickness, joint, end cap) -> Qt's
  // stroker with the width, join and cap style set: beveled -> Qt::BevelJoin, curved -> RoundJoin,
  // rounded -> RoundCap, square -> SquareCap); the curves flattened as JUCE first
  void strokePath(QPainter& g, const QPainterPath& path, const QPainterPathStroker& stroke, const QBrush& brush);

  void fillRect(QPainter& g, const QRectF& rectangle, const QBrush& brush);
  void fillRect(QPainter& g, const QRect& rectangle, const QBrush& brush);

  void fillRoundedRectangle(QPainter& g, const QRectF& rectangle, float corner_size, const QBrush& brush);
  void drawRoundedRectangle(QPainter& g, const QRectF& rectangle, float corner_size, float line_thickness,
                            const QBrush& brush);

  void drawRect(QPainter& g, const QRectF& rectangle, float line_thickness, const QBrush& brush);

  // Rectangle<float>::expanded / reduced (0.14.0): JUCE's -- the corner moves out (in) by the amount, the
  // size grows (shrinks) by twice it and stops at 0 (QRectF::adjusted goes negative). In float, as JUCE.
  QRectF expanded(const QRectF& rectangle, float delta);
  QRectF reduced(const QRectF& rectangle, float delta);
  // (0.18.0) Rectangle<float>::expanded / reduced with separate horizontal and vertical amounts
  QRectF expanded(const QRectF& rectangle, float delta_x, float delta_y);
  QRectF reduced(const QRectF& rectangle, float delta_x, float delta_y);

  // Graphics::fillEllipse / drawEllipse (0.14.0): JUCE's ellipse path (cowkit::juce::addEllipse) filled; drawn
  // as JUCE: a circle as the ring between two circles half the thickness out and in (filled even-odd),
  // another ellipse stroked.
  void fillEllipse(QPainter& g, const QRectF& area, const QBrush& brush);
  void drawEllipse(QPainter& g, const QRectF& area, float line_thickness, const QBrush& brush);

} // namespace cowkit::juce
