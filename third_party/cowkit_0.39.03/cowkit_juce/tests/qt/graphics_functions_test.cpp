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

// GraphicsFunctionsTest (CowKit 0.13.0): addRoundedRectangle, fillRoundedRectangle,
// drawRoundedRectangle, drawRect, fillRect, withAlpha, and the always-on-top order of children.
// (The comparison with JUCE 6.0.5's software renderer is TESTS 0.13.0 D1.)

#include "cowkit_juce/juce_graphics/colour/ColourFunctions_qt.h"
#include "cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h"
#include "cowkit_juce/juce_graphics/contexts/GraphicsFunctions_qt.h"
#include "cowkit_juce/juce_graphics/geometry/PathFunctions_qt.h"

#include <QImage>
#include <QObject>
#include <QPainter>
#include <QPainterPath>
#include <QTest>
#include <QWidget>

#include <cmath>

class GraphicsFunctionsTest : public QObject {
  Q_OBJECT

  private slots:
    void fillAllFillsTheClip() {
      // (0.19.0) the clip's bounds, or the whole image; in the painter's coordinates
      QImage image(30, 20, QImage::Format_ARGB32_Premultiplied);
      image.fill(Qt::transparent);
      {
        QPainter g(&image);
        cowkit::juce::fillAll(g, QColor(255, 0, 0));
      }
      QCOMPARE(image.pixel(0, 0), qRgba(255, 0, 0, 255));
      QCOMPARE(image.pixel(29, 19), qRgba(255, 0, 0, 255));
      image.fill(Qt::transparent);
      {
        QPainter g(&image);
        g.setClipRect(QRect(5, 5, 10, 6));
        g.translate(5, 5);
        cowkit::juce::fillAll(g, QColor(0, 0, 255));
      }
      QCOMPARE(image.pixel(5, 5), qRgba(0, 0, 255, 255));
      QCOMPARE(image.pixel(14, 10), qRgba(0, 0, 255, 255));
      QCOMPARE(qAlpha(image.pixel(15, 10)), 0);
      QCOMPARE(qAlpha(image.pixel(4, 5)), 0);
    }

    void fillPathKeepsFillRule() {
      // (0.18.0) an odd-even path keeps its hole, as JUCE's Path with setUsingNonZeroWinding (false)
      QImage image(40, 40, QImage::Format_ARGB32_Premultiplied);
      image.fill(Qt::transparent);
      QPainterPath odd_even;
      odd_even.setFillRule(Qt::OddEvenFill);
      odd_even.addRect(0, 0, 40, 40);
      odd_even.addRect(10, 10, 20, 20);
      QPainterPath winding = odd_even;
      winding.setFillRule(Qt::WindingFill);
      {
        QPainter g(&image);
        cowkit::juce::fillPath(g, odd_even, QColor(255, 0, 0));
      }
      QCOMPARE(image.pixel(5, 5), qRgba(255, 0, 0, 255));
      QCOMPARE(qAlpha(image.pixel(20, 20)), 0);
      {
        QPainter g(&image);
        cowkit::juce::fillPath(g, winding, QColor(0, 0, 255));
      }
      QCOMPARE(image.pixel(20, 20), qRgba(0, 0, 255, 255));
    }

    void roundedRectanglePath() {
      QPainterPath path;
      // corner 8: across it stays 8 (at most half the width), down it is 5 (half the height)
      cowkit::juce::addRoundedRectangle(path, 10, 20, 40, 10, 8);
      // the two side lines have no length here: QPainterPath leaves them out (JUCE keeps them;
      // nothing is filled differently)
      QCOMPARE(path.elementCount(), 1 + 3 + 1 + 3 + 3 + 1 + 3);
      QCOMPARE(path.elementAt(0).x, 10.0);
      QCOMPARE(path.elementAt(0).y, 25.0);
      // first cubic: control points 0.45 of the corner size from the ends
      // (0.14.1: to within float rounding -- MSVC and GCC round 20 + 5 * 0.45f differently: 22.25 /
      // 22.2499999)
      QVERIFY(std::abs(path.elementAt(1).y - (20.0 + 5 * 0.45)) < 1e-5);
      QVERIFY(std::abs(path.elementAt(2).x - (10.0 + 8 * 0.45)) < 1e-5);
      QCOMPARE(path.elementAt(3).x, 18.0);
      QCOMPARE(path.boundingRect(), QRectF(10, 20, 40, 10));
      QPainterPath square;
      cowkit::juce::addRoundedRectangle(square, 0, 0, 10, 10, 3, 3, false, false, false, false);
      QCOMPARE(square.elementCount(), 5);
    }

    void fills() {
      QImage image(40, 30, QImage::Format_ARGB32_Premultiplied);
      image.fill(Qt::transparent);
      {
        QPainter g(&image);
        cowkit::juce::fillRoundedRectangle(g, QRectF(0, 0, 40, 30), 6, QColor(Qt::red));
        QVERIFY(!g.testRenderHint(QPainter::Antialiasing));   // put back as it was
      }
      QCOMPARE(image.pixel(20, 15), qRgb(255, 0, 0));
      QCOMPARE(qAlpha(image.pixel(0, 0)), 0);           // the corner is cut off
      QVERIFY(qAlpha(image.pixel(1, 1)) < 255);

      // a 1-pixel-wide drawRect fills the one column once (JUCE's cutting, no side twice)
      image.fill(Qt::transparent);
      {
        QPainter g(&image);
        cowkit::juce::drawRect(g, QRectF(5, 5, 1, 10), 1.0f, QColor(0, 0, 255, 128));
      }
      for (int y = 5; y < 15; ++y)
        QCOMPARE(qAlpha(image.pixel(5, y)), 128);
      QCOMPARE(qAlpha(image.pixel(5, 15)), 0);
      QCOMPARE(qAlpha(image.pixel(6, 10)), 0);

      // a frame: the inside stays empty
      image.fill(Qt::transparent);
      {
        QPainter g(&image);
        cowkit::juce::drawRect(g, QRectF(2, 2, 20, 20), 2.0f, QColor(Qt::green));
        cowkit::juce::fillRect(g, QRectF(30.5, 2, 2, 2), QColor(Qt::green));
      }
      QCOMPARE(qAlpha(image.pixel(2, 10)), 255);
      QCOMPARE(qAlpha(image.pixel(3, 10)), 255);
      QCOMPARE(qAlpha(image.pixel(4, 10)), 0);
      QCOMPARE(qAlpha(image.pixel(21, 21)), 255);
      QVERIFY(qAlpha(image.pixel(30, 3)) > 100 && qAlpha(image.pixel(30, 3)) < 155);   // half covered

      image.fill(Qt::transparent);
      {
        QPainter g(&image);
        cowkit::juce::drawRoundedRectangle(g, QRectF(5.5, 5.5, 20, 15), 4, 1.0f, QColor(Qt::white));
      }
      QCOMPARE(qAlpha(image.pixel(15, 5)), 255);    // the top edge: one pixel row
      QCOMPARE(qAlpha(image.pixel(15, 10)), 0);
    }

    void ellipses() {
      // (0.14.0) JUCE's ellipse: from the top, clockwise, 0.55 control points
      QPainterPath path;
      cowkit::juce::addEllipse(path, 10.0f, 20.0f, 40.0f, 20.0f);
      QCOMPARE(path.elementCount(), 1 + 4 * 3 + 0);
      QCOMPARE(QPointF(path.elementAt(0)), QPointF(30.0, 20.0));
      // (0.14.1: to within float rounding, see roundedRectanglePath)
      QVERIFY(std::abs(path.elementAt(1).x - (30.0 + 20.0 * 0.55)) < 1e-5);
      QCOMPARE(path.elementAt(1).y, 20.0);
      QCOMPARE(QPointF(path.elementAt(3)), QPointF(50.0, 30.0));

      // Rectangle<float>::reduced / expanded: the size stops at 0, the corner still moves
      QCOMPARE(cowkit::juce::reduced(QRectF(10, 10, 4, 2), 1.5f), QRectF(11.5, 11.5, 1, 0));
      QCOMPARE(cowkit::juce::expanded(QRectF(10, 10, 4, 2), 1.0f), QRectF(9, 9, 6, 4));

      // a circle drawn: the ring, empty in the middle and outside
      QImage image(40, 40, QImage::Format_ARGB32_Premultiplied);
      image.fill(Qt::transparent);
      {
        QPainter g(&image);
        cowkit::juce::drawEllipse(g, QRectF(5, 5, 30, 30), 2.0f, QColor(255, 0, 0));
        cowkit::juce::fillEllipse(g, QRectF(16, 16, 8, 8), QColor(0, 0, 255));
      }
      QCOMPARE(image.pixel(20, 5), QColor(255, 0, 0).rgba());
      QCOMPARE(qAlpha(image.pixel(20, 11)), 0);
      QCOMPARE(image.pixel(20, 20), QColor(0, 0, 255).rgba());
      QCOMPARE(qAlpha(image.pixel(1, 1)), 0);
      // an ellipse that is not a circle is stroked
      image.fill(Qt::transparent);
      {
        QPainter g(&image);
        cowkit::juce::drawEllipse(g, QRectF(5, 10, 30, 20), 2.0f, QColor(0, 255, 0));
      }
      QCOMPARE(image.pixel(20, 10), QColor(0, 255, 0).rgba());
      QCOMPARE(qAlpha(image.pixel(20, 20)), 0);
    }

    void withAlpha() {
      QColor c = QColor::fromRgba(0x80102030);
      QCOMPARE(cowkit::juce::withAlpha(c, 0.5f).rgba(), QColor::fromRgba(0x80102030).rgba());   // 127.5 -> 128
      QCOMPARE(qAlpha(cowkit::juce::withAlpha(c, -1.0f).rgba()), 0);
      QCOMPARE(qAlpha(cowkit::juce::withAlpha(c, 2.0f).rgba()), 255);
      QCOMPARE(qAlpha(cowkit::juce::withAlpha(c, 0.3f).rgba()), 76);
    }

    void alwaysOnTopOrder() {
      QWidget other;    // (made before the children: a ends up in it, and it deletes its children)
      QWidget parent;
      QWidget a, b, top;
      cowkit::juce::addAndMakeVisible(&parent, &a);
      cowkit::juce::addChildComponent(&parent, &top);
      QVERIFY(top.isHidden());      // added, not made visible (a new widget is not visible)
      cowkit::juce::setAlwaysOnTop(&top, true);
      QVERIFY(cowkit::juce::isAlwaysOnTop(&top));
      cowkit::juce::addAndMakeVisible(&parent, &b);     // goes under the marked one
      QList<QObject*> order = parent.children();
      QCOMPARE(order.indexOf(&b) + 1, order.indexOf(&top));
      cowkit::juce::toFront(&a);                        // to the front, still under the marked one
      order = parent.children();
      QCOMPARE(order.last(), static_cast<QObject*>(&top));
      QCOMPARE(order.at(order.size() - 2), static_cast<QObject*>(&a));
      // a visible widget keeps being visible when it is added elsewhere
      cowkit::juce::addChildComponent(&other, &a);
      QVERIFY(!a.isHidden());
      cowkit::juce::addChildComponent(&other, &a);      // already there: nothing
      QCOMPARE(a.parentWidget(), &other);
    }
};

int runGraphicsFunctionsTest(int argc, char** argv) {
  GraphicsFunctionsTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "graphics_functions_test.moc"
