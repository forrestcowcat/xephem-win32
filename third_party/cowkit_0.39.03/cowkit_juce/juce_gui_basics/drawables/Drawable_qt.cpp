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

#include <cowkit_juce/juce_gui_basics/drawables/Drawable_qt.h>
#include <cowkit_juce/juce_graphics/geometry/PathFunctions_qt.h>

#include <QByteArray>
#include <QChar>
#include <QList>
#include <QPainterPathStroker>
#include <QString>
#include <QStringList>
#include <QTransform>
#include <QXmlStreamReader>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace cowkit::juce {

  namespace {
    constexpr float kPi = 3.14159265358979323846f;
    constexpr double kTwoPiDouble = 6.28318530717958647692;
    constexpr double kHalfPiDouble = 1.57079632679489661923;
    constexpr int kMaxUseDepth = 32;   // a use that leads back to itself stops here
    constexpr double kLonePointSliver = 1e-6;

    // A shape's path, and the points of sub-paths that are only a move (an 'M' with nothing
    // drawn after it). JUCE keeps such a point, and it widens the outline's bounds (Vital's
    // logo marks its box this way); QPainterPath drops it, so it is kept here and added as a
    // sliver of zero area (as cowkit::juce::addLineSegment does for a line of no length).
    struct Shape {
      QPainterPath path;
      std::vector<QPointF> lone_points;
    };

    // The document, read into a tree first (a use may refer to any element in it).
    struct Element {
      QString tag;                                  // without a namespace prefix
      QList<QPair<QString, QString>> attributes;    // qualified names (xlink:href)
      std::vector<std::unique_ptr<Element>> children;

      bool hasAttribute(const QString& name) const {
        for (const auto& attribute : attributes) {
          if (attribute.first == name)
            return true;
        }
        return false;
      }

      QString attribute(const QString& name, const QString& default_value = QString()) const {
        for (const auto& attribute : attributes) {
          if (attribute.first == name)
            return attribute.second;
        }
        return default_value;
      }
    };

    std::unique_ptr<Element> readDocument(const QByteArray& data) {
      QXmlStreamReader reader(data);
      std::unique_ptr<Element> root;
      std::vector<Element*> open;

      while (!reader.atEnd()) {
        QXmlStreamReader::TokenType token = reader.readNext();
        if (token == QXmlStreamReader::StartElement) {
          auto element = std::make_unique<Element>();
          element->tag = reader.name().toString();
          for (const QXmlStreamAttribute& attribute : reader.attributes())
            element->attributes.append({ attribute.qualifiedName().toString(), attribute.value().toString() });

          Element* raw = element.get();
          if (open.empty()) {
            if (root)
              return nullptr;
            root = std::move(element);
          }
          else
            open.back()->children.push_back(std::move(element));
          open.push_back(raw);
        }
        else if (token == QXmlStreamReader::EndElement) {
          if (!open.empty())
            open.pop_back();
        }
      }

      if (reader.hasError())
        return nullptr;
      return root;
    }

    // An element and the elements it sits in (styles are looked up through them).
    struct XmlPath {
      const Element* xml;
      const XmlPath* parent;
    };

    bool isWhitespace(QChar c) { return c.isSpace(); }
    bool isDigit(QChar c) { return c >= QLatin1Char('0') && c <= QLatin1Char('9'); }
    bool isLetter(QChar c) { return c.isLetter(); }
    bool isStartOfNumber(QChar c) { return isDigit(c) || c == QLatin1Char('-') || c == QLatin1Char('+'); }
    bool isNone(const QString& s) { return s.compare(QLatin1String("none"), Qt::CaseInsensitive) == 0; }

    // A character of text at position, or 0 past its end.
    QChar at(const QString& text, qsizetype position) {
      return position >= 0 && position < text.size() ? text[position] : QChar();
    }

    // The number at the start of the text (after white space), as JUCE's String::getFloatValue
    // reads it; 0 when there is none, and when it is not a finite float.
    float parseSafeFloat(const QString& s) {
      qsizetype i = 0;
      while (i < s.size() && isWhitespace(s[i]))
        ++i;

      std::string number;
      if (at(s, i) == QLatin1Char('-'))
        number += '-';
      if (at(s, i) == QLatin1Char('-') || at(s, i) == QLatin1Char('+'))
        ++i;

      int digits = 0;
      while (isDigit(at(s, i))) {
        number += static_cast<char>(s[i++].unicode());
        ++digits;
      }
      if (at(s, i) == QLatin1Char('.')) {
        number += '.';
        ++i;
        while (isDigit(at(s, i))) {
          number += static_cast<char>(s[i++].unicode());
          ++digits;
        }
      }
      if (digits == 0)
        return 0.0f;

      if (at(s, i) == QLatin1Char('e') || at(s, i) == QLatin1Char('E')) {
        qsizetype exponent_start = i + 1;
        if (at(s, exponent_start) == QLatin1Char('-') || at(s, exponent_start) == QLatin1Char('+'))
          ++exponent_start;
        if (isDigit(at(s, exponent_start))) {
          number += 'e';
          if (at(s, i + 1) == QLatin1Char('-'))
            number += '-';
          i = exponent_start;
          while (isDigit(at(s, i)))
            number += static_cast<char>(s[i++].unicode());
        }
      }

      double value = 0.0;
      auto result = std::from_chars(number.data(), number.data() + number.size(), value);
      if (result.ec != std::errc())
        return 0.0f;

      // (the digits read here cannot make a NaN; too large for a float counts as no number)
      if (std::abs(value) > static_cast<double>(std::numeric_limits<float>::max()))
        return 0.0f;
      return static_cast<float>(value);
    }

    // Reads the next number (and its unit letters, if allowed) at position, skipping white
    // space and commas around it.
    bool parseNextNumber(const QString& text, qsizetype& position, QString& value, bool allow_units) {
      qsizetype s = position;
      while (isWhitespace(at(text, s)) || at(text, s) == QLatin1Char(','))
        ++s;

      qsizetype start = s;
      if (isStartOfNumber(at(text, s)))
        ++s;
      while (isDigit(at(text, s)))
        ++s;
      if (at(text, s) == QLatin1Char('.')) {
        ++s;
        while (isDigit(at(text, s)))
          ++s;
      }
      if ((at(text, s) == QLatin1Char('e') || at(text, s) == QLatin1Char('E')) &&
          isStartOfNumber(at(text, s + 1))) {
        s += 2;
        while (isDigit(at(text, s)))
          ++s;
      }
      if (allow_units) {
        while (isLetter(at(text, s)))
          ++s;
      }

      if (s == start) {
        position = s;
        return false;
      }

      value = text.mid(start, s - start);
      while (isWhitespace(at(text, s)) || at(text, s) == QLatin1Char(','))
        ++s;
      position = s;
      return true;
    }

    bool parseNextFlag(const QString& text, qsizetype& position, bool& value) {
      while (isWhitespace(at(text, position)) || at(text, position) == QLatin1Char(','))
        ++position;

      QChar c = at(text, position);
      if (c != QLatin1Char('0') && c != QLatin1Char('1'))
        return false;

      value = c != QLatin1Char('0');
      ++position;
      while (isWhitespace(at(text, position)) || at(text, position) == QLatin1Char(','))
        ++position;
      return true;
    }

    // A style value from an inline style list ("fill: red; stroke: none").
    QString attributeFromStyleList(const QString& list, const QString& name, const QString& default_value) {
      auto is_identifier = [](QChar c) { return c.isLetter() || c == QLatin1Char('-'); };
      qsizetype i = 0;
      for (;;) {
        i = list.indexOf(name, i);
        if (i < 0)
          break;

        if ((i == 0 || !is_identifier(list[i - 1])) && !is_identifier(at(list, i + name.size()))) {
          i = list.indexOf(QLatin1Char(':'), i);
          if (i < 0)
            break;

          qsizetype end = list.indexOf(QLatin1Char(';'), i);
          if (end < 0)
            end = list.size();
          return list.mid(i + 1, end - i - 1).trimmed();
        }
        ++i;
      }
      return default_value;
    }

    // Leaves of ", "-separated text, empty ones left out.
    QStringList tokens(const QString& text) {
      QStringList result;
      QString current;
      for (QChar c : text) {
        if (c == QLatin1Char(',') || c == QLatin1Char(' ')) {
          result.append(current);
          current.clear();
        }
        else
          current += c;
      }
      result.append(current);
      result.removeIf([](const QString& token) { return token.trimmed().isEmpty(); });
      return result;
    }

    // AffineTransform::rotation(angle, pivot) in float, as a QTransform.
    QTransform rotation(float angle, float pivot_x, float pivot_y) {
      float c = std::cos(angle);
      float s = std::sin(angle);
      return QTransform(c, s, -s, c, -c * pivot_x + s * pivot_y + pivot_x, -s * pivot_x + -c * pivot_y + pivot_y);
    }

    float degreesToRadians(float degrees) { return degrees * (kPi / 180.0f); }

    // The transform attribute: matrix, translate, scale, rotate, skewX, skewY, applied right to
    // left as SVG says.
    QTransform parseTransform(QString t) {
      QTransform result;
      while (!t.isEmpty()) {
        qsizetype open = t.indexOf(QLatin1Char('('));
        QString inside = open < 0 ? QString() : t.mid(open + 1);
        qsizetype close = inside.indexOf(QLatin1Char(')'));
        if (close >= 0)
          inside = inside.left(close);

        QStringList values = tokens(inside);
        float numbers[6];
        for (int i = 0; i < 6; ++i)
          numbers[i] = parseSafeFloat(i < values.size() ? values[i] : QString());

        QTransform transform;
        if (t.startsWith(QLatin1String("matrix"), Qt::CaseInsensitive))
          transform = QTransform(numbers[0], numbers[1], numbers[2], numbers[3], numbers[4], numbers[5]);
        else if (t.startsWith(QLatin1String("translate"), Qt::CaseInsensitive))
          transform = QTransform::fromTranslate(numbers[0], numbers[1]);
        else if (t.startsWith(QLatin1String("scale"), Qt::CaseInsensitive))
          transform = QTransform::fromScale(numbers[0], numbers[values.size() > 1 ? 1 : 0]);
        else if (t.startsWith(QLatin1String("rotate"), Qt::CaseInsensitive))
          transform = rotation(degreesToRadians(numbers[0]), numbers[1], numbers[2]);
        else if (t.startsWith(QLatin1String("skewX"), Qt::CaseInsensitive))
          transform = QTransform(1, 0, std::tan(degreesToRadians(numbers[0])), 1, 0, 0);
        else if (t.startsWith(QLatin1String("skewY"), Qt::CaseInsensitive))
          transform = QTransform(1, std::tan(degreesToRadians(numbers[0])), 0, 1, 0, 0);

        result = transform * result;
        qsizetype end = t.indexOf(QLatin1Char(')'));
        t = end < 0 ? QString() : t.mid(end + 1);
        qsizetype first = 0;
        while (first < t.size() && t[first].isSpace())
          ++first;
        t = t.mid(first);
      }
      return result;
    }

    // preserveAspectRatio, as placement flags.
    enum Placement {
      kXLeft = 1, kXRight = 2, kXMid = 4, kYTop = 8, kYBottom = 16, kYMid = 32,
      kStretchToFit = 64, kFillDestination = 128
    };

    int parsePlacementFlags(const QString& align) {
      if (align.isEmpty())
        return 0;
      if (isNone(align))
        return kStretchToFit;

      auto has = [&](const char* text) { return align.contains(QLatin1String(text), Qt::CaseInsensitive); };
      return (has("slice") ? kFillDestination : 0) |
             (has("xMin") ? kXLeft : (has("xMax") ? kXRight : kXMid)) |
             (has("yMin") ? kYTop : (has("yMax") ? kYBottom : kYMid));
    }

    // RectanglePlacement::getTransformToFit, in float.
    QTransform transformToFit(int flags, float source_x, float source_y, float source_width, float source_height,
                              float destination_width, float destination_height) {
      if (source_width <= 0 || source_height <= 0)
        return QTransform();

      float new_x = 0.0f;
      float new_y = 0.0f;
      float scale_x = destination_width / source_width;
      float scale_y = destination_height / source_height;

      if ((flags & kStretchToFit) == 0) {
        scale_x = (flags & kFillDestination) ? std::max(scale_x, scale_y) : std::min(scale_x, scale_y);
        scale_y = scale_x;

        if (flags & kXRight)
          new_x += destination_width - source_width * scale_x;
        else if ((flags & kXLeft) == 0)
          new_x += (destination_width - source_width * scale_x) / 2.0f;

        if (flags & kYBottom)
          new_y += destination_height - source_height * scale_x;
        else if ((flags & kYTop) == 0)
          new_y += (destination_height - source_height * scale_x) / 2.0f;
      }

      return QTransform(scale_x, 0, 0, scale_y, -source_x * scale_x + new_x, -source_y * scale_y + new_y);
    }

    // The SVG arc's end points as a centre, radii and angles (SVG's implementation notes).
    void endpointToCentreParameters(double x1, double y1, double x2, double y2, double angle,
                                    bool large_arc, bool sweep, double& rx, double& ry,
                                    double& centre_x, double& centre_y,
                                    double& start_angle, double& delta_angle) {
      const double mid_x = (x1 - x2) * 0.5;
      const double mid_y = (y1 - y2) * 0.5;
      const double cos_angle = std::cos(angle);
      const double sin_angle = std::sin(angle);
      const double xp = cos_angle * mid_x + sin_angle * mid_y;
      const double yp = cos_angle * mid_y - sin_angle * mid_x;
      const double xp2 = xp * xp;
      const double yp2 = yp * yp;
      double rx2 = rx * rx;
      double ry2 = ry * ry;

      const double s = (xp2 / rx2) + (yp2 / ry2);
      double c;
      if (s <= 1.0) {
        c = std::sqrt(std::max(0.0, ((rx2 * ry2) - (rx2 * yp2) - (ry2 * xp2)) / ((rx2 * yp2) + (ry2 * xp2))));
        if (large_arc == sweep)
          c = -c;
      }
      else {
        const double s2 = std::sqrt(s);
        rx *= s2;
        ry *= s2;
        c = 0;
      }

      const double cpx = ((rx * yp) / ry) * c;
      const double cpy = ((-ry * xp) / rx) * c;
      centre_x = ((x1 + x2) * 0.5) + (cos_angle * cpx) - (sin_angle * cpy);
      centre_y = ((y1 + y2) * 0.5) + (sin_angle * cpx) + (cos_angle * cpy);

      const double ux = (xp - cpx) / rx;
      const double uy = (yp - cpy) / ry;
      const double vx = (-xp - cpx) / rx;
      const double vy = (-yp - cpy) / ry;
      const double length = std::hypot(ux, uy);

      start_angle = std::acos(std::clamp(ux / length, -1.0, 1.0));
      if (uy < 0)
        start_angle = -start_angle;
      start_angle += kHalfPiDouble;

      delta_angle = std::acos(std::clamp(((ux * vx) + (uy * vy)) / (length * std::hypot(vx, vy)), -1.0, 1.0));
      if ((ux * vy) - (uy * vx) < 0)
        delta_angle = -delta_angle;

      if (sweep) {
        if (delta_angle < 0)
          delta_angle += kTwoPiDouble;
      }
      else {
        if (delta_angle > 0)
          delta_angle -= kTwoPiDouble;
      }
      delta_angle = std::fmod(delta_angle, kTwoPiDouble);
    }

    // The 8-bit alpha of a colour as SVG text gives it; default_alpha when it names no colour.
    const char* const kColourNames[] = {
      "black", "white", "blue", "grey", "green", "red", "yellow", "aliceblue", "antiquewhite",
      "aqua", "aquamarine", "azure", "beige", "bisque", "blanchedalmond", "blueviolet", "brown",
      "burlywood", "cadetblue", "chartreuse", "chocolate", "coral", "cornflowerblue", "cornsilk",
      "crimson", "cyan", "darkblue", "darkcyan", "darkgoldenrod", "darkgrey", "darkgreen",
      "darkkhaki", "darkmagenta", "darkolivegreen", "darkorange", "darkorchid", "darkred",
      "darksalmon", "darkseagreen", "darkslateblue", "darkslategrey", "darkturquoise", "darkviolet",
      "deeppink", "deepskyblue", "dimgrey", "dodgerblue", "firebrick", "floralwhite", "forestgreen",
      "fuchsia", "gainsboro", "ghostwhite", "gold", "goldenrod", "greenyellow", "honeydew",
      "hotpink", "indianred", "indigo", "ivory", "khaki", "lavender", "lavenderblush", "lawngreen",
      "lemonchiffon", "lightblue", "lightcoral", "lightcyan", "lightgoldenrodyellow", "lightgreen",
      "lightgrey", "lightpink", "lightsalmon", "lightseagreen", "lightskyblue", "lightslategrey",
      "lightsteelblue", "lightyellow", "lime", "limegreen", "linen", "magenta", "maroon",
      "mediumaquamarine", "mediumblue", "mediumorchid", "mediumpurple", "mediumseagreen",
      "mediumslateblue", "mediumspringgreen", "mediumturquoise", "mediumvioletred", "midnightblue",
      "mintcream", "mistyrose", "moccasin", "navajowhite", "navy", "oldlace", "olive", "olivedrab",
      "orange", "orangered", "orchid", "palegoldenrod", "palegreen", "paleturquoise",
      "palevioletred", "papayawhip", "peachpuff", "peru", "pink", "plum", "powderblue", "purple",
      "rebeccapurple", "rosybrown", "royalblue", "saddlebrown", "salmon", "sandybrown", "seagreen",
      "seashell", "sienna", "silver", "skyblue", "slateblue", "slategrey", "snow", "springgreen",
      "steelblue", "tan", "teal", "thistle", "tomato", "turquoise", "violet", "wheat", "whitesmoke",
      "yellowgreen"
    };

    int floatToAlpha(float alpha) {
      return alpha <= 0.0f ? 0 : (alpha >= 1.0f ? 255 : static_cast<int>(std::lrint(alpha * 255.0f)));
    }

    int hexDigitValue(QChar c) {
      ushort u = c.unicode();
      if (u >= '0' && u <= '9')
        return u - '0';
      if (u >= 'a' && u <= 'f')
        return u - 'a' + 10;
      if (u >= 'A' && u <= 'F')
        return u - 'A' + 10;
      return -1;
    }

    class SvgState {
      public:
        explicit SvgState(const Element* top_level, QPainterPath& outline) :
            top_level_({ top_level, nullptr }), outline_(&outline) { }

        void parseSvgElement(const XmlPath& xml) const {
          SvgState state(*this);
          if (xml.xml->hasAttribute(QStringLiteral("transform")))
            state.addTransform(xml);

          state.width_ = coordLength(xml.xml->attribute(QStringLiteral("width"), QString::number(state.width_)), view_box_width_);
          state.height_ = coordLength(xml.xml->attribute(QStringLiteral("height"), QString::number(state.height_)), view_box_height_);
          if (state.width_ <= 0)
            state.width_ = 100;
          if (state.height_ <= 0)
            state.height_ = 100;

          if (xml.xml->hasAttribute(QStringLiteral("viewBox"))) {
            QString view_box = xml.xml->attribute(QStringLiteral("viewBox"));
            qsizetype position = 0;
            float box_x, box_y, box_width, box_height;
            if (parseCoords(view_box, position, box_x, box_y, true) &&
                parseCoords(view_box, position, box_width, box_height, true) &&
                box_width > 0 && box_height > 0) {
              state.view_box_width_ = box_width;
              state.view_box_height_ = box_height;

              int flags = parsePlacementFlags(xml.xml->attribute(QStringLiteral("preserveAspectRatio")).trimmed());
              if (flags != 0) {
                state.transform_ = transformToFit(flags, box_x, box_y, box_width, box_height,
                                                  state.width_, state.height_) * state.transform_;
              }
            }
          }
          else {
            if (view_box_width_ == 0.0f)
              state.view_box_width_ = state.width_;
            if (view_box_height_ == 0.0f)
              state.view_box_height_ = state.height_;
          }

          state.parseSubElements(xml);
        }

      private:
        void addTransform(const XmlPath& xml) {
          transform_ = parseTransform(xml.xml->attribute(QStringLiteral("transform"))) * transform_;
        }

        void parseSubElements(const XmlPath& xml) const {
          for (const auto& child : xml.xml->children)
            parseSubElement({ child.get(), &xml });
        }

        void parseSubElement(const XmlPath& xml) const {
          {
            Shape shape;
            if (parsePathElement(xml, shape, 0)) {
              parseShape(xml, shape, true);
              return;
            }
          }

          const QString& tag = xml.xml->tag;
          if (tag == QLatin1String("g") || tag == QLatin1String("a"))
            parseGroupElement(xml, true);
          else if (tag == QLatin1String("svg"))
            parseSvgElement(xml);
          else if (tag == QLatin1String("switch")) {
            for (const auto& child : xml.xml->children) {
              if (child->tag == QLatin1String("g")) {
                parseGroupElement({ child.get(), &xml }, true);
                break;
              }
            }
          }
          // text, image (JUCE draws them; no outline here); style, defs: nothing to draw
        }

        void parseGroupElement(const XmlPath& xml, bool parse_transform) const {
          if (parse_transform && xml.xml->hasAttribute(QStringLiteral("transform"))) {
            SvgState state(*this);
            state.addTransform(xml);
            state.parseGroupElement(xml, false);
            return;
          }
          parseSubElements(xml);
        }

        bool parsePathElement(const XmlPath& xml, Shape& shape, int use_depth) const {
          QPainterPath& path = shape.path;
          const QString& tag = xml.xml->tag;
          if (tag == QLatin1String("path"))
            parsePathString(shape, xml.xml->attribute(QStringLiteral("d")));
          else if (tag == QLatin1String("rect"))
            parseRect(xml, path);
          else if (tag == QLatin1String("circle"))
            parseEllipse(path, coord(xml, "cx", view_box_width_), coord(xml, "cy", view_box_height_),
                         coord(xml, "r", view_box_width_), coord(xml, "r", view_box_width_));
          else if (tag == QLatin1String("ellipse"))
            parseEllipse(path, coord(xml, "cx", view_box_width_), coord(xml, "cy", view_box_height_),
                         coord(xml, "rx", view_box_width_), coord(xml, "ry", view_box_height_));
          else if (tag == QLatin1String("line")) {
            path.moveTo(coord(xml, "x1", view_box_width_), coord(xml, "y1", view_box_height_));
            path.lineTo(coord(xml, "x2", view_box_width_), coord(xml, "y2", view_box_height_));
          }
          else if (tag == QLatin1String("polyline"))
            parsePolygon(xml, true, path);
          else if (tag == QLatin1String("polygon"))
            parsePolygon(xml, false, path);
          else if (tag == QLatin1String("use"))
            return parseUsePath(xml, shape, use_depth);
          else
            return false;
          return true;
        }

        // An ellipse as JUCE's Path::addEllipse makes it (four curves, 0.55 of the radius).
        static void parseEllipse(QPainterPath& path, float centre_x, float centre_y, float radius_x, float radius_y) {
          float hw = radius_x * 2.0f * 0.5f;
          float hw55 = hw * 0.55f;
          float hh = radius_y * 2.0f * 0.5f;
          float hh55 = hh * 0.55f;
          float cx = (centre_x - radius_x) + hw;
          float cy = (centre_y - radius_y) + hh;
          path.moveTo(cx, cy - hh);
          path.cubicTo(cx + hw55, cy - hh, cx + hw, cy - hh55, cx + hw, cy);
          path.cubicTo(cx + hw, cy + hh55, cx + hw55, cy + hh, cx, cy + hh);
          path.cubicTo(cx - hw55, cy + hh, cx - hw, cy + hh55, cx - hw, cy);
          path.cubicTo(cx - hw, cy - hh55, cx - hw55, cy - hh, cx, cy - hh);
          path.closeSubpath();
        }

        void parseRect(const XmlPath& xml, QPainterPath& path) const {
          bool has_rx = xml.xml->hasAttribute(QStringLiteral("rx"));
          bool has_ry = xml.xml->hasAttribute(QStringLiteral("ry"));
          float x = coord(xml, "x", view_box_width_);
          float y = coord(xml, "y", view_box_height_);
          float w = coord(xml, "width", view_box_width_);
          float h = coord(xml, "height", view_box_height_);

          if (!has_rx && !has_ry) {
            float x1 = x, y1 = y, x2 = x + w, y2 = y + h;
            if (w < 0)
              std::swap(x1, x2);
            if (h < 0)
              std::swap(y1, y2);
            path.moveTo(x1, y2);
            path.lineTo(x1, y1);
            path.lineTo(x2, y1);
            path.lineTo(x2, y2);
            path.closeSubpath();
            return;
          }

          float rx = coord(xml, "rx", view_box_width_);
          float ry = coord(xml, "ry", view_box_height_);
          if (!has_rx)
            rx = ry;
          else if (!has_ry)
            ry = rx;

          // as JUCE's Path::addRoundedRectangle: curves 0.55 of the corner size
          float csx = std::min(rx, w * 0.5f);
          float csy = std::min(ry, h * 0.5f);
          float cs45x = csx * 0.45f;
          float cs45y = csy * 0.45f;
          float x2 = x + w;
          float y2 = y + h;
          path.moveTo(x, y + csy);
          path.cubicTo(x, y + cs45y, x + cs45x, y, x + csx, y);
          path.lineTo(x2 - csx, y);
          path.cubicTo(x2 - cs45x, y, x2, y + cs45y, x2, y + csy);
          path.lineTo(x2, y2 - csy);
          path.cubicTo(x2, y2 - cs45y, x2 - cs45x, y2, x2 - csx, y2);
          path.lineTo(x + csx, y2);
          path.cubicTo(x + cs45x, y2, x, y2 - cs45y, x, y2 - csy);
          path.closeSubpath();
        }

        void parsePolygon(const XmlPath& xml, bool is_polyline, QPainterPath& path) const {
          QString points = xml.xml->attribute(QStringLiteral("points"));
          qsizetype position = 0;
          float x, y;
          if (!parseCoords(points, position, x, y, true))
            return;

          float first_x = x, first_y = y, last_x = 0.0f, last_y = 0.0f;
          path.moveTo(x, y);
          while (parseCoords(points, position, x, y, true)) {
            last_x = x;
            last_y = y;
            path.lineTo(x, y);
          }
          if (!is_polyline || (first_x == last_x && first_y == last_y))
            path.closeSubpath();
        }

        bool parseUsePath(const XmlPath& xml, Shape& shape, int use_depth) const {
          QString link = xml.xml->attribute(QStringLiteral("xlink:href"));
          if (!link.startsWith(QLatin1Char('#')) || use_depth >= kMaxUseDepth)
            return false;

          QString id = link.mid(1);
          if (id.isEmpty())
            return false;

          bool result = false;
          findChildWithId(top_level_, id, [&](const XmlPath& found) {
            result = parsePathElement(found, shape, use_depth + 1);
          });
          return result;
        }

        // The first element (depth first, not a defs) with this id; true when one was found.
        template <typename Operation>
        static bool findChildWithId(const XmlPath& xml, const QString& id, Operation operation) {
          for (const auto& child : xml.xml->children) {
            XmlPath child_path = { child.get(), &xml };
            if (child->attribute(QStringLiteral("id")) == id && child->hasAttribute(QStringLiteral("id")) &&
                child->tag != QLatin1String("defs")) {
              operation(child_path);
              return true;
            }
            if (findChildWithId(child_path, id, operation))
              return true;
          }
          return false;
        }

        void parseShape(const XmlPath& xml, Shape& shape, bool parse_transform) const {
          if (parse_transform && xml.xml->hasAttribute(QStringLiteral("transform"))) {
            SvgState state(*this);
            state.addTransform(xml);
            state.parseShape(xml, shape, false);
            return;
          }

          QPainterPath path = transform_.map(shape.path);

          QString stroke = styleAttribute(xml, QStringLiteral("stroke"));
          if (!stroke.isEmpty() && !isNone(stroke)) {
            float width = strokeWidth(styleAttribute(xml, QStringLiteral("stroke-width"), QStringLiteral("1")));
            if (width > 0.0f && strokeIsVisible(xml)) {
              QPainterPathStroker stroker;
              stroker.setWidth(width);
              QString join = styleAttribute(xml, QStringLiteral("stroke-linejoin"));
              if (join.compare(QLatin1String("round"), Qt::CaseInsensitive) == 0)
                stroker.setJoinStyle(Qt::RoundJoin);
              else if (join.compare(QLatin1String("bevel"), Qt::CaseInsensitive) == 0)
                stroker.setJoinStyle(Qt::BevelJoin);
              else {
                // JUCE's mitre: up to 3 widths beyond the end of the edge, else bevelled
                stroker.setJoinStyle(Qt::SvgMiterJoin);
                stroker.setMiterLimit(std::sqrt(9.25));
              }
              QString cap = styleAttribute(xml, QStringLiteral("stroke-linecap"));
              if (cap.compare(QLatin1String("round"), Qt::CaseInsensitive) == 0)
                stroker.setCapStyle(Qt::RoundCap);
              else if (cap.compare(QLatin1String("square"), Qt::CaseInsensitive) == 0)
                stroker.setCapStyle(Qt::SquareCap);
              else
                stroker.setCapStyle(Qt::FlatCap);
              outline_->addPath(stroker.createStroke(path));   // a stroke leaves lone points out
              return;
            }
          }

          outline_->addPath(path);
          for (const QPointF& point : shape.lone_points) {
            QPointF p = transform_.map(point);
            outline_->moveTo(p);
            outline_->lineTo(p.x() + kLonePointSliver, p.y());
            outline_->lineTo(p);
            outline_->closeSubpath();
          }
        }

        // Whether the stroke's colour, times its opacities, is not fully transparent.
        bool strokeIsVisible(const XmlPath& xml) const {
          float opacity = 1.0f;
          QString overall = styleAttribute(xml, QStringLiteral("opacity"));
          if (!overall.isEmpty())
            opacity = std::clamp(parseSafeFloat(overall), 0.0f, 1.0f);
          QString stroke_opacity = styleAttribute(xml, QStringLiteral("stroke-opacity"));
          if (!stroke_opacity.isEmpty())
            opacity *= std::clamp(parseSafeFloat(stroke_opacity), 0.0f, 1.0f);

          QString fill = styleAttribute(xml, QStringLiteral("stroke"));
          if (fill.startsWith(QLatin1String("url"), Qt::CaseInsensitive)) {
            qsizetype hash = fill.indexOf(QLatin1Char('#'));
            QString id = hash < 0 ? QString() : fill.mid(hash + 1);
            qsizetype close = id.lastIndexOf(QLatin1Char(')'));
            if (close >= 0)
              id = id.left(close);
            id = id.trimmed();
            bool gradient = false;
            if (!id.isEmpty()) {
              findChildWithId(top_level_, id, [&](const XmlPath& found) {
                gradient = found.xml->tag == QLatin1String("linearGradient") ||
                           found.xml->tag == QLatin1String("radialGradient");
              });
            }
            if (gradient)
              return true;
          }
          if (isNone(fill))
            return false;

          int alpha = colourAlpha(xml, QStringLiteral("stroke"), 0);
          return std::lrint(opacity * static_cast<float>(alpha)) > 0;
        }

        int colourAlpha(const XmlPath& xml, const QString& name, int default_alpha) const {
          QString text = styleAttribute(xml, name);

          if (text.startsWith(QLatin1Char('#'))) {
            int hex[8] = { 0, 0, 0, 0, 0, 0, 15, 15 };
            int num_chars = 0;
            while (num_chars < 8) {
              int value = hexDigitValue(at(text, num_chars + 1));
              if (value < 0)
                break;
              hex[num_chars++] = value;
            }
            if (num_chars <= 3)
              return 255;
            return (hex[6] << 4) + hex[7];
          }

          if (text.startsWith(QLatin1String("rgb")) || text.startsWith(QLatin1String("hsl"))) {
            qsizetype open = text.indexOf(QLatin1Char('('));
            qsizetype close = open < 0 ? -1 : text.indexOf(QLatin1Char(')'), open);
            QStringList values;
            if (open >= 3 && close > open) {
              for (const QString& value : text.mid(open + 1, close - open - 1).split(QLatin1Char(','))) {
                if (!value.trimmed().isEmpty())
                  values.append(value.trimmed());
              }
            }
            float alpha = 1.0f;
            if ((text.startsWith(QLatin1String("rgba")) || text.startsWith(QLatin1String("hsla"))) && values.size() == 4)
              alpha = parseSafeFloat(values[3]);
            return floatToAlpha(alpha);
          }

          if (text == QLatin1String("inherit")) {
            for (const XmlPath* p = xml.parent; p != nullptr; p = p->parent) {
              if (!styleAttribute(*p, name).isEmpty())
                return colourAlpha(*p, name, default_alpha);
            }
          }

          QString colour_name = text.trimmed().toLower();
          for (const char* known : kColourNames) {
            if (colour_name == QLatin1String(known))
              return 255;
          }
          return default_alpha;
        }

        // An attribute or style value, looked up through the enclosing elements.
        QString styleAttribute(const XmlPath& xml, const QString& name, const QString& default_value = QString()) const {
          if (xml.xml->hasAttribute(name))
            return xml.xml->attribute(name, default_value);

          QString style = xml.xml->attribute(QStringLiteral("style"));
          if (!style.isEmpty()) {
            QString value = attributeFromStyleList(style, name, QString());
            if (!value.isEmpty())
              return value;
          }

          if (xml.parent != nullptr)
            return styleAttribute(*xml.parent, name, default_value);
          return default_value;
        }

        float strokeWidth(const QString& stroke_width) const {
          float transform_scale = std::sqrt(std::abs(static_cast<float>(transform_.determinant())));
          return transform_scale * coordLength(stroke_width, view_box_width_);
        }

        // A length with its unit (in, mm, cm, pc, %), in the document's units.
        static float coordLength(const QString& s, float size_for_proportions) {
          float n = parseSafeFloat(s);
          qsizetype length = s.size();
          if (length > 2) {
            constexpr float kDpi = 96.0f;
            QChar n1 = s[length - 2];
            QChar n2 = s[length - 1];
            if (n1 == QLatin1Char('i') && n2 == QLatin1Char('n'))
              n *= kDpi;
            else if (n1 == QLatin1Char('m') && n2 == QLatin1Char('m'))
              n *= kDpi / 25.4f;
            else if (n1 == QLatin1Char('c') && n2 == QLatin1Char('m'))
              n *= kDpi / 2.54f;
            else if (n1 == QLatin1Char('p') && n2 == QLatin1Char('c'))
              n *= 15.0f;
            else if (n2 == QLatin1Char('%'))
              n *= 0.01f * size_for_proportions;
          }
          return n;
        }

        float coord(const XmlPath& xml, const char* name, float size_for_proportions) const {
          return coordLength(xml.xml->attribute(QLatin1String(name)), size_for_proportions);
        }

        bool parseCoord(const QString& text, qsizetype& position, float& value, bool allow_units, bool is_x) const {
          QString number;
          if (!parseNextNumber(text, position, number, allow_units)) {
            value = 0;
            return false;
          }
          value = coordLength(number, is_x ? view_box_width_ : view_box_height_);
          return true;
        }

        bool parseCoords(const QString& text, qsizetype& position, float& x, float& y, bool allow_units) const {
          return parseCoord(text, position, x, allow_units, true) && parseCoord(text, position, y, allow_units, false);
        }

        bool parseCoordsOrSkip(const QString& text, qsizetype& position, float& x, float& y, bool allow_units) const {
          if (parseCoords(text, position, x, y, allow_units))
            return true;
          if (position < text.size())
            ++position;
          return false;
        }

        // The d attribute of a path: M L H V C S Q T A Z, absolute and relative.
        void parsePathString(Shape& shape, const QString& d) const {
          QPainterPath& path = shape.path;
          struct P { float x = 0.0f, y = 0.0f; };
          P subpath_start, last, last2, p1, p2, p3;
          P current;   // where the path is now (JUCE's getCurrentPosition)
          bool move_only = false;   // the current sub-path is a move and nothing more yet
          auto keep_lone_point = [&]() {
            if (move_only)
              shape.lone_points.push_back(QPointF(subpath_start.x, subpath_start.y));
            move_only = false;
          };
          QChar current_command, previous_command;
          bool is_relative = true;
          static const QString kCommands = QStringLiteral("MmLlHhVvCcSsQqTtAaZz");

          auto line_to = [&](float x, float y) { path.lineTo(x, y); current = { x, y }; move_only = false; };

          qsizetype position = 0;
          while (isWhitespace(at(d, position)))
            ++position;

          while (position < d.size()) {
            if (kCommands.contains(d[position])) {
              current_command = d[position++];
              is_relative = current_command.unicode() >= 'a';
            }

            bool carry_on = true;
            switch (current_command.unicode()) {
              case 'M': case 'm': case 'L': case 'l':
                if (parseCoordsOrSkip(d, position, p1.x, p1.y, false)) {
                  if (is_relative) {
                    p1.x += last.x;
                    p1.y += last.y;
                  }
                  if (current_command == QLatin1Char('M') || current_command == QLatin1Char('m')) {
                    keep_lone_point();
                    move_only = true;
                    subpath_start = p1;
                    path.moveTo(p1.x, p1.y);
                    current = p1;
                    current_command = QLatin1Char('l');
                  }
                  else
                    line_to(p1.x, p1.y);
                  last2 = last = p1;
                }
                break;

              case 'H': case 'h':
                if (parseCoord(d, position, p1.x, false, true)) {
                  if (is_relative)
                    p1.x += last.x;
                  line_to(p1.x, last.y);
                  last2.x = last.x;
                  last.x = p1.x;
                }
                else
                  ++position;
                break;

              case 'V': case 'v':
                if (parseCoord(d, position, p1.y, false, false)) {
                  if (is_relative)
                    p1.y += last.y;
                  line_to(last.x, p1.y);
                  last2.y = last.y;
                  last.y = p1.y;
                }
                else
                  ++position;
                break;

              case 'C': case 'c':
                if (parseCoordsOrSkip(d, position, p1.x, p1.y, false) &&
                    parseCoordsOrSkip(d, position, p2.x, p2.y, false) &&
                    parseCoordsOrSkip(d, position, p3.x, p3.y, false)) {
                  if (is_relative) {
                    p1.x += last.x; p1.y += last.y;
                    p2.x += last.x; p2.y += last.y;
                    p3.x += last.x; p3.y += last.y;
                  }
                  path.cubicTo(p1.x, p1.y, p2.x, p2.y, p3.x, p3.y);
                  current = p3;
                  move_only = false;
                  last2 = p2;
                  last = p3;
                }
                break;

              case 'S': case 's':
                if (parseCoordsOrSkip(d, position, p1.x, p1.y, false) &&
                    parseCoordsOrSkip(d, position, p3.x, p3.y, false)) {
                  if (is_relative) {
                    p1.x += last.x; p1.y += last.y;
                    p3.x += last.x; p3.y += last.y;
                  }
                  p2 = last;
                  if (QStringLiteral("CcSs").contains(previous_command)) {
                    p2.x += last.x - last2.x;
                    p2.y += last.y - last2.y;
                  }
                  path.cubicTo(p2.x, p2.y, p1.x, p1.y, p3.x, p3.y);
                  current = p3;
                  move_only = false;
                  last2 = p1;
                  last = p3;
                }
                break;

              case 'Q': case 'q':
                if (parseCoordsOrSkip(d, position, p1.x, p1.y, false) &&
                    parseCoordsOrSkip(d, position, p2.x, p2.y, false)) {
                  if (is_relative) {
                    p1.x += last.x; p1.y += last.y;
                    p2.x += last.x; p2.y += last.y;
                  }
                  path.quadTo(p1.x, p1.y, p2.x, p2.y);
                  current = p2;
                  move_only = false;
                  last2 = p1;
                  last = p2;
                }
                break;

              case 'T': case 't':
                if (parseCoordsOrSkip(d, position, p1.x, p1.y, false)) {
                  if (is_relative) {
                    p1.x += last.x; p1.y += last.y;
                  }
                  p2 = last;
                  if (QStringLiteral("QqTt").contains(previous_command)) {
                    p2.x += last.x - last2.x;
                    p2.y += last.y - last2.y;
                  }
                  path.quadTo(p2.x, p2.y, p1.x, p1.y);
                  current = p1;
                  move_only = false;
                  last2 = p2;
                  last = p1;
                }
                break;

              case 'A': case 'a':
                if (parseCoordsOrSkip(d, position, p1.x, p1.y, false)) {
                  QString number;
                  bool flag = false;
                  if (parseNextNumber(d, position, number, false)) {
                    float angle = degreesToRadians(parseSafeFloat(number));
                    if (parseNextFlag(d, position, flag)) {
                      bool large_arc = flag;
                      if (parseNextFlag(d, position, flag)) {
                        bool sweep = flag;
                        if (parseCoordsOrSkip(d, position, p2.x, p2.y, false)) {
                          if (is_relative) {
                            p2.x += last.x;
                            p2.y += last.y;
                          }
                          if (last.x != p2.x || last.y != p2.y) {
                            double centre_x, centre_y, start_angle, delta_angle;
                            double rx = p1.x, ry = p1.y;
                            endpointToCentreParameters(last.x, last.y, p2.x, p2.y, angle, large_arc, sweep,
                                                       rx, ry, centre_x, centre_y, start_angle, delta_angle);
                            addCentredArc(path, static_cast<float>(centre_x), static_cast<float>(centre_y),
                                          static_cast<float>(rx), static_cast<float>(ry), angle,
                                          static_cast<float>(start_angle),
                                          static_cast<float>(start_angle + delta_angle), false);
                            line_to(p2.x, p2.y);
                          }
                          last2 = last;
                          last = p2;
                        }
                      }
                    }
                  }
                }
                break;

              case 'Z': case 'z':
                keep_lone_point();
                path.closeSubpath();
                current = subpath_start;
                last = last2 = subpath_start;
                while (isWhitespace(at(d, position)))
                  ++position;
                current_command = QLatin1Char('M');
                break;

              default:
                carry_on = false;
                break;
            }

            if (!carry_on)
              break;
            previous_command = current_command;
          }

          keep_lone_point();

          // paths that end where they started are often left without a 'z'
          if (current.x == subpath_start.x && current.y == subpath_start.y)
            path.closeSubpath();
        }

        XmlPath top_level_;
        QPainterPath* outline_;
        float width_ = 512.0f;
        float height_ = 512.0f;
        float view_box_width_ = 0.0f;
        float view_box_height_ = 0.0f;
        QTransform transform_;
    };
  } // namespace

  std::unique_ptr<Drawable> Drawable::createFromImageData(const void* data, size_t numBytes) {
    if (data == nullptr || numBytes == 0)
      return nullptr;

    std::unique_ptr<Element> root = readDocument(QByteArray(static_cast<const char*>(data),
                                                            static_cast<qsizetype>(numBytes)));
    if (!root || root->tag != QLatin1String("svg"))
      return nullptr;

    std::unique_ptr<Drawable> drawable(new Drawable());
    drawable->outline_.setFillRule(Qt::WindingFill);
    SvgState state(root.get(), drawable->outline_);
    state.parseSvgElement({ root.get(), nullptr });
    return drawable;
  }

} // namespace cowkit::juce
