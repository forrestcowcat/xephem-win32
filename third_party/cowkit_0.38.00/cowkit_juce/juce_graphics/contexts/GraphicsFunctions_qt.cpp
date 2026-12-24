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

#include <cowkit_juce/juce_graphics/contexts/GraphicsFunctions_qt.h>
#include <cowkit_juce/juce_graphics/geometry/PathFunctions_qt.h>

#include <QPainter>
#include <QPainterPath>
#include <QPainterPathStroker>

#include <algorithm>
#include <cmath>

namespace cowkit::juce {

  namespace {
    class SmoothEdges {
      public:
        explicit SmoothEdges(QPainter& g) : g_(g), was_on_(g.testRenderHint(QPainter::Antialiasing)) {
          g_.setRenderHint(QPainter::Antialiasing, true);
        }
        ~SmoothEdges() { g_.setRenderHint(QPainter::Antialiasing, was_on_); }

      private:
        QPainter& g_;
        bool was_on_;
    };

    // JUCE's Rectangle::removeFromTop / Bottom / Left / Right on a float rectangle
    QRectF removeFromTop(QRectF& r, qreal amount) {
      QRectF top(r.x(), r.y(), r.width(), std::min(amount, r.height()));
      r.setTop(r.top() + top.height());
      return top;
    }
    QRectF removeFromBottom(QRectF& r, qreal amount) {
      qreal h = std::min(amount, r.height());
      QRectF bottom(r.x(), r.bottom() - h, r.width(), h);
      r.setHeight(r.height() - h);
      return bottom;
    }
    QRectF removeFromLeft(QRectF& r, qreal amount) {
      QRectF left(r.x(), r.y(), std::min(amount, r.width()), r.height());
      r.setLeft(r.left() + left.width());
      return left;
    }
    QRectF removeFromRight(QRectF& r, qreal amount) {
      qreal w = std::min(amount, r.width());
      QRectF right(r.right() - w, r.y(), w, r.height());
      r.setWidth(r.width() - w);
      return right;
    }
  }

  namespace {
    // JUCE's PathFlatteningIterator on one cubic: halved until both control points are within the
    // tolerance of the halves' middle points, then three lines (to the two middle points and the
    // end), in float as JUCE.
    void flattenCubic(QPainterPath& out, float x1, float y1, float x2, float y2, float x3, float y3,
                      float x4, float y4, float tolerance_squared, int depth) {
      float m1x = (x1 + x2) * 0.5f, m1y = (y1 + y2) * 0.5f;
      float m2x = (x3 + x2) * 0.5f, m2y = (y3 + y2) * 0.5f;
      float m3x = (x3 + x4) * 0.5f, m3y = (y3 + y4) * 0.5f;
      float m4x = (m1x + m2x) * 0.5f, m4y = (m1y + m2y) * 0.5f;
      float m5x = (m3x + m2x) * 0.5f, m5y = (m3y + m2y) * 0.5f;
      float error1x = m4x - x2, error1y = m4y - y2;
      float error2x = m5x - x3, error2y = m5y - y3;
      // (the depth limit only guards against NaN and huge values; JUCE grows its stack instead)
      if (depth < 32 && (error1x * error1x + error1y * error1y > tolerance_squared ||
                         error2x * error2x + error2y * error2y > tolerance_squared)) {
        float mx = (m4x + m5x) * 0.5f, my = (m4y + m5y) * 0.5f;
        flattenCubic(out, x1, y1, m1x, m1y, m4x, m4y, mx, my, tolerance_squared, depth + 1);
        flattenCubic(out, mx, my, m5x, m5y, m3x, m3y, x4, y4, tolerance_squared, depth + 1);
      }
      else {
        out.lineTo(m4x, m4y);
        out.lineTo(m5x, m5y);
        out.lineTo(x4, y4);
      }
    }

    // The path as JUCE's renderer sees it: curves as straight lines 0.6 device pixels from the curve
    // at most (Path::defaultToleranceForMeasurement). QPainter's own flattening is finer, which shows
    // on large round corners as up to a quarter pixel of difference.
    QPainterPath flattenedAsJuce(const QPainterPath& path, const QTransform& device) {
      bool has_curves = false;
      for (int i = 0; i < path.elementCount() && !has_curves; ++i)
        has_curves = path.elementAt(i).type == QPainterPath::CurveToElement;
      if (!has_curves)
        return path;

      // the tolerance in device pixels, as JUCE flattens after transforming (exact for a uniform scale)
      double scale = std::sqrt(std::abs(device.determinant()));
      float tolerance = static_cast<float>(0.6 / (scale > 0.0 ? scale : 1.0));
      float tolerance_squared = tolerance * tolerance;

      QPainterPath out;
      out.setFillRule(path.fillRule());
      for (int i = 0; i < path.elementCount(); ++i) {
        QPainterPath::Element e = path.elementAt(i);
        if (e.type == QPainterPath::MoveToElement)
          out.moveTo(e.x, e.y);
        else if (e.type == QPainterPath::LineToElement)
          out.lineTo(e.x, e.y);
        else if (e.type == QPainterPath::CurveToElement && i + 2 < path.elementCount()) {
          QPointF start = out.currentPosition();
          QPainterPath::Element c2 = path.elementAt(i + 1);
          QPainterPath::Element end = path.elementAt(i + 2);
          flattenCubic(out, float(start.x()), float(start.y()), float(e.x), float(e.y), float(c2.x), float(c2.y),
                       float(end.x), float(end.y), tolerance_squared, 0);
          i += 2;
        }
      }
      // a closed sub-path of the source ends on its start point; closing again adds nothing
      return out;
    }
  }

  void fillPath(QPainter& g, const QPainterPath& path, const QBrush& brush) {
    SmoothEdges smooth(g);
    // (0.18.0: the path's own fill rule, as JUCE's fillPath goes by Path::isUsingNonZeroWinding --
    // until 0.17.0 every path was filled non-zero, and a path set to odd-even lost its holes)
    QPainterPath flattened = flattenedAsJuce(path, g.combinedTransform());
    flattened.setFillRule(path.fillRule());
    g.fillPath(flattened, brush);
  }

  void fillAll(QPainter& g, const QBrush& brush) {
    // (JUCE: fillRect (context.getClipBounds()) -- the clip's bounding box made whole pixels outward)
    QRectF area;
    if (g.hasClipping())
      area = g.clipBoundingRect();
    else
      area = g.combinedTransform().inverted().mapRect(QRectF(g.viewport()));
    fillRect(g, area.toAlignedRect(), brush);
  }

  void fillCheckerBoard(QPainter& g, const QRectF& area, float check_width, float check_height,
                        const QColor& colour1, const QColor& colour2) {
    if (!(check_width > 0.0f && check_height > 0.0f))
      return;
    if (colour1 == colour2) {
      fillRect(g, area, colour1);
      return;
    }
    QRectF clip_bounds;
    if (g.hasClipping())
      clip_bounds = g.clipBoundingRect();
    else
      clip_bounds = g.combinedTransform().inverted().mapRect(QRectF(g.viewport()));
    // (JUCE: the clip's integer bounds and the area's smallest integer container, intersected)
    QRect container(static_cast<int>(std::floor(area.x())), static_cast<int>(std::floor(area.y())), 0, 0);
    container.setRight(static_cast<int>(std::ceil(area.x() + area.width())) - 1);
    container.setBottom(static_cast<int>(std::ceil(area.y() + area.height())) - 1);
    QRect clipped = clip_bounds.toAlignedRect().intersected(container);
    if (clipped.width() <= 0 || clipped.height() <= 0)
      return;

    const float area_x = static_cast<float>(area.x()), area_y = static_cast<float>(area.y());
    const int check_num_x = static_cast<int>((static_cast<float>(clipped.x()) - area_x) / check_width);
    const int check_num_y = static_cast<int>((static_cast<float>(clipped.y()) - area_y) / check_height);
    const float start_x = area_x + static_cast<float>(check_num_x) * check_width;
    const float start_y = area_y + static_cast<float>(check_num_y) * check_height;
    const float right = static_cast<float>(clipped.x() + clipped.width());
    const float bottom = static_cast<float>(clipped.y() + clipped.height());

    for (int i = 0; i < 2; ++i) {
      int cy = i;
      QPainterPath checks;
      checks.setFillRule(Qt::WindingFill);
      for (float y = start_y; y < bottom; y += check_height) {
        for (float x = start_x + static_cast<float>(cy++ & 1) * check_width; x < right; x += check_width * 2.0f)
          checks.addRect(QRectF(x, y, check_width, check_height).intersected(area));
      }
      const QColor& colour = (i == ((check_num_x ^ check_num_y) & 1)) ? colour1 : colour2;
      fillPath(g, checks, colour);
    }
  }

  QRectF expanded(const QRectF& rectangle, float delta) {
    return expanded(rectangle, delta, delta);
  }

  QRectF reduced(const QRectF& rectangle, float delta) {
    return expanded(rectangle, -delta, -delta);
  }

  QRectF expanded(const QRectF& rectangle, float delta_x, float delta_y) {
    // (JUCE: the corner moves by the amount; the size does not go below 0)
    const float x = static_cast<float>(rectangle.x()), y = static_cast<float>(rectangle.y());
    const float w = static_cast<float>(rectangle.width()), h = static_cast<float>(rectangle.height());
    return QRectF(x - delta_x, y - delta_y, std::max(0.0f, w + delta_x * 2.0f), std::max(0.0f, h + delta_y * 2.0f));
  }

  QRectF reduced(const QRectF& rectangle, float delta_x, float delta_y) {
    return expanded(rectangle, -delta_x, -delta_y);
  }

  void fillEllipse(QPainter& g, const QRectF& area, const QBrush& brush) {
    QPainterPath path;
    addEllipse(path, area);
    fillPath(g, path, brush);
  }

  void drawEllipse(QPainter& g, const QRectF& area, float line_thickness, const QBrush& brush) {
    QPainterPath path;
    if (area.width() == area.height()) {
      // (JUCE: for a circle, no stroke -- the ring between the two, filled even-odd)
      const float half = line_thickness * 0.5f;
      addEllipse(path, expanded(area, half));
      addEllipse(path, reduced(area, half));
      SmoothEdges smooth(g);
      QPainterPath even_odd = flattenedAsJuce(path, g.combinedTransform());
      even_odd.setFillRule(Qt::OddEvenFill);
      g.fillPath(even_odd, brush);
    }
    else {
      addEllipse(path, area);
      strokePath(g, path, line_thickness, brush);
    }
  }

  void strokePath(QPainter& g, const QPainterPath& path, float line_thickness, const QBrush& brush) {
    QPainterPathStroker stroker;
    stroker.setWidth(line_thickness);
    stroker.setJoinStyle(Qt::MiterJoin);
    // (JUCE mitres while the point goes at most 3 thicknesses beyond the line's end, else bevels)
    stroker.setMiterLimit(3.0);
    stroker.setCapStyle(Qt::FlatCap);
    // (JUCE strokes the flattened path: its joints between the short lines are mitred as well)
    fillPath(g, stroker.createStroke(flattenedAsJuce(path, g.combinedTransform())), brush);
  }

  void strokePath(QPainter& g, const QPainterPath& path, const QPainterPathStroker& stroke, const QBrush& brush) {
    fillPath(g, stroke.createStroke(flattenedAsJuce(path, g.combinedTransform())), brush);
  }

  void fillRect(QPainter& g, const QRectF& rectangle, const QBrush& brush) {
    if (!(rectangle.width() > 0 && rectangle.height() > 0))
      return;
    SmoothEdges smooth(g);
    g.fillRect(rectangle, brush);
  }

  void fillRect(QPainter& g, const QRect& rectangle, const QBrush& brush) {
    if (rectangle.width() <= 0 || rectangle.height() <= 0)
      return;
    g.fillRect(rectangle, brush);
  }

  void fillRoundedRectangle(QPainter& g, const QRectF& rectangle, float corner_size, const QBrush& brush) {
    QPainterPath path;
    addRoundedRectangle(path, rectangle, corner_size);
    fillPath(g, path, brush);
  }

  void drawRoundedRectangle(QPainter& g, const QRectF& rectangle, float corner_size, float line_thickness,
                            const QBrush& brush) {
    QPainterPath path;
    addRoundedRectangle(path, rectangle, corner_size);
    strokePath(g, path, line_thickness, brush);
  }

  void drawRect(QPainter& g, const QRectF& rectangle, float line_thickness, const QBrush& brush) {
    QRectF r = rectangle;
    QRectF sides[4];
    sides[0] = removeFromTop(r, line_thickness);
    sides[1] = removeFromBottom(r, line_thickness);
    sides[2] = removeFromLeft(r, line_thickness);
    sides[3] = removeFromRight(r, line_thickness);
    // One path for the four, as JUCE fills its rectangle list in one go: where two sides meet inside a
    // pixel their coverage adds up (filled one by one, the second would be blended over the first).
    QPainterPath path;
    for (const QRectF& side : sides) {
      // (JUCE's RectangleList::addWithoutMerging leaves out empty rectangles)
      if (side.width() > 0 && side.height() > 0)
        path.addRect(side);
    }
    fillPath(g, path, brush);
  }

} // namespace cowkit::juce
