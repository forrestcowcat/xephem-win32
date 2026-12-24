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

#include <cowkit_juce/juce_graphics/colour/ColourFunctions_qt.h>

#include <QTest>

class ColourFunctionsTest : public QObject {
  Q_OBJECT
  private slots:
    void hsbAsJuce() {
      // (0.18.0) JUCE's own unit test: red with saturation 0.5 is (255, 128, 128); grey keeps its brightness
      QCOMPARE(cowkit::juce::withSaturation(QColor(255, 0, 0), 0.5f).rgba(), qRgba(255, 128, 128, 255));
      QCOMPARE(cowkit::juce::withSaturation(QColor::fromRgba(qRgba(200, 100, 50, 77)), 0.0f).rgba(), qRgba(200, 200, 200, 77));
      QCOMPARE(cowkit::juce::withSaturation(QColor(0, 0, 0), 1.0f).rgba(), qRgba(0, 0, 0, 255));
      // hue kept: green at half saturation, blue's hue band
      QCOMPARE(cowkit::juce::withSaturation(QColor(0, 255, 0), 0.5f).rgba(), qRgba(128, 255, 128, 255));
      QCOMPARE(cowkit::juce::withSaturation(QColor(0, 0, 200), 2.0f).rgba(), qRgba(0, 0, 200, 255));
      QCOMPARE(cowkit::juce::getBrightness(QColor(10, 200, 30)), 200.0f / 255.0f);
      QCOMPARE(cowkit::juce::getBrightness(QColor(0, 0, 0)), 0.0f);
    }

    void contrastingAsJuce() {
      // (0.18.0) dark colours get white over them, light ones black, at the amount
      QColor dark(20, 30, 40), light(240, 230, 220);
      QVERIFY(cowkit::juce::getPerceivedBrightness(dark) < 0.5f);
      QVERIFY(cowkit::juce::getPerceivedBrightness(light) >= 0.5f);
      QCOMPARE(cowkit::juce::contrasting(dark, 1.0f).rgba(), qRgba(255, 255, 255, 255));
      QCOMPARE(cowkit::juce::contrasting(light, 1.0f).rgba(), qRgba(0, 0, 0, 255));
      QCOMPARE(cowkit::juce::contrasting(dark, 0.9f).rgba(),
               cowkit::juce::overlaidWith(dark, QColor::fromRgba(qRgba(255, 255, 255, 230))).rgba());
    }

    void opaqueSourceWins() {
      QCOMPARE(cowkit::juce::overlaidWith(QColor(10, 20, 30), QColor(200, 100, 50)).rgba(), qRgba(200, 100, 50, 255));
    }

    void transparentDestGivesSource() {
      QColor src = QColor::fromRgba(qRgba(1, 2, 3, 77));
      QCOMPARE(cowkit::juce::overlaidWith(QColor::fromRgba(qRgba(9, 9, 9, 0)), src).rgba(), src.rgba());
    }

    void transparentSourceKeepsDest() {
      // alpha 0 over an opaque colour: JUCE's arithmetic gives the dest, less a step from the >> 8
      QColor result = cowkit::juce::overlaidWith(QColor(100, 150, 200), QColor::fromRgba(qRgba(0, 0, 0, 0)));
      QCOMPARE(qAlpha(result.rgba()), 255);
      QCOMPARE(qRed(result.rgba()), 99);
      QCOMPARE(qGreen(result.rgba()), 149);
      QCOMPARE(qBlue(result.rgba()), 199);
    }

    void halfOverHalf() {
      // a colour over itself at alpha 128: alpha 0xff - ((0xff - 128) * (0xff - 128) >> 8) = 192, colour unchanged
      QColor half = QColor::fromRgba(qRgba(40, 80, 120, 128));
      QColor result = cowkit::juce::overlaidWith(half, half);
      QCOMPARE(qAlpha(result.rgba()), 192);
      QCOMPARE(qRed(result.rgba()), 40);
      QCOMPARE(qBlue(result.rgba()), 120);
    }

    void darkerAsJuce() {
      // 0.17.0: JUCE's Colour::darker: each of red, green and blue times 1 / (1 + amount), cut down
      // (1 / 1.8 = 0.5555556: 200 -> 111.1 -> 111, 100 -> 55.6 -> 55, 51 -> 28.3 -> 28), alpha kept
      QColor result = cowkit::juce::darker(QColor::fromRgba(qRgba(200, 100, 51, 77)), 0.8f);
      QCOMPARE(result.rgba(), qRgba(111, 55, 28, 77));
      QCOMPARE(cowkit::juce::darker(QColor(255, 255, 255), 1.0f).rgba(), qRgba(127, 127, 127, 255));
      QCOMPARE(cowkit::juce::darker(QColor(1, 2, 3), 0.0f).rgba(), qRgba(1, 2, 3, 255));
    }

    void brighterAsJuce() {
      // 0.17.0: 255 - (255 - channel) / (1 + amount), cut down: 0 -> 127.5 -> 127, 100 -> 177.5 -> 177
      QColor result = cowkit::juce::brighter(QColor::fromRgba(qRgba(0, 100, 255, 10)), 1.0f);
      QCOMPARE(result.rgba(), qRgba(127, 177, 255, 10));
      QCOMPARE(cowkit::juce::brighter(QColor(1, 2, 3), 0.0f).rgba(), qRgba(1, 2, 3, 255));
    }
};

int runColourFunctionsTest(int argc, char** argv) {
  ColourFunctionsTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "colour_functions_test.moc"
