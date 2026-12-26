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

#include <QFont>
#include <QList>
#include <QRawFont>
#include <QRectF>
#include <QString>
#include <QtGlobal>

// 0.10.1: Qt macro instead of a bare "class QPainter;", so it also works when Qt is built inside a
// namespace (QT_NAMESPACE, e.g. the static Qt of the Vital VST3) (requested by Forrest Cowcat)
QT_FORWARD_DECLARE_CLASS(QPainter)

namespace cowkit::juce {

  // JUCE's text layout (GlyphArrangement, Graphics::drawText / drawFittedText) on Qt's fonts.
  // Qt lays text out with QTextLayout, which has no "squeeze the line up to 70%, then cut it with
  // an ellipsis" and no JUCE line splitting, so the JUCE rules are written out here and the glyphs
  // come from Qt (QRawFont, kerned design advances, no hinting; a character the font lacks takes
  // the glyph Qt's own font fallback picks).
  //
  // Sizes: a font's size here is its em size in logical pixels, JUCE's point height
  // (Font::withPointHeight). QFont keeps it as a point size at 96 dots per inch (pixels × 0.75),
  // the logical DPI Qt 6 gives screens and QImage, so a QFont made by withPointHeight also has
  // the same size when Qt draws it itself. JUCE's font "height" is ascent + descent.
  // Justification is Qt::Alignment: AlignLeft / AlignRight / AlignHCenter / AlignJustify,
  // AlignTop / AlignBottom / AlignVCenter, as JUCE's left / right / horizontallyCentred /
  // horizontallyJustified, top / bottom / verticallyCentred.

  // Font::withPointHeight: the font with an em size of point_height logical pixels.
  QFont withPointHeight(QFont font, float point_height);
  // Font::withHeight: the font with ascent + descent = height.
  QFont withHeight(const QFont& font, float height);
  // The em size in logical pixels (pixelSize() if one was set, otherwise pointSizeF() / 0.75).
  float getPointHeight(const QFont& font);
  // Font::getHeight, getAscent, getDescent, in logical pixels (unhinted).
  float getHeight(const QFont& font);
  float getAscent(const QFont& font);
  float getDescent(const QFont& font);
  // Font::getStringWidthFloat.
  float getStringWidthFloat(const QFont& font, const QString& text);
  // Font::getStringWidth (0.17.0): getStringWidthFloat rounded up to a whole number, as JUCE
  int getStringWidth(const QFont& font, const QString& text);

  // JUCE's PositionedGlyph: one glyph at a place on a baseline.
  class PositionedGlyph {
    public:
      PositionedGlyph() = default;
      PositionedGlyph(const QFont& font, char32_t character, const QRawFont& raw_font, quint32 glyph,
                      float anchor_x, float baseline_y, float width, bool whitespace);

      char32_t getCharacter() const { return character_; }
      bool isWhitespace() const { return whitespace_; }
      float getLeft() const { return x_; }
      float getRight() const { return x_ + w_; }
      float getBaselineY() const { return y_; }
      float getTop() const { return y_ - ascent_; }
      float getBottom() const { return y_ + descent_; }
      QRectF getBounds() const { return QRectF(x_, getTop(), w_, ascent_ + descent_); }
      void moveBy(float delta_x, float delta_y) { x_ += delta_x; y_ += delta_y; }

      const QFont& font() const { return font_; }
      const QRawFont& rawFont() const { return raw_font_; }
      quint32 glyph() const { return glyph_; }
      float horizontalScale() const { return horizontal_scale_; }

    private:
      friend class GlyphArrangement;

      QFont font_;
      QRawFont raw_font_;
      char32_t character_ = 0;
      quint32 glyph_ = 0;
      float x_ = 0.0f, y_ = 0.0f, w_ = 0.0f;
      float ascent_ = 0.0f, descent_ = 0.0f;
      float horizontal_scale_ = 1.0f;
      bool whitespace_ = false;
  };

  // (0.37.4) Whether GlyphArrangement::draw lines small letters up with the pixel rows as JUCE does with
  // Windows' fonts (Typeface::applyVerticalHintingTransform, heights 3 to 25). On on Windows, off elsewhere,
  // as in JUCE; the switch is for programs that want the other one, and for the tests.
  void setVerticalHinting(bool hinting);
  bool hasVerticalHinting();

  // JUCE's GlyphArrangement, the parts drawText and drawFittedText use.
  class GlyphArrangement {
    public:
      int getNumGlyphs() const { return static_cast<int>(glyphs_.size()); }
      PositionedGlyph& getGlyph(int index) { return glyphs_[index]; }
      const PositionedGlyph& getGlyph(int index) const { return glyphs_[index]; }
      void clear() { glyphs_.clear(); }

      void addLineOfText(const QFont& font, const QString& text, float x_offset, float y_offset);
      void addCurtailedLineOfText(const QFont& font, const QString& text, float x_offset, float y_offset,
                                  float max_width_pixels, bool use_ellipsis);
      void addJustifiedText(const QFont& font, const QString& text, float x, float y, float max_line_width,
                            Qt::Alignment horizontal_layout, float leading = 0.0f);
      // minimum_horizontal_scale 0 means JUCE's default, 0.7.
      void addFittedText(const QFont& font, const QString& text, float x, float y, float width, float height,
                         Qt::Alignment layout, int maximum_lines, float minimum_horizontal_scale = 0.0f);

      QRectF getBoundingBox(int start_index, int num, bool include_whitespace) const;
      void justifyGlyphs(int start_index, int num, float x, float y, float width, float height,
                         Qt::Alignment justification);
      void moveRangeOfGlyphs(int start_index, int num, float dx, float dy);
      void stretchRangeOfGlyphs(int start_index, int num, float horizontal_scale_factor);
      void removeRangeOfGlyphs(int start_index, int num);

      // Draws the glyphs with the painter's pen colour.
      void draw(QPainter& painter) const;

    private:
      int insertEllipsis(const QFont& font, float max_x_pos, int start_index, int end_index);
      void addLinesWithLineBreaks(const QString& text, const QFont& font, float x, float y,
                                  float width, float height, Qt::Alignment layout);
      int fitLineIntoSpace(int start, int num_glyphs, float x, float y, float w, float h, const QFont& font,
                           Qt::Alignment justification, float minimum_horizontal_scale);
      void spreadOutLine(int start, int num, float target_width);
      void splitLines(const QString& text, QFont font, int start_index, float x, float y, float width,
                      float height, int maximum_lines, float line_width, Qt::Alignment layout,
                      float minimum_horizontal_scale);

      QList<PositionedGlyph> glyphs_;
  };

  // Graphics::drawText(text, area, justification, useEllipsesIfTooBig): one line, cut to the
  // width (with "..." when use_ellipses_if_too_big), placed in the area.
  void drawText(QPainter& painter, const QFont& font, const QString& text, const QRectF& area,
                Qt::Alignment justification, bool use_ellipses_if_too_big = true);
  // Graphics::drawFittedText: squeezed, split into lines or cut to fit the area.
  void drawFittedText(QPainter& painter, const QFont& font, const QString& text, const QRect& area,
                      Qt::Alignment justification, int maximum_number_of_lines,
                      float minimum_horizontal_scale = 0.0f);

} // namespace cowkit::juce
