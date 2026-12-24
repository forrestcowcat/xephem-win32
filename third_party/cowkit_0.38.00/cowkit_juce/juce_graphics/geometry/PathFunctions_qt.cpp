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

#include <cowkit_juce/juce_graphics/geometry/PathFunctions_qt.h>

#include <QPolygonF>

#include <algorithm>
#include <cmath>
#include <vector>

namespace cowkit::juce {

  namespace {
    constexpr float kPi = 3.14159265358979323846f;
    constexpr float kTwoPi = 6.28318530717958647692f;
    constexpr float kEllipseAngularIncrement = 0.05f;   // radians between the points of an arc
    constexpr double kZeroLengthSliver = 1e-6;          // addLineSegment, a line of zero length

    struct FloatPoint {
      float x;
      float y;
    };

    // The point on the ellipse around centre at angle (clockwise from 12 o'clock), in float.
    FloatPoint pointOnCircumference(FloatPoint centre, float radius_x, float radius_y, float angle) {
      return { centre.x + radius_x * std::sin(angle), centre.y - radius_y * std::cos(angle) };
    }

    // A rotation by angle around (pivot_x, pivot_y), applied to a point, in float.
    struct FloatRotation {
      float m00, m01, m02, m10, m11, m12;

      FloatRotation(float angle, float pivot_x, float pivot_y) {
        float c = std::cos(angle);
        float s = std::sin(angle);
        m00 = c;
        m01 = -s;
        m02 = -c * pivot_x + s * pivot_y + pivot_x;
        m10 = s;
        m11 = c;
        m12 = -s * pivot_x + -c * pivot_y + pivot_y;
      }

      FloatPoint apply(FloatPoint p) const {
        return { m00 * p.x + m01 * p.y + m02, m10 * p.x + m11 * p.y + m12 };
      }
    };

    // The point distance_from_start along the line from start to end and
    // perpendicular_distance to its side; the start itself when the line has no length.
    FloatPoint pointAlongLine(FloatPoint start, FloatPoint end,
                              float distance_from_start, float perpendicular_distance) {
      float delta_x = end.x - start.x;
      float delta_y = end.y - start.y;
      double length = std::hypot(static_cast<double>(delta_x), static_cast<double>(delta_y));
      if (length <= 0)
        return start;

      return { start.x + static_cast<float>((delta_x * distance_from_start -
                                             delta_y * perpendicular_distance) / length),
               start.y + static_cast<float>((delta_y * distance_from_start +
                                             delta_x * perpendicular_distance) / length) };
    }

    void moveTo(QPainterPath& path, FloatPoint p) { path.moveTo(p.x, p.y); }
    void lineTo(QPainterPath& path, FloatPoint p) { path.lineTo(p.x, p.y); }

    double distance(const QPointF& a, const QPointF& b) {
      return std::hypot(b.x() - a.x(), b.y() - a.y());
    }

    // The sub-paths of a path as lists of points (curves followed as straight lines), and
    // whether each one comes back to its start.
    struct Polyline {
      std::vector<QPointF> points;
      bool closed = false;
    };

    std::vector<Polyline> polylines(const QPainterPath& path) {
      std::vector<Polyline> result;
      const QList<QPolygonF> polygons = path.toSubpathPolygons();
      for (const QPolygonF& polygon : polygons) {
        Polyline line;
        for (const QPointF& point : polygon) {
          if (line.points.empty() || line.points.back() != point)
            line.points.push_back(point);
        }
        if (line.points.size() > 2 && line.points.front() == line.points.back()) {
          line.closed = true;
          line.points.pop_back();
        }
        if (line.points.size() > 1)
          result.push_back(line);
      }
      return result;
    }

    // Takes length off the end of an open line (as JUCE: whole segments while they are
    // shorter than what is left, keeping at least one; the last one is cut back, never to
    // nothing). The original end point, where an arrowhead's tip goes, is returned.
    QPointF shortenEnd(std::vector<QPointF>& points, double length) {
      QPointF tip = points.back();
      while (length > 0 && points.size() > 1) {
        size_t last = points.size() - 1;
        double segment = distance(points[last - 1], points[last]);
        if (segment <= length && points.size() > 2) {
          points.pop_back();
          length -= segment;
        }
        else {
          double proportion = std::min(0.9999, length / segment);
          points[last] = points[last] + (points[last - 1] - points[last]) * proportion;
          break;
        }
      }
      return tip;
    }

    // Twice the signed area enclosed by a path's sub-paths (positive: clockwise on screen).
    double signedArea(const QPainterPath& path) {
      double area = 0.0;
      for (const QPolygonF& polygon : path.toSubpathPolygons()) {
        for (int i = 0; i < polygon.size(); ++i) {
          const QPointF& p = polygon[i];
          const QPointF& q = polygon[(i + 1) % polygon.size()];
          area += p.x() * q.y() - q.x() * p.y();
        }
      }
      return area;
    }

    // Adds part to result turning the same way as the stroke it joins, so that under the
    // non-zero rule the two add up (where they overlap) instead of cancelling out.
    void addTurningLike(QPainterPath& result, const QPainterPath& part, double stroke_area) {
      if (part.isEmpty())
        return;
      if ((signedArea(part) < 0) != (stroke_area < 0))
        result.addPath(part.toReversed());
      else
        result.addPath(part);
    }

    // An arrowhead: base of the given width across the end of the line, tip beyond it.
    QPainterPath arrowhead(const QPointF& base_centre, const QPointF& towards, const QPointF& tip,
                           double width) {
      QPointF direction = base_centre - towards;
      double length = std::hypot(direction.x(), direction.y());
      QPainterPath head;
      if (length <= 0)
        return head;

      QPointF normal(-direction.y() / length * width * 0.5, direction.x() / length * width * 0.5);
      head.moveTo(base_centre + normal);
      head.lineTo(tip);
      head.lineTo(base_centre - normal);
      head.closeSubpath();
      return head;
    }

    // The stroker's cap at the end of a line drawn with flat caps: a half circle (round) or a
    // half square (square) of the line's width, past end in the line's direction.
    QPainterPath lineEnd(Qt::PenCapStyle cap, const QPointF& end, const QPointF& towards, double width) {
      QPainterPath result;
      QPointF direction = end - towards;
      double length = std::hypot(direction.x(), direction.y());
      if (length <= 0 || cap == Qt::FlatCap)
        return result;

      double half = width * 0.5;
      QPointF forward = direction / length * half;
      QPointF normal(-forward.y(), forward.x());
      result.moveTo(end + normal);
      if (cap == Qt::SquareCap) {
        result.lineTo(end + normal + forward);
        result.lineTo(end - normal + forward);
        result.lineTo(end - normal);
        result.closeSubpath();
        return result;
      }

      // QPainterPath's angles: degrees, anticlockwise on screen from 3 o'clock
      constexpr double kDegrees = 180.0 / 3.14159265358979323846;
      double normal_angle = std::atan2(-normal.y(), normal.x()) * kDegrees;
      double forward_angle = std::atan2(-forward.y(), forward.x()) * kDegrees;
      double turn = std::remainder(forward_angle - normal_angle, 360.0);
      result.arcTo(QRectF(end.x() - half, end.y() - half, 2.0 * half, 2.0 * half),
                   normal_angle, turn > 0 ? 180.0 : -180.0);
      result.closeSubpath();
      return result;
    }
  } // namespace

  void addLineSegment(QPainterPath& path, const QLineF& line, float lineThickness) {
    FloatPoint start = { static_cast<float>(line.x1()), static_cast<float>(line.y1()) };
    FloatPoint end = { static_cast<float>(line.x2()), static_cast<float>(line.y2()) };

    if (start.x == end.x && start.y == end.y) {
      path.moveTo(start.x, start.y);
      path.lineTo(start.x + kZeroLengthSliver, start.y);
      path.lineTo(start.x, start.y);
      path.closeSubpath();
      return;
    }

    float half_thickness = lineThickness * 0.5f;
    moveTo(path, pointAlongLine(start, end, 0, half_thickness));
    lineTo(path, pointAlongLine(start, end, 0, -half_thickness));
    lineTo(path, pointAlongLine(end, start, 0, half_thickness));
    lineTo(path, pointAlongLine(end, start, 0, -half_thickness));
    path.closeSubpath();
  }

  void addEllipse(QPainterPath& path, float x, float y, float width, float height) {
    const float hw = width * 0.5f;
    const float hw55 = hw * 0.55f;
    const float hh = height * 0.5f;
    const float hh55 = hh * 0.55f;
    const float cx = x + hw;
    const float cy = y + hh;
    path.moveTo(cx, cy - hh);
    path.cubicTo(cx + hw55, cy - hh, cx + hw, cy - hh55, cx + hw, cy);
    path.cubicTo(cx + hw, cy + hh55, cx + hw55, cy + hh, cx, cy + hh);
    path.cubicTo(cx - hw55, cy + hh, cx - hw, cy + hh55, cx - hw, cy);
    path.cubicTo(cx - hw, cy - hh55, cx - hw55, cy - hh, cx, cy - hh);
    path.closeSubpath();
  }

  void addEllipse(QPainterPath& path, const QRectF& area) {
    addEllipse(path, static_cast<float>(area.x()), static_cast<float>(area.y()), static_cast<float>(area.width()),
               static_cast<float>(area.height()));
  }

  void addCentredArc(QPainterPath& path, float centreX, float centreY, float radiusX, float radiusY,
                     float rotationOfEllipse, float fromRadians, float toRadians,
                     bool startAsNewSubPath) {
    if (!(radiusX > 0.0f && radiusY > 0.0f))
      return;

    FloatPoint centre = { centreX, centreY };
    FloatRotation rotation(rotationOfEllipse, centreX, centreY);
    auto point = [&](float angle) {
      return rotation.apply(pointOnCircumference(centre, radiusX, radiusY, angle));
    };

    float angle = fromRadians;
    if (startAsNewSubPath)
      moveTo(path, point(angle));

    if (fromRadians < toRadians) {
      if (startAsNewSubPath)
        angle += kEllipseAngularIncrement;

      while (angle < toRadians) {
        lineTo(path, point(angle));
        angle += kEllipseAngularIncrement;
      }
    }
    else {
      if (startAsNewSubPath)
        angle -= kEllipseAngularIncrement;

      while (angle > toRadians) {
        lineTo(path, point(angle));
        angle -= kEllipseAngularIncrement;
      }
    }

    lineTo(path, point(toRadians));
  }

  void addArc(QPainterPath& path, float x, float y, float w, float h,
              float fromRadians, float toRadians, bool startAsNewSubPath) {
    float radius_x = w / 2.0f;
    float radius_y = h / 2.0f;
    addCentredArc(path, x + radius_x, y + radius_y, radius_x, radius_y, 0.0f,
                  fromRadians, toRadians, startAsNewSubPath);
  }

  void addBubble(QPainterPath& path, const QRectF& bodyArea, const QRectF& maximumArea, const QPointF& arrowTip,
                 float cornerSize, float arrowBaseWidth) {
    // (JUCE's Rectangle<float>, in floats, and its half-open contains)
    struct Box {
      float x, y, w, h;
      float right() const { return x + w; }
      float bottom() const { return y + h; }
      bool contains(FloatPoint p) const { return p.x >= x && p.y >= y && p.x < x + w && p.y < y + h; }
    };
    Box body = { static_cast<float>(bodyArea.x()), static_cast<float>(bodyArea.y()),
                 static_cast<float>(bodyArea.width()), static_cast<float>(bodyArea.height()) };
    Box maximum = { static_cast<float>(maximumArea.x()), static_cast<float>(maximumArea.y()),
                    static_cast<float>(maximumArea.width()), static_cast<float>(maximumArea.height()) };
    FloatPoint tip = { static_cast<float>(arrowTip.x()), static_cast<float>(arrowTip.y()) };

    float half_w = body.w / 2.0f;
    float half_h = body.h / 2.0f;
    float corner_w = std::min(cornerSize, half_w);
    float corner_h = std::min(cornerSize, half_h);
    float corner_w2 = 2.0f * corner_w;
    float corner_h2 = 2.0f * corner_h;

    moveTo(path, { body.x + corner_w, body.y });

    // (JUCE's Rectangle::reduced: the size no less than 0)
    float reduce_x = std::min(half_w - 1.0f, corner_w + arrowBaseWidth);
    float reduce_y = std::min(half_h - 1.0f, corner_h + arrowBaseWidth);
    Box target_limit = { body.x + reduce_x, body.y + reduce_y,
                         std::max(0.0f, body.w - reduce_x * 2.0f), std::max(0.0f, body.h - reduce_y * 2.0f) };

    if (Box{ target_limit.x, maximum.y, target_limit.w, body.y - maximum.y }.contains(tip)) {
      lineTo(path, { tip.x - arrowBaseWidth, body.y });
      lineTo(path, { tip.x, tip.y });
      lineTo(path, { tip.x + arrowBaseWidth, body.y });
    }

    lineTo(path, { body.right() - corner_w, body.y });
    addArc(path, body.right() - corner_w2, body.y, corner_w2, corner_h2, 0, kPi / 2.0f);

    if (Box{ body.right(), target_limit.y, maximum.right() - body.right(), target_limit.h }.contains(tip)) {
      lineTo(path, { body.right(), tip.y - arrowBaseWidth });
      lineTo(path, { tip.x, tip.y });
      lineTo(path, { body.right(), tip.y + arrowBaseWidth });
    }

    lineTo(path, { body.right(), body.bottom() - corner_h });
    addArc(path, body.right() - corner_w2, body.bottom() - corner_h2, corner_w2, corner_h2, kPi / 2.0f, kPi);

    if (Box{ target_limit.x, body.bottom(), target_limit.w, maximum.bottom() - body.bottom() }.contains(tip)) {
      lineTo(path, { tip.x + arrowBaseWidth, body.bottom() });
      lineTo(path, { tip.x, tip.y });
      lineTo(path, { tip.x - arrowBaseWidth, body.bottom() });
    }

    lineTo(path, { body.x + corner_w, body.bottom() });
    addArc(path, body.x, body.bottom() - corner_h2, corner_w2, corner_h2, kPi, kPi * 1.5f);

    if (Box{ maximum.x, target_limit.y, body.x - maximum.x, target_limit.h }.contains(tip)) {
      lineTo(path, { body.x, tip.y + arrowBaseWidth });
      lineTo(path, { tip.x, tip.y });
      lineTo(path, { body.x, tip.y - arrowBaseWidth });
    }

    lineTo(path, { body.x, body.y + corner_h });
    addArc(path, body.x, body.y, corner_w2, corner_h2, kPi * 1.5f, kPi * 2.0f - 0.05f);

    path.closeSubpath();
  }

  void addPieSegment(QPainterPath& path, float x, float y, float width, float height,
                     float fromRadians, float toRadians, float innerCircleProportionalSize) {
    float radius_x = width * 0.5f;
    float radius_y = height * 0.5f;
    FloatPoint centre = { x + radius_x, y + radius_y };

    moveTo(path, pointOnCircumference(centre, radius_x, radius_y, fromRadians));
    addArc(path, x, y, width, height, fromRadians, toRadians);

    if (std::abs(fromRadians - toRadians) > kPi * 1.999f) {
      path.closeSubpath();

      if (innerCircleProportionalSize > 0) {
        radius_x *= innerCircleProportionalSize;
        radius_y *= innerCircleProportionalSize;

        moveTo(path, pointOnCircumference(centre, radius_x, radius_y, toRadians));
        addArc(path, centre.x - radius_x, centre.y - radius_y, radius_x * 2.0f, radius_y * 2.0f,
               toRadians, fromRadians);
      }
    }
    else {
      if (innerCircleProportionalSize > 0) {
        radius_x *= innerCircleProportionalSize;
        radius_y *= innerCircleProportionalSize;

        addArc(path, centre.x - radius_x, centre.y - radius_y, radius_x * 2.0f, radius_y * 2.0f,
               toRadians, fromRadians);
      }
      else
        lineTo(path, centre);
    }

    path.closeSubpath();
  }

  void addRoundedRectangle(QPainterPath& path, float x, float y, float width, float height,
                           float corner_size_x, float corner_size_y, bool curve_top_left,
                           bool curve_top_right, bool curve_bottom_left, bool curve_bottom_right) {
    corner_size_x = std::min(corner_size_x, width * 0.5f);
    corner_size_y = std::min(corner_size_y, height * 0.5f);
    float handle_x = corner_size_x * 0.45f;
    float handle_y = corner_size_y * 0.45f;
    float x2 = x + width;
    float y2 = y + height;

    if (curve_top_left) {
      path.moveTo(x, y + corner_size_y);
      path.cubicTo(x, y + handle_y, x + handle_x, y, x + corner_size_x, y);
    }
    else
      path.moveTo(x, y);

    if (curve_top_right) {
      path.lineTo(x2 - corner_size_x, y);
      path.cubicTo(x2 - handle_x, y, x2, y + handle_y, x2, y + corner_size_y);
    }
    else
      path.lineTo(x2, y);

    if (curve_bottom_right) {
      path.lineTo(x2, y2 - corner_size_y);
      path.cubicTo(x2, y2 - handle_y, x2 - handle_x, y2, x2 - corner_size_x, y2);
    }
    else
      path.lineTo(x2, y2);

    if (curve_bottom_left) {
      path.lineTo(x + corner_size_x, y2);
      path.cubicTo(x + handle_x, y2, x, y2 - handle_y, x, y2 - corner_size_y);
    }
    else
      path.lineTo(x, y2);

    path.closeSubpath();
  }

  void addRoundedRectangle(QPainterPath& path, float x, float y, float width, float height, float corner_size) {
    addRoundedRectangle(path, x, y, width, height, corner_size, corner_size);
  }

  void addRoundedRectangle(QPainterPath& path, const QRectF& rectangle, float corner_size) {
    addRoundedRectangle(path, static_cast<float>(rectangle.x()), static_cast<float>(rectangle.y()),
                        static_cast<float>(rectangle.width()), static_cast<float>(rectangle.height()), corner_size);
  }

  void addStar(QPainterPath& path, const QPointF& centre, int numberOfPoints,
               float innerRadius, float outerRadius, float startAngle) {
    if (numberOfPoints <= 1)
      return;

    FloatPoint middle = { static_cast<float>(centre.x()), static_cast<float>(centre.y()) };
    float angle_between_points = kTwoPi / static_cast<float>(numberOfPoints);

    for (int i = 0; i < numberOfPoints; ++i) {
      float angle = startAngle + static_cast<float>(i) * angle_between_points;
      FloatPoint p = pointOnCircumference(middle, outerRadius, outerRadius, angle);

      if (i == 0)
        moveTo(path, p);
      else
        lineTo(path, p);

      lineTo(path, pointOnCircumference(middle, innerRadius, innerRadius,
                                        angle + angle_between_points * 0.5f));
    }

    path.closeSubpath();
  }

  void createStrokeWithArrowheads(const QPainterPathStroker& stroke, QPainterPath& destPath,
                                  const QPainterPath& sourcePath,
                                  float arrowheadStartWidth, float arrowheadStartLength,
                                  float arrowheadEndWidth, float arrowheadEndLength) {
    // The line is stroked with flat ends; arrowheads and caps are added as sub-paths of their
    // own that turn the same way as the stroke, which fills as their union under the non-zero
    // rule (no QPainterPath unions: they cope badly with edges that lie on one another, as the
    // base of an arrowhead lies on the end of the line).
    QPainterPathStroker flat_stroke;
    flat_stroke.setWidth(stroke.width());
    flat_stroke.setJoinStyle(stroke.joinStyle());
    flat_stroke.setMiterLimit(stroke.miterLimit());
    flat_stroke.setCurveThreshold(stroke.curveThreshold());
    flat_stroke.setCapStyle(Qt::FlatCap);

    double width = stroke.width();
    QPainterPath result;

    for (Polyline& line : polylines(sourcePath)) {
      QPainterPath body;
      body.moveTo(line.points[0]);
      for (size_t i = 1; i < line.points.size(); ++i)
        body.lineTo(line.points[i]);

      if (line.closed) {
        body.closeSubpath();
        result.addPath(stroke.createStroke(body));
        continue;
      }

      std::vector<QPointF>& points = line.points;
      QPointF end_tip = shortenEnd(points, arrowheadEndLength);
      std::reverse(points.begin(), points.end());
      QPointF start_tip = shortenEnd(points, arrowheadStartLength);
      std::reverse(points.begin(), points.end());

      QPainterPath shortened;
      shortened.moveTo(points[0]);
      for (size_t i = 1; i < points.size(); ++i)
        shortened.lineTo(points[i]);
      QPainterPath outline = flat_stroke.createStroke(shortened);
      double area = signedArea(outline);
      result.addPath(outline);

      if (arrowheadStartWidth > 0.0f)
        addTurningLike(result, arrowhead(points[0], points[1], start_tip, arrowheadStartWidth), area);
      else
        addTurningLike(result, lineEnd(stroke.capStyle(), points[0], points[1], width), area);

      size_t last = points.size() - 1;
      if (arrowheadEndWidth > 0.0f)
        addTurningLike(result, arrowhead(points[last], points[last - 1], end_tip, arrowheadEndWidth), area);
      else
        addTurningLike(result, lineEnd(stroke.capStyle(), points[last], points[last - 1], width), area);
    }

    result.setFillRule(Qt::WindingFill);
    destPath = result;
  }

  QRectF getBounds(const QPainterPath& path) {
    return path.controlPointRect();
  }

  QTransform getTransformToScaleToFit(const QPainterPath& path, const QRectF& area,
                                      bool preserveProportions, Qt::Alignment justification) {
    QRectF bounds_rect = getBounds(path);
    float bounds_x = static_cast<float>(bounds_rect.x());
    float bounds_y = static_cast<float>(bounds_rect.y());
    float bounds_width = static_cast<float>(bounds_rect.width());
    float bounds_height = static_cast<float>(bounds_rect.height());
    float x = static_cast<float>(area.x());
    float y = static_cast<float>(area.y());
    float w = static_cast<float>(area.width());
    float h = static_cast<float>(area.height());

    if (preserveProportions) {
      if (w <= 0 || h <= 0 || bounds_width <= 0 || bounds_height <= 0)
        return QTransform();

      float new_width, new_height;
      float source_ratio = bounds_height / bounds_width;

      if (source_ratio > h / w) {
        new_width = h / source_ratio;
        new_height = h;
      }
      else {
        new_width = w;
        new_height = w * source_ratio;
      }

      float new_x_centre = x;
      float new_y_centre = y;

      if (justification.testFlag(Qt::AlignLeft))
        new_x_centre += new_width * 0.5f;
      else if (justification.testFlag(Qt::AlignRight))
        new_x_centre += w - new_width * 0.5f;
      else
        new_x_centre += w * 0.5f;

      if (justification.testFlag(Qt::AlignTop))
        new_y_centre += new_height * 0.5f;
      else if (justification.testFlag(Qt::AlignBottom))
        new_y_centre += h - new_height * 0.5f;
      else
        new_y_centre += h * 0.5f;

      float scale_x = new_width / bounds_width;
      float scale_y = new_height / bounds_height;
      float translate_x = bounds_width * -0.5f - bounds_x;
      float translate_y = bounds_height * -0.5f - bounds_y;
      return QTransform(scale_x, 0.0, 0.0, scale_y,
                        scale_x * translate_x + new_x_centre, scale_y * translate_y + new_y_centre);
    }

    float scale_x = w / bounds_width;
    float scale_y = h / bounds_height;
    return QTransform(scale_x, 0.0, 0.0, scale_y, scale_x * -bounds_x + x, scale_y * -bounds_y + y);
  }

  void addLonePoint(QPainterPath& path, const QPointF& point) {
    // (as addLineSegment's line of no length; the point as floats, as JUCE's Path keeps it)
    float x = static_cast<float>(point.x()), y = static_cast<float>(point.y());
    path.moveTo(x, y);
    path.lineTo(x + kZeroLengthSliver, y);
    path.lineTo(x, y);
    path.closeSubpath();
  }

} // namespace cowkit::juce
