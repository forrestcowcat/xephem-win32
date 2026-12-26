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

#include "cowkit_juce/juce_graphics/fonts/GlyphArrangement_qt.h"

#include <QBrush>
#include <QColor>
#include <QGlyphRun>
#include <QHash>
#include <QImage>
#include <QPainter>
#include <QPointF>
#include <QPainterPath>
#include <QTransform>
#include <QTextLayout>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

namespace cowkit::juce {

  namespace {
    constexpr float kDefaultMinimumHorizontalScale = 0.7f;
    constexpr float kPointsPerPixel = 0.75f;   // 72 / 96

    // The unhinted raw font for a QFont at its em size, kept: making one is slow.
    QRawFont rawFontFor(const QFont& font) {
      // (0.37.4: by the QFont itself; QFont::key() writes the whole font out as text for every line drawn)
      static QHash<std::pair<QFont, float>, QRawFont> cache;
      float em = getPointHeight(font);
      std::pair<QFont, float> key(font, em);
      auto found = cache.constFind(key);
      if (found != cache.constEnd())
        return found.value();

      QFont unhinted(font);
      unhinted.setHintingPreference(QFont::PreferNoHinting);
      QRawFont raw = QRawFont::fromFont(unhinted);
      raw.setPixelSize(em);
      if (cache.size() > 256)
        cache.clear();
      cache.insert(key, raw);
      return raw;
    }

    // The same face at one pixel per font unit: Qt gives sizes in 1/64 pixel steps, so measuring
    // there and scaling down keeps the font's exact design values (JUCE scales the font units).
    // Kept like rawFontFor (0.37.3): on Windows each setPixelSize makes a new DirectWrite font
    // engine (a factory, the display devices, the kerning pairs), tens to hundreds of ms.
    QRawFont designFont(const QRawFont& raw) {
      static QHash<QRawFont, QRawFont> cache;
      auto found = cache.constFind(raw);
      if (found != cache.constEnd())
        return found.value();

      QRawFont design(raw);
      design.setPixelSize(raw.unitsPerEm());
      if (cache.size() > 256)
        cache.clear();
      cache.insert(raw, design);
      return design;
    }

    float designScale(const QRawFont& raw) {
      return static_cast<float>(raw.pixelSize() / raw.unitsPerEm());
    }

    // (0.37.4) Typeface::HintingParams: JUCE draws a glyph as its outline, and at heights between 3 and 25
    // pixels first stretches it up or down a little so that the tops of the capitals, the tops of the small
    // letters and the baseline fall on whole pixels -- what keeps small text sharp (the bar of a T is one full
    // line, not two faint ones). y is in heights of the font (ascent + descent), down, 0 the baseline.
    // JUCE does this with Windows' fonts only (its Linux typeface, a CustomTypeface, and macOS's do not).
#if defined(Q_OS_WIN)
    bool vertical_hinting = true;
#else
    bool vertical_hinting = false;
#endif

    class VerticalHinting {
      public:
        explicit VerticalHinting(const QRawFont& design) {
          qreal height = design.ascent() + design.descent();
          top_ = averageY(design, height, QStringLiteral("BDEFPRTZOQ"), true);
          middle_ = averageY(design, height, QStringLiteral("acegmnopqrsuvwxy"), true);
          bottom_ = averageY(design, height, QStringLiteral("BDELZOC"), false);
        }

        // path: the outline at one font unit per pixel, y down; height the font's in the same units
        QPainterPath apply(const QPainterPath& path, qreal height, float font_size) const {
          if (!vertical_hinting || !(font_size > 3.0f && font_size < 25.0f) || bottom_ < top_ + 3.0f / font_size)
            return path;

          float new_top = std::floor(font_size * top_ + 0.5f) / font_size;
          float new_bottom = std::floor(font_size * bottom_ + 0.5f) / font_size;
          // (JUCE: "slightly biased so that lower-case letters are more likely to become taller than shorter")
          float new_middle = std::floor(font_size * middle_ + 0.3f) / font_size;
          float upper_scale = std::clamp((new_middle - new_top) / (middle_ - top_), 0.9f, 1.1f);
          float lower_scale = std::clamp((new_bottom - new_middle) / (bottom_ - middle_), 0.9f, 1.1f);
          float upper_offset = new_middle - middle_ * upper_scale;
          float lower_offset = new_bottom - bottom_ * lower_scale;

          QPainterPath result(path);
          for (int i = 0; i < path.elementCount(); ++i) {
            QPainterPath::Element element = path.elementAt(i);
            float y = static_cast<float>(element.y / height);
            y = y < middle_ ? y * upper_scale + upper_offset : y * lower_scale + lower_offset;
            result.setElementPositionAt(i, element.x, static_cast<qreal>(y) * height);
          }
          return result;
        }

      private:
        // (the average of the letters' tops or bottoms, those far from the median left out)
        static float averageY(const QRawFont& design, qreal height, const QString& characters, bool get_top) {
          std::vector<float> values;
          for (quint32 glyph : design.glyphIndexesForString(characters)) {
            QPainterPath path = design.pathForGlyph(glyph);
            if (path.isEmpty())
              continue;
            QRectF bounds = path.controlPointRect();
            values.push_back(static_cast<float>((get_top ? bounds.top() : bounds.bottom()) / height));
          }
          if (values.empty())
            return 0.0f;
          std::sort(values.begin(), values.end());
          float median = values[values.size() / 2];
          float total = 0.0f;
          int count = 0;
          for (float y : values) {
            if (std::abs(median - y) < 0.05f) {
              total += y;
              ++count;
            }
          }
          return count < 4 ? 0.0f : total / static_cast<float>(count);
        }

        float top_ = 0.0f, middle_ = 0.0f, bottom_ = 0.0f;
    };

    struct RawFontHash {
      std::size_t operator()(const QRawFont& raw) const { return static_cast<std::size_t>(qHash(raw)); }
    };

    struct GlyphKey {
      QRawFont raw;
      quint32 glyph;
      float font_size, width_scale;
      int column;
      QRgb colour;
      bool hinted;
      bool operator==(const GlyphKey& other) const {
        return glyph == other.glyph && column == other.column && colour == other.colour &&
               hinted == other.hinted &&
               std::equal_to<float>()(font_size, other.font_size) &&
               std::equal_to<float>()(width_scale, other.width_scale) && raw == other.raw;
      }
    };
    struct GlyphKeyHash {
      std::size_t operator()(const GlyphKey& key) const {
        return static_cast<std::size_t>(qHashMulti(0, qHash(key.raw), key.glyph, key.font_size, key.width_scale,
                                                   key.column, key.colour, key.hinted));
      }
    };
    constexpr std::size_t kMaxGlyphsKept = 4096;

    // A glyph's outline, hinted as above, at a height in pixels; the origin on the baseline. Kept (JUCE keeps
    // its glyphs too, GlyphCache). Empty for a glyph without an outline (a space, a colour emoji).
    QPainterPath glyphOutline(const QRawFont& raw, quint32 glyph, float font_size, float width_scale) {
      static std::unordered_map<GlyphKey, QPainterPath, GlyphKeyHash> cache;
      static std::unordered_map<QRawFont, VerticalHinting, RawFontHash> hinting_cache;

      GlyphKey key{ raw, glyph, font_size, width_scale, 0, 0, vertical_hinting };
      auto found = cache.find(key);
      if (found != cache.end())
        return found->second;

      QRawFont design = designFont(raw);
      qreal height = design.ascent() + design.descent();
      QPainterPath path = design.pathForGlyph(glyph);
      if (!path.isEmpty() && height > 0.0) {
        auto hinting = hinting_cache.find(design);
        if (hinting == hinting_cache.end()) {
          if (hinting_cache.size() > 64)
            hinting_cache.clear();
          hinting = hinting_cache.emplace(design, VerticalHinting(design)).first;
        }
        qreal scale = static_cast<qreal>(font_size) / height;
        path = QTransform::fromScale(scale * static_cast<qreal>(width_scale), scale)
                 .map(hinting->second.apply(path, height, font_size));
        path.setFillRule(Qt::WindingFill);
      }
      if (cache.size() > kMaxGlyphsKept)
        cache.clear();
      cache.emplace(key, path);
      return path;
    }

    // The outline drawn kGlyphColumns times as wide: how much of each column's height is covered.
    constexpr int kGlyphColumns = 16;

    struct GlyphColumns {
      std::vector<uchar> covered;   // height rows of width * kGlyphColumns
      int left = 0, top = 0;        // the top left corner in pixels, from the baseline's start
      int width = 0, height = 0;    // in pixels; 0: nothing to draw
    };

    // Kept: the same letter at another part of a pixel, or in another colour, comes from the same columns.
    std::shared_ptr<const GlyphColumns> glyphColumns(const GlyphKey& glyph_key, const QPainterPath& outline) {
      static std::unordered_map<GlyphKey, std::shared_ptr<const GlyphColumns>, GlyphKeyHash> cache;
      GlyphKey key(glyph_key);
      key.column = 0;
      key.colour = 0;
      auto found = cache.find(key);
      if (found != cache.end())
        return found->second;

      auto columns = std::make_shared<GlyphColumns>();
      QRectF bounds = outline.boundingRect();
      columns->left = static_cast<int>(std::floor(bounds.left()));
      columns->top = static_cast<int>(std::floor(bounds.top()));
      columns->width = static_cast<int>(std::ceil(bounds.right())) - columns->left;
      columns->height = static_cast<int>(std::ceil(bounds.bottom())) - columns->top;
      if (columns->width > 0 && columns->height > 0) {
        // (one image for all, made larger when it must be: a new one for each letter takes longer than the letter)
        static QImage image;
        int across = columns->width * kGlyphColumns;
        if (image.width() < across || image.height() < columns->height)
          image = QImage(std::max(across, image.width()), std::max(columns->height, image.height()),
                         QImage::Format_Alpha8);
        image.fill(0);
        {
          QPainter painter(&image);
          painter.setRenderHint(QPainter::Antialiasing);
          painter.translate(-columns->left * kGlyphColumns, -columns->top);
          painter.scale(kGlyphColumns, 1.0);
          painter.fillPath(outline, Qt::black);
        }
        columns->covered.reserve(static_cast<std::size_t>(across) * static_cast<std::size_t>(columns->height));
        for (int row = 0; row < columns->height; ++row) {
          const uchar* line = image.constScanLine(row);
          columns->covered.insert(columns->covered.end(), line, line + across);
        }
      }
      if (cache.size() > kMaxGlyphsKept)
        cache.clear();
      cache.emplace(key, columns);
      return columns;
    }

    // The outline filled with a colour, starting column / kGlyphColumns of a pixel to the right. JUCE makes
    // text lighter than mid grey stronger: how much of a pixel's height is covered counts up to 1.8 times
    // (white), at most all of it; how much of its width is covered stays. So each column is made stronger, and
    // the columns of a pixel are averaged.
    struct GlyphPicture {
      QImage image;
      QPoint origin;   // its top left corner, from the baseline's start
    };

    GlyphPicture glyphPicture(const QRawFont& raw, quint32 glyph, float font_size, float width_scale,
                              const QPainterPath& outline, int column, const QColor& colour) {
      static std::unordered_map<GlyphKey, GlyphPicture, GlyphKeyHash> cache;
      GlyphKey key{ raw, glyph, font_size, width_scale, column, colour.rgba(), vertical_hinting };
      auto found = cache.find(key);
      if (found != cache.end())
        return found->second;

      std::shared_ptr<const GlyphColumns> columns = glyphColumns(key, outline);
      GlyphPicture picture;
      if (columns->width > 0 && columns->height > 0) {
        // (JUCE's Colour::getBrightness: the largest of red, green and blue)
        int brightness = std::max({ colour.red(), colour.green(), colour.blue() });
        float strength = std::max(1.0f, 1.0f + 1.6f * (static_cast<float>(brightness) / 255.0f - 0.5f));
        std::array<int, 256> stronger;   // (in 1/256 of a full column)
        for (std::size_t i = 0; i < stronger.size(); ++i)
          stronger[i] = static_cast<int>(std::lround(std::min(255.0f, strength * static_cast<float>(i)) * 256.0f));

        int width = columns->width + (column > 0 ? 1 : 0);
        int across = columns->width * kGlyphColumns;
        picture.image = QImage(width, columns->height, QImage::Format_ARGB32_Premultiplied);
        picture.origin = QPoint(columns->left, columns->top);
        for (int row = 0; row < columns->height; ++row) {
          const uchar* from = columns->covered.data() + static_cast<std::ptrdiff_t>(row) * across;
          QRgb* to = reinterpret_cast<QRgb*>(picture.image.scanLine(row));
          for (int x = 0; x < width; ++x) {
            int first = std::max(0, x * kGlyphColumns - column);
            int last = std::min(across, (x + 1) * kGlyphColumns - column);
            int covered = 0;
            for (int i = first; i < last; ++i)
              covered += stronger[from[i]];
            int alpha = (covered / kGlyphColumns * colour.alpha() / 255 + 128) / 256;
            to[x] = qPremultiply(qRgba(colour.red(), colour.green(), colour.blue(), alpha));
          }
        }
      }
      if (cache.size() > kMaxGlyphsKept)
        cache.clear();
      cache.emplace(key, picture);
      return picture;
    }

    // The glyph for a character the font lacks: the one Qt's font fallback picks for it.
    // (kept too, 0.37.3: the same character in the same font gives the same fallback)
    bool fallbackGlyph(const QFont& font, char32_t character, QRawFont& raw, quint32& glyph) {
      struct Fallback {
        bool found = false;
        QRawFont raw;
        quint32 glyph = 0;
      };
      static QHash<QString, Fallback> cache;
      QString key = font.key() + QLatin1Char('|') + QString::number(static_cast<double>(getPointHeight(font))) +
                    QLatin1Char('|') + QString::number(static_cast<quint32>(character));
      auto found = cache.constFind(key);
      if (found == cache.constEnd()) {
        Fallback fallback;
        QTextLayout layout(QString::fromUcs4(&character, 1), font);
        layout.beginLayout();
        layout.createLine();
        layout.endLayout();
        const QList<QGlyphRun> runs = layout.glyphRuns();
        if (!runs.isEmpty() && !runs.first().glyphIndexes().isEmpty()) {
          fallback.found = true;
          fallback.raw = runs.first().rawFont();
          fallback.raw.setPixelSize(getPointHeight(font));
          fallback.glyph = runs.first().glyphIndexes().first();
        }
        if (cache.size() > 1024)
          cache.clear();
        found = cache.insert(key, fallback);
      }
      if (!found->found)
        return false;
      raw = found->raw;
      glyph = found->glyph;
      return true;
    }

    // Font::getGlyphPositions: a glyph per character, and the x of each glyph's start with one
    // more entry for the end of the text.
    struct GlyphPositions {
      QList<char32_t> characters;
      QList<QRawFont> fonts;
      QList<quint32> glyphs;
      QList<float> x;
    };

    GlyphPositions getGlyphPositions(const QFont& font, const QString& text) {
      GlyphPositions result;
      QRawFont raw = rawFontFor(font);
      // (toUcs4 gives QList<uint> before Qt 6.? and QList<char32_t> after.)
      for (auto code_point : text.toUcs4())
        result.characters.append(static_cast<char32_t>(code_point));
      qsizetype count = result.characters.size();
      result.fonts.reserve(count);
      result.glyphs.reserve(count);

      for (char32_t character : result.characters) {
        QRawFont glyph_font = raw;
        quint32 glyph = 0;
        QString one = QString::fromUcs4(&character, 1);
        QList<quint32> indexes = raw.glyphIndexesForString(one);
        if (!indexes.isEmpty())
          glyph = indexes.first();
        if (glyph == 0 && !raw.supportsCharacter(character) && !QChar::isSpace(character))
          fallbackGlyph(font, character, glyph_font, glyph);
        result.fonts.append(glyph_font);
        result.glyphs.append(glyph);
      }

      // Advances, kerned between neighbours from the same font.
      QList<float> advances(count, 0.0f);
      qsizetype start = 0;
      while (start < count) {
        qsizetype end = start + 1;
        while (end < count && result.fonts[end] == result.fonts[start])
          ++end;

        QList<quint32> run = result.glyphs.mid(start, end - start);
        const QRawFont& run_font = result.fonts[start];
        QList<QPointF> run_advances = designFont(run_font).advancesForGlyphIndexes(
            run, QRawFont::KernedAdvances | QRawFont::UseDesignMetrics);
        float scale = designScale(run_font);
        for (qsizetype i = 0; i < run_advances.size(); ++i)
          advances[start + i] = static_cast<float>(run_advances[i].x()) * scale;
        start = end;
      }

      result.x.reserve(count + 1);
      float x = 0.0f;
      result.x.append(x);
      for (float advance : advances) {
        x += advance;
        result.x.append(x);
      }
      return result;
    }

    bool isBreakableGlyph(const PositionedGlyph& glyph) {
      return glyph.isWhitespace() || glyph.getCharacter() == U'-';
    }

    bool isLineBreak(char32_t character) {
      return character == U'\r' || character == U'\n';
    }

    Qt::Alignment horizontalFlags(Qt::Alignment alignment) {
      return alignment & (Qt::AlignLeft | Qt::AlignRight | Qt::AlignHCenter | Qt::AlignJustify);
    }
  } // namespace

  QFont withPointHeight(QFont font, float point_height) {
    font.setPointSizeF(static_cast<qreal>(std::max(point_height, 0.01f) * kPointsPerPixel));
    return font;
  }

  float getPointHeight(const QFont& font) {
    if (font.pixelSize() > 0)
      return static_cast<float>(font.pixelSize());
    return static_cast<float>(font.pointSizeF()) / kPointsPerPixel;
  }

  float getAscent(const QFont& font) {
    QRawFont raw = rawFontFor(font);
    return static_cast<float>(designFont(raw).ascent()) * designScale(raw);
  }

  float getDescent(const QFont& font) {
    QRawFont raw = rawFontFor(font);
    return static_cast<float>(designFont(raw).descent()) * designScale(raw);
  }
  float getHeight(const QFont& font) { return getAscent(font) + getDescent(font); }

  QFont withHeight(const QFont& font, float height) {
    float em = getPointHeight(font);
    float current = getHeight(font);
    if (current <= 0.0f || em <= 0.0f)
      return font;
    return withPointHeight(font, height * em / current);
  }

  float getStringWidthFloat(const QFont& font, const QString& text) {
    if (text.isEmpty())
      return 0.0f;
    return getGlyphPositions(font, text).x.last();
  }

  int getStringWidth(const QFont& font, const QString& text) {
    return static_cast<int>(std::ceil(getStringWidthFloat(font, text)));
  }

  PositionedGlyph::PositionedGlyph(const QFont& font, char32_t character, const QRawFont& raw_font,
                                   quint32 glyph, float anchor_x, float baseline_y, float width,
                                   bool whitespace) :
      font_(font), raw_font_(raw_font), character_(character), glyph_(glyph),
      x_(anchor_x), y_(baseline_y), w_(width),
      ascent_(getAscent(font)), descent_(getDescent(font)), whitespace_(whitespace) { }

  void GlyphArrangement::addLineOfText(const QFont& font, const QString& text, float x_offset, float y_offset) {
    addCurtailedLineOfText(font, text, x_offset, y_offset, 1.0e10f, false);
  }

  void GlyphArrangement::addCurtailedLineOfText(const QFont& font, const QString& text,
                                                float x_offset, float y_offset,
                                                float max_width_pixels, bool use_ellipsis) {
    if (text.isEmpty())
      return;

    GlyphPositions positions = getGlyphPositions(font, text);
    int count = static_cast<int>(positions.glyphs.size());
    for (int i = 0; i < count; ++i) {
      float next_x = positions.x[i + 1];
      if (next_x > max_width_pixels + 1.0f) {
        // Too wide: the rest is cut, with an ellipsis at the end if asked for.
        if (use_ellipsis && count > 3 && glyphs_.size() >= 3)
          insertEllipsis(font, x_offset + max_width_pixels, 0, getNumGlyphs());
        break;
      }

      float this_x = positions.x[i];
      char32_t character = positions.characters[i];
      glyphs_.append(PositionedGlyph(font, character, positions.fonts[i], positions.glyphs[i],
                                     x_offset + this_x, y_offset, next_x - this_x, QChar::isSpace(character)));
    }
  }

  int GlyphArrangement::insertEllipsis(const QFont& font, float max_x_pos, int start_index, int end_index) {
    if (glyphs_.isEmpty())
      return 0;

    GlyphPositions dots = getGlyphPositions(font, QStringLiteral(".."));
    float dot_width = dots.x[1];
    int num_deleted = 0;
    float x = 0.0f, y = 0.0f;

    // Glyphs come off the end until three dots fit before max_x_pos.
    while (end_index > start_index) {
      --end_index;
      x = glyphs_[end_index].getLeft();
      y = glyphs_[end_index].getBaselineY();
      glyphs_.removeAt(end_index);
      ++num_deleted;
      if (x + dot_width * 3.0f <= max_x_pos)
        break;
    }

    // Then up to three dots go in, stopping once one ends past max_x_pos.
    for (int dot = 0; dot < 3; ++dot) {
      glyphs_.insert(end_index++, PositionedGlyph(font, U'.', dots.fonts[0], dots.glyphs[0],
                                                  x, y, dot_width, false));
      --num_deleted;
      x += dot_width;
      if (x > max_x_pos)
        break;
    }
    return num_deleted;
  }

  void GlyphArrangement::addJustifiedText(const QFont& font, const QString& text, float x, float y,
                                          float max_line_width, Qt::Alignment horizontal_layout, float leading) {
    int line_start = getNumGlyphs();
    addLineOfText(font, text, x, y);
    float original_y = y;
    float line_height = getHeight(font);

    while (line_start < getNumGlyphs()) {
      int i = line_start;
      if (!isLineBreak(glyphs_[i].getCharacter()))
        ++i;

      float line_max_x = glyphs_[line_start].getLeft() + max_line_width;
      int last_word_break = -1;

      while (i < getNumGlyphs()) {
        const PositionedGlyph& glyph = glyphs_[i];
        char32_t character = glyph.getCharacter();
        if (isLineBreak(character)) {
          ++i;
          if (character == U'\r' && i < getNumGlyphs() && glyphs_[i].getCharacter() == U'\n')
            ++i;
          break;
        }
        if (glyph.isWhitespace())
          last_word_break = i + 1;
        else if (glyph.getRight() - 0.0001f >= line_max_x) {
          if (last_word_break >= 0)
            i = last_word_break;
          break;
        }
        ++i;
      }

      float line_start_x = glyphs_[line_start].getLeft();
      float line_end_x = line_start_x;
      for (int j = i - 1; j >= line_start; --j) {
        if (!glyphs_[j].isWhitespace()) {
          line_end_x = glyphs_[j].getRight();
          break;
        }
      }

      float delta_x = 0.0f;
      if (horizontal_layout & Qt::AlignJustify)
        spreadOutLine(line_start, i - line_start, max_line_width);
      else if (horizontal_layout & Qt::AlignHCenter)
        delta_x = (max_line_width - (line_end_x - line_start_x)) * 0.5f;
      else if (horizontal_layout & Qt::AlignRight)
        delta_x = max_line_width - (line_end_x - line_start_x);

      moveRangeOfGlyphs(line_start, i - line_start, x + delta_x - line_start_x, y - original_y);
      line_start = i;
      y += line_height + leading;
    }
  }

  void GlyphArrangement::addFittedText(const QFont& font, const QString& text, float x, float y,
                                       float width, float height, Qt::Alignment layout,
                                       int maximum_lines, float minimum_horizontal_scale) {
    if (minimum_horizontal_scale == 0.0f)
      minimum_horizontal_scale = kDefaultMinimumHorizontalScale;

    if (text.contains(QLatin1Char('\r')) || text.contains(QLatin1Char('\n'))) {
      addLinesWithLineBreaks(text, font, x, y, width, height, layout);
      return;
    }

    int start = getNumGlyphs();
    QString trimmed = text.trimmed();
    addLineOfText(font, trimmed, x, y);
    int count = getNumGlyphs() - start;
    if (count <= 0)
      return;

    float line_width = glyphs_.last().getRight() - glyphs_[start].getLeft();
    if (line_width <= 0.0f)
      return;

    if (line_width * minimum_horizontal_scale < width) {
      // Fits on one line, squeezed if needed.
      if (line_width > width)
        stretchRangeOfGlyphs(start, count, width / line_width);
      justifyGlyphs(start, count, x, y, width, height, layout);
    }
    else if (maximum_lines <= 1)
      fitLineIntoSpace(start, count, x, y, width, height, font, layout, minimum_horizontal_scale);
    else {
      splitLines(trimmed, font, start, x, y, width, height, maximum_lines, line_width, layout,
                 minimum_horizontal_scale);
    }
  }

  void GlyphArrangement::addLinesWithLineBreaks(const QString& text, const QFont& font, float x, float y,
                                                float width, float height, Qt::Alignment layout) {
    GlyphArrangement lines;
    lines.addJustifiedText(font, text, x, y, width, layout);

    QRectF box = lines.getBoundingBox(0, -1, false);
    float dy = y - static_cast<float>(box.y());
    if (layout & Qt::AlignVCenter)
      dy += (height - static_cast<float>(box.height())) * 0.5f;
    else if (layout & Qt::AlignBottom)
      dy += height - static_cast<float>(box.height());

    lines.moveRangeOfGlyphs(0, -1, 0.0f, dy);
    glyphs_.append(lines.glyphs_);
  }

  int GlyphArrangement::fitLineIntoSpace(int start, int num_glyphs, float x, float y, float w, float h,
                                         const QFont& font, Qt::Alignment justification,
                                         float minimum_horizontal_scale) {
    int num_deleted = 0;
    float line_start_x = glyphs_[start].getLeft();
    float line_width = glyphs_[start + num_glyphs - 1].getRight() - line_start_x;

    if (line_width > w) {
      if (minimum_horizontal_scale < 1.0f) {
        stretchRangeOfGlyphs(start, num_glyphs, std::max(minimum_horizontal_scale, w / line_width));
        line_width = glyphs_[start + num_glyphs - 1].getRight() - line_start_x - 0.5f;
      }
      if (line_width > w) {
        num_deleted = insertEllipsis(font, line_start_x + w, start, start + num_glyphs);
        num_glyphs -= num_deleted;
      }
    }

    justifyGlyphs(start, num_glyphs, x, y, w, h, justification);
    return num_deleted;
  }

  QRectF GlyphArrangement::getBoundingBox(int start_index, int num, bool include_whitespace) const {
    if (num < 0 || start_index + num > getNumGlyphs())
      num = getNumGlyphs() - start_index;

    QRectF result;
    for (int i = start_index; i < start_index + num; ++i) {
      const PositionedGlyph& glyph = glyphs_[i];
      if (!include_whitespace && glyph.isWhitespace())
        continue;
      QRectF bounds = glyph.getBounds();
      if (result.isEmpty())
        result = bounds;
      else if (!bounds.isEmpty())
        result = result.united(bounds);
    }
    return result;
  }

  void GlyphArrangement::justifyGlyphs(int start_index, int num, float x, float y, float width, float height,
                                       Qt::Alignment justification) {
    if (glyphs_.isEmpty() || num <= 0)
      return;

    bool spread = justification & Qt::AlignJustify;
    QRectF box = getBoundingBox(start_index, num, !(justification & (Qt::AlignJustify | Qt::AlignHCenter)));
    float box_x = static_cast<float>(box.x()), box_y = static_cast<float>(box.y());
    float box_w = static_cast<float>(box.width()), box_h = static_cast<float>(box.height());

    float dx = x, dy = y;
    if (spread)
      dx -= box_x;
    else if (justification & Qt::AlignHCenter)
      dx += (width - box_w) * 0.5f - box_x;
    else if (justification & Qt::AlignRight)
      dx += width - (box_x + box_w);
    else
      dx -= box_x;

    if (justification & Qt::AlignTop)
      dy -= box_y;
    else if (justification & Qt::AlignBottom)
      dy += height - (box_y + box_h);
    else
      dy += (height - box_h) * 0.5f - box_y;

    moveRangeOfGlyphs(start_index, num, dx, dy);

    if (spread) {
      // Each line (glyphs on one baseline) spread to the width.
      int line_start = 0;
      float base_y = glyphs_[start_index].getBaselineY();
      int i = 0;
      for (; i < num; ++i) {
        float glyph_y = glyphs_[start_index + i].getBaselineY();
        if (glyph_y != base_y) {
          spreadOutLine(start_index + line_start, i - line_start, width);
          line_start = i;
          base_y = glyph_y;
        }
      }
      if (i > line_start)
        spreadOutLine(start_index + line_start, i - line_start, width);
    }
  }

  void GlyphArrangement::spreadOutLine(int start, int num, float target_width) {
    // The last line of a paragraph is left as it is.
    if (start + num >= getNumGlyphs() || isLineBreak(glyphs_[start + num - 1].getCharacter()))
      return;

    int spaces = 0, spaces_at_end = 0;
    for (int i = 0; i < num; ++i) {
      if (glyphs_[start + i].isWhitespace()) {
        ++spaces;
        ++spaces_at_end;
      }
      else
        spaces_at_end = 0;
    }
    spaces -= spaces_at_end;
    if (spaces <= 0)
      return;

    float start_x = glyphs_[start].getLeft();
    float end_x = glyphs_[start + num - 1 - spaces_at_end].getRight();
    float extra = (target_width - (end_x - start_x)) / static_cast<float>(spaces);
    float dx = 0.0f;
    for (int i = 0; i < num; ++i) {
      glyphs_[start + i].moveBy(dx, 0.0f);
      if (glyphs_[start + i].isWhitespace())
        dx += extra;
    }
  }

  void GlyphArrangement::splitLines(const QString& text, QFont font, int start_index, float x, float y,
                                    float width, float height, int maximum_lines, float line_width,
                                    Qt::Alignment layout, float minimum_horizontal_scale) {
    int length = static_cast<int>(text.toUcs4().size());
    int original_start = start_index;
    int num_lines = 1;

    static const QString kBreakers = QStringLiteral(" -\t\r\n");
    bool has_breaker = std::any_of(text.begin(), text.end(), [](QChar c) { return kBreakers.contains(c); });
    if (length <= 12 && !has_breaker)
      maximum_lines = 1;
    maximum_lines = std::min(maximum_lines, length);

    // More lines until the text would fit, the font shrinking to the line height (not below 8).
    constexpr float kUnevennessAllowance = 80.0f;
    while (num_lines < maximum_lines) {
      ++num_lines;
      float new_height = height / static_cast<float>(num_lines);
      if (new_height < getHeight(font)) {
        font = withHeight(font, std::max(8.0f, new_height));
        removeRangeOfGlyphs(start_index, -1);
        addLineOfText(font, text, x, y);
        line_width = glyphs_.last().getRight() - glyphs_[start_index].getLeft();
      }
      if (static_cast<float>(num_lines) > (line_width + kUnevennessAllowance) / width || new_height < 8.0f)
        break;
    }
    num_lines = std::max(num_lines, 1);

    float font_height = getHeight(font);
    int line_index = 0;
    float line_y = y;
    float width_per_line = std::min(width / minimum_horizontal_scale, line_width / static_cast<float>(num_lines));

    while (line_y < y + height) {
      int end_index = start_index;
      float line_start_x = glyphs_[start_index].getLeft();
      float line_bottom_y = line_y + font_height;

      if (line_index++ >= num_lines - 1 || line_bottom_y >= y + height) {
        // The last line takes the rest.
        width_per_line = width;
        end_index = getNumGlyphs();
      }
      else {
        while (end_index < getNumGlyphs()) {
          if (glyphs_[end_index].getRight() - line_start_x > width_per_line) {
            // Too long here: look on for a break that still fits squeezed, else back up to 6 glyphs.
            int search_start = end_index;
            while (end_index < getNumGlyphs()) {
              const PositionedGlyph& glyph = glyphs_[end_index];
              if ((glyph.getRight() - line_start_x) * minimum_horizontal_scale < width) {
                if (isBreakableGlyph(glyph)) {
                  ++end_index;
                  break;
                }
              }
              else {
                end_index = search_start;
                int limit = std::min(7, end_index - start_index - 1);
                for (int back = 1; back < limit; ++back) {
                  if (isBreakableGlyph(glyphs_[end_index - back])) {
                    end_index -= back - 1;
                    break;
                  }
                }
                break;
              }
              ++end_index;
            }
            break;
          }
          ++end_index;
        }

        // The spaces around the break go.
        int ws_start = end_index, ws_end = end_index;
        while (ws_start > 0 && glyphs_[ws_start - 1].isWhitespace())
          --ws_start;
        while (ws_end < getNumGlyphs() && glyphs_[ws_end].isWhitespace())
          ++ws_end;
        removeRangeOfGlyphs(ws_start, ws_end - ws_start);
        end_index = std::max(ws_start, start_index + 1);
      }

      end_index -= fitLineIntoSpace(start_index, end_index - start_index, x, line_y, width, font_height, font,
                                    horizontalFlags(layout) | Qt::AlignVCenter, minimum_horizontal_scale);
      start_index = end_index;
      line_y = line_bottom_y;
      if (start_index >= getNumGlyphs())
        break;
    }

    justifyGlyphs(original_start, getNumGlyphs() - original_start, x, y, width, height,
                  layout & ~Qt::Alignment(Qt::AlignJustify));
  }

  void GlyphArrangement::moveRangeOfGlyphs(int start_index, int num, float dx, float dy) {
    if (dx == 0.0f && dy == 0.0f)
      return;
    if (num < 0 || start_index + num > getNumGlyphs())
      num = getNumGlyphs() - start_index;
    for (int i = start_index; i < start_index + num; ++i)
      glyphs_[i].moveBy(dx, dy);
  }

  void GlyphArrangement::stretchRangeOfGlyphs(int start_index, int num, float horizontal_scale_factor) {
    if (num < 0 || start_index + num > getNumGlyphs())
      num = getNumGlyphs() - start_index;
    if (num <= 0)
      return;

    float anchor = glyphs_[start_index].getLeft();
    for (int i = start_index; i < start_index + num; ++i) {
      PositionedGlyph& glyph = glyphs_[i];
      glyph.x_ = anchor + (glyph.x_ - anchor) * horizontal_scale_factor;
      glyph.horizontal_scale_ *= horizontal_scale_factor;
      glyph.w_ *= horizontal_scale_factor;
    }
  }

  void GlyphArrangement::removeRangeOfGlyphs(int start_index, int num) {
    if (num < 0)
      num = getNumGlyphs();
    num = std::min(num, getNumGlyphs() - start_index);
    if (num > 0)
      glyphs_.remove(start_index, num);
  }

  void setVerticalHinting(bool hinting) { vertical_hinting = hinting; }
  bool hasVerticalHinting() { return vertical_hinting; }

  void GlyphArrangement::draw(QPainter& painter) const {
    // (0.37.4: as JUCE's software renderer: each glyph's outline filled, the baseline on a whole pixel, the
    // letters where they fall between pixels sideways, light text a little stronger (glyphPicture). Before, the
    // text went through Qt's glyph cache: without JUCE's vertical hinting and strengthening small text was
    // faint, and Windows drew ClearType's coloured edges.)
    QTransform transform = painter.deviceTransform();
    bool upright = transform.type() <= QTransform::TxScale && transform.m11() > 0.0 && transform.m22() > 0.0;
    qreal across = upright ? transform.m11() : 1.0;
    qreal down = upright ? transform.m22() : 1.0;
    QBrush brush = painter.pen().brush();
    bool one_colour = brush.style() == Qt::SolidPattern;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    if (upright)
      painter.scale(1.0 / across, 1.0 / down);   // (in the screen's pixels; the offset stays the painter's)

    for (const PositionedGlyph& glyph : glyphs_) {
      if (glyph.isWhitespace())
        continue;
      float scale = glyph.horizontalScale();
      float height = static_cast<float>(static_cast<qreal>(glyph.ascent_ + glyph.descent_) * down);
      float width_scale = static_cast<float>(static_cast<qreal>(scale) * across / down);
      QPainterPath outline = glyphOutline(glyph.rawFont(), glyph.glyph(), height, width_scale);
      if (outline.isEmpty()) {
        // (no outline: a colour or bitmap font, drawn by Qt)
        QGlyphRun run;
        run.setRawFont(glyph.rawFont());
        run.setGlyphIndexes({ glyph.glyph() });
        run.setPositions({ QPointF(static_cast<qreal>(glyph.getLeft() / scale),
                                   static_cast<qreal>(glyph.getBaselineY())) });
        painter.save();
        painter.scale(across * static_cast<qreal>(scale), down);
        painter.drawGlyphRun(QPointF(0.0, 0.0), run);
        painter.restore();
        continue;
      }

      qreal x = static_cast<qreal>(glyph.getLeft()) * across;
      qreal y = static_cast<qreal>(glyph.getBaselineY()) * down;
      if (upright)
        y = std::nearbyint(y + transform.dy()) - transform.dy();   // (JUCE's roundToInt: halves to even)
      if (upright && one_colour) {
        // (whole pixels, and the part of one the letter starts at)
        qreal device_x = std::floor((x + transform.dx()) * kGlyphColumns + 0.5) / kGlyphColumns;
        qreal whole = std::floor(device_x);
        int column = static_cast<int>(std::lround((device_x - whole) * kGlyphColumns));
        GlyphPicture picture = glyphPicture(glyph.rawFont(), glyph.glyph(), height, width_scale, outline,
                                                   column, painter.pen().color());
        if (!picture.image.isNull())
          painter.drawImage(QPointF(whole - transform.dx() + picture.origin.x(), y + picture.origin.y()), picture.image);
      }
      else
        painter.fillPath(outline.translated(x, y), brush);
    }
    painter.restore();
  }

  void drawText(QPainter& painter, const QFont& font, const QString& text, const QRectF& area,
                Qt::Alignment justification, bool use_ellipses_if_too_big) {
    if (text.isEmpty())
      return;

    GlyphArrangement arrangement;
    arrangement.addCurtailedLineOfText(font, text, 0.0f, 0.0f, static_cast<float>(area.width()),
                                       use_ellipses_if_too_big);
    arrangement.justifyGlyphs(0, arrangement.getNumGlyphs(), static_cast<float>(area.x()),
                              static_cast<float>(area.y()), static_cast<float>(area.width()),
                              static_cast<float>(area.height()), justification);
    arrangement.draw(painter);
  }

  void drawFittedText(QPainter& painter, const QFont& font, const QString& text, const QRect& area,
                      Qt::Alignment justification, int maximum_number_of_lines, float minimum_horizontal_scale) {
    if (text.isEmpty() || area.isEmpty())
      return;

    GlyphArrangement arrangement;
    arrangement.addFittedText(font, text, static_cast<float>(area.x()), static_cast<float>(area.y()),
                              static_cast<float>(area.width()), static_cast<float>(area.height()),
                              justification, maximum_number_of_lines, minimum_horizontal_scale);
    arrangement.draw(painter);
  }

} // namespace cowkit::juce
