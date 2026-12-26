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

#include <cowkit_juce/juce_graphics/fonts/GlyphArrangement_qt.h>

#include <algorithm>
#include <QFontDatabase>
#include <QImage>
#include <QPainter>
#include <QTest>

#include <cmath>

using cowkit::juce::GlyphArrangement;
using cowkit::juce::hasVerticalHinting;
using cowkit::juce::setVerticalHinting;
using cowkit::juce::withHeight;

namespace {
  QFont testFont(float size) {
    return cowkit::juce::withPointHeight(QFontDatabase::systemFont(QFontDatabase::GeneralFont), size);
  }

  QString arranged(const cowkit::juce::GlyphArrangement& arrangement) {
    QString text;
    for (int i = 0; i < arrangement.getNumGlyphs(); ++i) {
      char32_t c = arrangement.getGlyph(i).getCharacter();
      text += QString::fromUcs4(&c, 1);
    }
    return text;
  }

  int baselines(const cowkit::juce::GlyphArrangement& arrangement) {
    QList<float> ys;
    for (int i = 0; i < arrangement.getNumGlyphs(); ++i) {
      float y = arrangement.getGlyph(i).getBaselineY();
      if (!ys.contains(y))
        ys.append(y);
    }
    return static_cast<int>(ys.size());
  }
}

class GlyphArrangementTest : public QObject {
  Q_OBJECT
  private slots:
    void pointHeightRoundTrip() {
      QCOMPARE(cowkit::juce::getPointHeight(testFont(13.5f)), 13.5f);
      QFont pixels;
      pixels.setPixelSize(20);
      QCOMPARE(cowkit::juce::getPointHeight(pixels), 20.0f);
      QVERIFY(cowkit::juce::getHeight(testFont(20.0f)) > 15.0f);
      QVERIFY(qAbs(cowkit::juce::getHeight(cowkit::juce::withHeight(testFont(20.0f), 30.0f)) - 30.0f) < 0.05f);
    }

    void lineOfText() {
      QFont font = testFont(16.0f);
      cowkit::juce::GlyphArrangement arrangement;
      arrangement.addLineOfText(font, "Vital Qt", 10.0f, 50.0f);
      QCOMPARE(arrangement.getNumGlyphs(), 8);
      QCOMPARE(arranged(arrangement), QString("Vital Qt"));
      for (int i = 1; i < arrangement.getNumGlyphs(); ++i)
        QCOMPARE(arrangement.getGlyph(i).getLeft(), arrangement.getGlyph(i - 1).getRight());
      QVERIFY(arrangement.getGlyph(5).isWhitespace());
      QCOMPARE(arrangement.getGlyph(0).getLeft(), 10.0f);
      QCOMPARE(arrangement.getGlyph(0).getBaselineY(), 50.0f);
      QVERIFY(qAbs(arrangement.getGlyph(7).getRight() - 10.0f - cowkit::juce::getStringWidthFloat(font, "Vital Qt")) < 0.001f);
    }

    void stringWidthRoundedUp() {
      // 0.17.0: JUCE's Font::getStringWidth: the float width rounded up
      for (const char* text : { "Vital Qt", "i", "Popup List", "" }) {
        float width = cowkit::juce::getStringWidthFloat(testFont(13.0f), text);
        QCOMPARE(cowkit::juce::getStringWidth(testFont(13.0f), text), static_cast<int>(std::ceil(width)));
      }
      QCOMPARE(cowkit::juce::getStringWidth(testFont(13.0f), ""), 0);
    }

    void drawTextCutsWithEllipsis() {
      QFont font = testFont(14.0f);
      QString text = "A long preset name that does not fit";
      float width = cowkit::juce::getStringWidthFloat(font, text) * 0.5f;
      cowkit::juce::GlyphArrangement arrangement;
      arrangement.addCurtailedLineOfText(font, text, 0.0f, 0.0f, width, true);
      QString shown = arranged(arrangement);
      QVERIFY(shown.endsWith("..."));
      QVERIFY(shown.size() < text.size());
      QVERIFY(arrangement.getGlyph(arrangement.getNumGlyphs() - 4).getRight() <= width + 1.0f);

      cowkit::juce::GlyphArrangement cut;
      cut.addCurtailedLineOfText(font, text, 0.0f, 0.0f, width, false);
      QVERIFY(!arranged(cut).contains("..."));
      QVERIFY(cut.getGlyph(cut.getNumGlyphs() - 1).getRight() <= width + 1.0f);
    }

    void fittedTextSqueezes() {
      QFont font = testFont(14.0f);
      QString text = "SQUEEZE ME";
      float full = cowkit::juce::getStringWidthFloat(font, text);
      float width = full * 0.8f;
      cowkit::juce::GlyphArrangement arrangement;
      arrangement.addFittedText(font, text, 5.0f, 0.0f, width, 30.0f, Qt::AlignCenter, 1);
      QCOMPARE(arrangement.getNumGlyphs(), static_cast<int>(text.size()));
      QVERIFY(qAbs(arrangement.getGlyph(0).horizontalScale() - 0.8f) < 0.0001f);
      QVERIFY(qAbs(arrangement.getGlyph(0).getLeft() - 5.0f) < 0.01f);
      QVERIFY(qAbs(arrangement.getGlyph(arrangement.getNumGlyphs() - 1).getRight() - 5.0f - width) < 0.01f);
    }

    void fittedTextTooWideGetsEllipsis() {
      QFont font = testFont(14.0f);
      QString text = "FAR TOO WIDE FOR THIS BOX";
      float width = cowkit::juce::getStringWidthFloat(font, text) * 0.4f;
      cowkit::juce::GlyphArrangement arrangement;
      arrangement.addFittedText(font, text, 0.0f, 0.0f, width, 20.0f, Qt::AlignLeft | Qt::AlignVCenter, 0);
      QVERIFY(arranged(arrangement).endsWith("..."));
      QVERIFY(qAbs(arrangement.getGlyph(0).horizontalScale() - 0.7f) < 0.0001f);
    }

    void fittedTextSplitsLines() {
      QFont font = testFont(14.0f);
      QString text = "this text has many words and goes on for a long while";
      float width = cowkit::juce::getStringWidthFloat(font, text) * 0.3f;
      cowkit::juce::GlyphArrangement arrangement;
      arrangement.addFittedText(font, text, 0.0f, 0.0f, width, 200.0f, Qt::AlignCenter, 6);
      QVERIFY(baselines(arrangement) >= 3);
      QVERIFY(!arranged(arrangement).contains("  "));
      // a short word without breaks stays on one line
      cowkit::juce::GlyphArrangement word;
      word.addFittedText(font, "Unbreakable", 0.0f, 0.0f, 10.0f, 200.0f, Qt::AlignCenter, 6);
      QCOMPARE(baselines(word), 1);
    }

    void justification() {
      QFont font = testFont(12.0f);
      cowkit::juce::GlyphArrangement left, right, centre;
      left.addFittedText(font, "abc", 0.0f, 0.0f, 100.0f, 40.0f, Qt::AlignLeft | Qt::AlignTop, 1);
      right.addFittedText(font, "abc", 0.0f, 0.0f, 100.0f, 40.0f, Qt::AlignRight | Qt::AlignBottom, 1);
      centre.addFittedText(font, "abc", 0.0f, 0.0f, 100.0f, 40.0f, Qt::AlignCenter, 1);
      QRectF l = left.getBoundingBox(0, -1, true);
      QRectF r = right.getBoundingBox(0, -1, true);
      QRectF c = centre.getBoundingBox(0, -1, true);
      QVERIFY(qAbs(l.left()) < 0.001 && qAbs(l.top()) < 0.001);
      QVERIFY(qAbs(r.right() - 100.0) < 0.001 && qAbs(r.bottom() - 40.0) < 0.001);
      QVERIFY(qAbs(c.center().x() - 50.0) < 0.001 && qAbs(c.center().y() - 20.0) < 0.001);
    }

    void lineBreaks() {
      cowkit::juce::GlyphArrangement arrangement;
      arrangement.addFittedText(testFont(12.0f), "first\nsecond", 0.0f, 0.0f, 200.0f, 100.0f, Qt::AlignCenter, 1);
      QCOMPARE(baselines(arrangement), 2);
    }

    void fallbackForMissingCharacters() {
      QFont font = testFont(16.0f);
      QRawFont raw = QRawFont::fromFont(font);
      char32_t cat = U'\x732B';   // 猫
      if (raw.supportsCharacter(cat))
        QSKIP("the system font has the character itself");
      cowkit::juce::GlyphArrangement arrangement;
      arrangement.addLineOfText(font, QString::fromUcs4(&cat, 1), 0.0f, 0.0f);
      QCOMPARE(arrangement.getNumGlyphs(), 1);
      if (arrangement.getGlyph(0).glyph() == 0)
        QSKIP("no font on this system has the character");
      QVERIFY(!(arrangement.getGlyph(0).rawFont() == raw));
      QVERIFY(arrangement.getGlyph(0).getRight() > 0.0f);
    }

    void drawPaintsInsideTheArea() {
      QImage image(120, 40, QImage::Format_ARGB32_Premultiplied);
      image.fill(Qt::transparent);
      {
        QPainter painter(&image);
        painter.setPen(Qt::white);
        cowkit::juce::drawFittedText(painter, testFont(14.0f), "Hush", QRect(20, 0, 80, 40), Qt::AlignCenter, 1);
      }
      int inside = 0, outside = 0;
      for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
          bool lit = qAlpha(image.pixel(x, y)) > 0;
          if (x >= 20 && x < 100)
            inside += lit;
          else
            outside += lit;
        }
      }
      QVERIFY(inside > 20);
      QCOMPARE(outside, 0);
    }

    void emptyTextDrawsNothing() {
      QImage image(10, 10, QImage::Format_ARGB32_Premultiplied);
      image.fill(Qt::transparent);
      QPainter painter(&image);
      cowkit::juce::drawText(painter, testFont(10.0f), QString(), QRectF(0, 0, 10, 10), Qt::AlignCenter);
      cowkit::juce::drawFittedText(painter, testFont(10.0f), "x", QRect(0, 0, 0, 10), Qt::AlignCenter, 1);
      painter.end();
      for (int y = 0; y < 10; ++y)
        for (int x = 0; x < 10; ++x)
          QCOMPARE(qAlpha(image.pixel(x, y)), 0);
    }

    // 0.37.4: text drawn as JUCE's software renderer does. A capital E,
    // with JUCE's hinting (Windows): the top and the bottom bar each fill one row, the row above and the row
    // below stay empty; in every row the letter is grey (no ClearType).
    void smallLettersOnWholeRows() {
      bool before = hasVerticalHinting();
      setVerticalHinting(true);
      QImage image = drawn(QStringLiteral("E"), 15.0f, Qt::white, 20.0f);
      setVerticalHinting(false);
      QImage plain = drawn(QStringLiteral("E"), 15.0f, Qt::white, 20.0f);
      setVerticalHinting(before);
      int first = firstRow(image);
      QVERIFY(first >= 0);
      QVERIFY2(strongest(image, first) >= 230, qPrintable(QString::number(strongest(image, first))));
      QVERIFY2(strongest(image, 19) >= 230, qPrintable(QString::number(strongest(image, 19))));
      QCOMPARE(strongest(image, 20), 0);
      QVERIFY(image != plain);
      for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x) {
          QRgb pixel = image.pixel(x, y);
          QVERIFY(qRed(pixel) == qGreen(pixel) && qGreen(pixel) == qBlue(pixel));
        }
    }

    // JUCE: text lighter than mid grey is drawn stronger, darker text as it is
    void lightTextStronger() {
      auto ink = [](const QImage& image) {
        double total = 0.0;
        for (int y = 0; y < image.height(); ++y)
          for (int x = 0; x < image.width(); ++x)
            total += qAlpha(image.pixel(x, y));
        return total;
      };
      double white = ink(drawn(QStringLiteral("small text"), 9.0f, Qt::white, 20.0f));
      double grey = ink(drawn(QStringLiteral("small text"), 9.0f, QColor(127, 127, 127), 20.0f));
      double black = ink(drawn(QStringLiteral("small text"), 9.0f, Qt::black, 20.0f));
      QVERIFY(white > grey * 1.15);
      QVERIFY(std::abs(grey - black) < 0.02 * black);
    }

    // the baseline goes to a whole pixel of the screen, wherever the painter is and however it is scaled
    void baselineOnWholePixels() {
      QImage whole = drawn(QStringLiteral("Tt"), 12.0f, Qt::white, 20.0f);
      QCOMPARE(drawn(QStringLiteral("Tt"), 12.0f, Qt::white, 20.3f), whole);
      QCOMPARE(drawn(QStringLiteral("Tt"), 12.0f, Qt::white, 19.7f), whole);

      // (an image with two pixels to a point, and a painter scaled by two)
      QImage dense(120, 60, QImage::Format_ARGB32_Premultiplied);
      dense.fill(Qt::transparent);
      dense.setDevicePixelRatio(2.0);
      QImage scaled(120, 60, QImage::Format_ARGB32_Premultiplied);
      scaled.fill(Qt::transparent);
      GlyphArrangement glyphs;
      glyphs.addLineOfText(withHeight(testFont(20.0f), 6.0f), QStringLiteral("Tt"), 2.0f, 10.0f);
      {
        QPainter painter(&dense);
        painter.setPen(Qt::white);
        glyphs.draw(painter);
      }
      {
        QPainter painter(&scaled);
        painter.setPen(Qt::white);
        painter.scale(2.0, 2.0);
        glyphs.draw(painter);
      }
      dense.setDevicePixelRatio(1.0);
      QCOMPARE(dense, scaled);
      QVERIFY(firstRow(scaled) >= 0);
    }

  private:
    static QImage drawn(const QString& text, float height, const QColor& colour, float baseline) {
      QImage image(120, 60, QImage::Format_ARGB32_Premultiplied);
      image.fill(Qt::transparent);
      GlyphArrangement glyphs;
      glyphs.addLineOfText(withHeight(testFont(20.0f), height), text, 2.0f, baseline);
      QPainter painter(&image);
      painter.setPen(colour);
      glyphs.draw(painter);
      return image;
    }

    static int strongest(const QImage& image, int row) {
      int most = 0;
      for (int x = 0; x < image.width(); ++x)
        most = std::max(most, qAlpha(image.pixel(x, row)));
      return most;
    }

    static int firstRow(const QImage& image) {
      for (int y = 0; y < image.height(); ++y)
        if (strongest(image, y) > 0)
          return y;
      return -1;
    }
};

int runGlyphArrangementTest(int argc, char** argv) {
  GlyphArrangementTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "glyph_arrangement_test.moc"
