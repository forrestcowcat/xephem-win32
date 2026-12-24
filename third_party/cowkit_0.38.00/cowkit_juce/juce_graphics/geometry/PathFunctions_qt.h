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
#include <QLineF>
#include <QPainterPath>
#include <QPainterPathStroker>
#include <QPointF>
#include <QRectF>
#include <QTransform>

namespace cowkit::juce {

  // The parts of JUCE's Path that QPainterPath has no function for. Each works on a
  // QPainterPath and adds to it, like the JUCE function of the same name; coordinates are
  // worked out in float, as JUCE does, so the points are the same. Angles are in radians,
  // clockwise from 12 o'clock (JUCE's convention; QPainterPath::arcTo counts degrees
  // anticlockwise from 3 o'clock). None of them changes the path's fill rule; JUCE's paths
  // fill with the non-zero rule, so a ported path is given Qt::WindingFill where it is made.

  // A rectangle of the given thickness around the line, as one closed sub-path.
  // A line of zero length gives four equal points in JUCE: nothing to fill, but its point widens
  // the path's bounds (Vital marks the corners of its icons' boxes this way). QPainterPath
  // drops repeated points, so here it is a sliver of zero area, 1e-6 long in x: nothing is
  // filled and the bounds are JUCE's (wider by 1e-6).
  // (0.19.0) JUCE's Path::startNewSubPath (point) followed straight away by closeSubPath: a sub-path of one
  // point. JUCE keeps it and counts it in the bounds (Vital uses it to give icons their box);
  // QPainterPath drops a lone moveTo, so here it is a sliver of zero area, 1e-6 long in x, as
  // addLineSegment makes a line of no length: nothing is filled and the bounds are JUCE's.
  void addLonePoint(QPainterPath& path, const QPointF& point);

  void addLineSegment(QPainterPath& path, const QLineF& line, float lineThickness);

  // Path::addRoundedRectangle (0.13.0): JUCE's own corners -- one cubic each with the control points
  // 0.45 of the corner size from the ends (QPainterPath::addRoundedRect draws other curves); the
  // corner sizes at most half the width and the height; corners can be left square.
  void addRoundedRectangle(QPainterPath& path, float x, float y, float width, float height,
                           float corner_size_x, float corner_size_y, bool curve_top_left = true,
                           bool curve_top_right = true, bool curve_bottom_left = true, bool curve_bottom_right = true);
  void addRoundedRectangle(QPainterPath& path, float x, float y, float width, float height, float corner_size);
  void addRoundedRectangle(QPainterPath& path, const QRectF& rectangle, float corner_size);

  // Path::addEllipse (0.14.0): JUCE's four curves, starting at the top and going clockwise, the
  // control points 0.55 of the radius from the ends (QPainterPath::addEllipse starts at the right and
  // uses 0.5523: once flattened as JUCE, the edge is a little elsewhere).
  void addEllipse(QPainterPath& path, float x, float y, float width, float height);
  void addEllipse(QPainterPath& path, const QRectF& area);

  // Part of an ellipse centred on (centreX, centreY), rotated by rotationOfEllipse, from
  // fromRadians to toRadians, as straight lines 0.05 radians apart (as JUCE). With
  // startAsNewSubPath it starts a new sub-path, otherwise it continues the current one.
  void addCentredArc(QPainterPath& path, float centreX, float centreY, float radiusX, float radiusY,
                     float rotationOfEllipse, float fromRadians, float toRadians,
                     bool startAsNewSubPath = false);

  // addCentredArc for the ellipse that fills the rectangle (x, y, w, h).
  void addArc(QPainterPath& path, float x, float y, float w, float h,
              float fromRadians, float toRadians, bool startAsNewSubPath = false);

  // Path::addBubble (0.23.0): a rounded rectangle (bodyArea, corners of cornerSize, as straight lines like
  // addArc) with a triangular arrow, arrowBaseWidth either side of its middle, out to arrowTip, on the side
  // the tip is on -- when the tip is within maximumArea, beside the body and within the body less its
  // corners and the arrow's width (JUCE's tests, half-open rectangles); no arrow otherwise. Closed. Starts
  // at the top left after the corner and goes clockwise, as JUCE. (JUCE's CallOutBox draws its outline
  // with it.)
  void addBubble(QPainterPath& path, const QRectF& bodyArea, const QRectF& maximumArea, const QPointF& arrowTip,
                 float cornerSize, float arrowBaseWidth);

  // A pie slice of the ellipse in (x, y, w, h); with innerCircleProportionalSize > 0, the
  // middle (that proportion of the size) is left out. A whole turn gives a closed ellipse
  // (a ring with the middle left out).
  void addPieSegment(QPainterPath& path, float x, float y, float width, float height,
                     float fromRadians, float toRadians, float innerCircleProportionalSize);

  // A star with numberOfPoints points, its first point at startAngle.
  void addStar(QPainterPath& path, const QPointF& centre, int numberOfPoints,
               float innerRadius, float outerRadius, float startAngle = 0.0f);

  // PathStrokeType::createStrokeWithArrowheads: the stroke of sourcePath (width, joins and
  // caps from the stroker) with an arrowhead at the start and the end of every open sub-path.
  // An arrowhead is a triangle whose tip is at the end of the line and whose base, the given
  // width, is the given length back along it; the line stops at the base. A width of 0 means no
  // arrowhead there, and that end gets the stroker's cap. Curves are followed as straight
  // lines. Replaces destPath; the result fills with Qt::WindingFill.
  void createStrokeWithArrowheads(const QPainterPathStroker& stroke, QPainterPath& destPath,
                                  const QPainterPath& sourcePath,
                                  float arrowheadStartWidth, float arrowheadStartLength,
                                  float arrowheadEndWidth, float arrowheadEndLength);

  // Path::getBounds: the smallest rectangle holding every point of the path, curve control
  // points included (QPainterPath::controlPointRect).
  QRectF getBounds(const QPainterPath& path);

  // Path::getTransformToScaleToFit: the transform that puts the path's bounds into area.
  // With preserveProportions the path keeps its shape and is placed by justification
  // (Qt::AlignLeft / AlignRight / AlignTop / AlignBottom; otherwise centred), as JUCE's
  // Justification; without it, it is stretched to fill the area.
  QTransform getTransformToScaleToFit(const QPainterPath& path, const QRectF& area,
                                      bool preserveProportions,
                                      Qt::Alignment justification = Qt::AlignCenter);

} // namespace cowkit::juce
