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

#include <QImage>
#include <QPainter>
#include <cowkit_juce/juce_graphics/geometry/RectangleFunctions_qt.h>
#include <QTest>

#include <cmath>

namespace {
  // How many pixels of a w x h image the path fills (alpha above half), drawn as it is.
  int filledPixels(const QPainterPath& path, int w, int h) {
    QImage image(w, h, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillPath(path, Qt::black);
    painter.end();
    int count = 0;
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x)
        count += qAlpha(image.pixel(x, y)) > 127;
    }
    return count;
  }

  bool near(double a, double b, double tolerance = 1e-6) { return std::abs(a - b) <= tolerance; }
}

class PathFunctionsTest : public QObject {
  Q_OBJECT
  private slots:
    void lonePointCountsInBounds() {
      // (0.19.0) startNewSubPath + closeSubPath: in the bounds, filling nothing (Vital's incrementer arrows)
      QPainterPath path;
      path.setFillRule(Qt::WindingFill);
      path.moveTo(0.5, 0.1);
      path.lineTo(0.2, 0.45);
      path.lineTo(0.8, 0.45);
      path.closeSubpath();
      cowkit::juce::addLonePoint(path, QPointF(0.0, 0.0));
      cowkit::juce::addLonePoint(path, QPointF(1.0, 0.5));
      QRectF bounds = cowkit::juce::getBounds(path);
      QVERIFY(std::abs(bounds.left()) < 1e-9 && std::abs(bounds.top()) < 1e-9);
      QVERIFY(std::abs(bounds.right() - 1.0) < 2e-6 && std::abs(bounds.bottom() - 0.5) < 1e-9);
      QImage image(64, 64, QImage::Format_ARGB32_Premultiplied);
      image.fill(Qt::transparent);
      QPainterPath dots;
      cowkit::juce::addLonePoint(dots, QPointF(10, 10));
      cowkit::juce::addLonePoint(dots, QPointF(40, 40));
      {
        QPainter g(&image);
        g.setRenderHint(QPainter::Antialiasing);
        g.fillPath(dots, Qt::black);
      }
      int filled = 0;
      for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x)
          filled += qAlpha(image.pixel(x, y)) > 0;
      QCOMPARE(filled, 0);
    }

    void rectangleFunctionsAsJuce() {
      // (0.18.0) JUCE's Rectangle<int> arithmetic on QRect
      QRect r(10, 20, 30, 40);
      QCOMPARE(cowkit::juce::getRight(r), 40);
      QCOMPARE(cowkit::juce::getBottom(r), 60);
      QCOMPARE(cowkit::juce::getCentre(r), QPoint(25, 40));
      QCOMPARE(cowkit::juce::getCentreX(QRect(0, 0, 5, 5)), 2);
      QCOMPARE(cowkit::juce::withLeft(r, 15), QRect(15, 20, 25, 40));
      QCOMPARE(cowkit::juce::withLeft(r, 50), QRect(50, 20, 0, 40));
      QCOMPARE(cowkit::juce::withRight(r, 30), QRect(10, 20, 20, 40));
      QCOMPARE(cowkit::juce::withRight(r, 5), QRect(5, 20, 0, 40));
      QCOMPARE(cowkit::juce::withTop(r, 30), QRect(10, 30, 30, 30));
      QCOMPARE(cowkit::juce::withBottom(r, 50), QRect(10, 20, 30, 30));
      QCOMPARE(cowkit::juce::withBottom(r, 0), QRect(10, 0, 30, 0));
      QCOMPARE(cowkit::juce::withWidth(r, -3), QRect(10, 20, 0, 40));
      QRect t = r;
      QCOMPARE(cowkit::juce::removeFromTop(t, 15), QRect(10, 20, 30, 15));
      QCOMPARE(t, QRect(10, 35, 30, 25));
      QCOMPARE(cowkit::juce::removeFromBottom(t, 100), QRect(10, 35, 30, 25));
      QCOMPARE(t.height(), 0);
      t = r;
      QCOMPARE(cowkit::juce::removeFromRight(t, 10), QRect(30, 20, 10, 40));
      QCOMPARE(cowkit::juce::removeFromLeft(t, 5), QRect(10, 20, 5, 40));
      QCOMPARE(t, QRect(15, 20, 15, 40));
      QCOMPARE(cowkit::juce::reduced(r, 20), QRect(30, 40, 0, 0));
      QCOMPARE(cowkit::juce::expanded(r, 2, 3), QRect(8, 17, 34, 46));
      QCOMPARE(cowkit::juce::translated(r, -1, 2), QRect(9, 22, 30, 40));
      QCOMPARE(cowkit::juce::getUnion(r, QRect(0, 0, 5, 5)), QRect(0, 0, 40, 60));
      QCOMPARE(cowkit::juce::getUnion(r, QRect(0, 0, 0, 5)), r);
      QCOMPARE(cowkit::juce::getUnion(QRect(), r), r);
    }

    void lineSegmentIsARectangle() {
      QPainterPath path;
      cowkit::juce::addLineSegment(path, QLineF(0, 0, 10, 0), 2.0f);
      QCOMPARE(path.elementCount(), 5);   // four corners, and Qt's line back to the first
      QCOMPARE(path.elementAt(0).type, QPainterPath::MoveToElement);
      QCOMPARE(QPointF(path.elementAt(0)), QPointF(0, 1));
      QCOMPARE(QPointF(path.elementAt(1)), QPointF(0, -1));
      QCOMPARE(QPointF(path.elementAt(2)), QPointF(10, -1));
      QCOMPARE(QPointF(path.elementAt(3)), QPointF(10, 1));
      QCOMPARE(QPointF(path.elementAt(4)), QPointF(0, 1));
    }

    void diagonalLineSegment() {
      QPainterPath path;
      cowkit::juce::addLineSegment(path, QLineF(0, 0, 3, 4), 1.0f);
      // half the thickness to the left of (3, 4) / 5 is (-0.4, 0.3)
      QVERIFY(near(path.elementAt(0).x, -0.4) && near(path.elementAt(0).y, 0.3));
      QVERIFY(near(path.elementAt(2).x, 3.4) && near(path.elementAt(2).y, 3.7));
    }

    void zeroLengthSegmentsKeepTheBounds() {
      QPainterPath path;
      path.setFillRule(Qt::WindingFill);
      cowkit::juce::addLineSegment(path, QLineF(0, 0, 0, 0), 0.2f);
      cowkit::juce::addLineSegment(path, QLineF(1, 1, 1, 1), 0.2f);
      path.moveTo(0.3, 0.4);
      path.lineTo(0.6, 0.4);
      path.lineTo(0.5, 0.6);
      path.closeSubpath();
      QRectF bounds = cowkit::juce::getBounds(path);
      QVERIFY(near(bounds.left(), 0.0) && near(bounds.top(), 0.0));
      QVERIFY(near(bounds.right(), 1.0, 2e-6) && near(bounds.bottom(), 1.0));

      // the corners fill nothing: drawn alone, scaled to 100 x 100, not a pixel
      QPainterPath corners;
      cowkit::juce::addLineSegment(corners, QLineF(0, 0, 0, 0), 0.2f);
      cowkit::juce::addLineSegment(corners, QLineF(1, 1, 1, 1), 0.2f);
      QCOMPARE(filledPixels(QTransform::fromScale(100, 100).map(corners), 101, 101), 0);
    }

    void centredArcIsStraightLines() {
      QPainterPath path;
      cowkit::juce::addCentredArc(path, 0, 0, 1, 1, 0, 0, 3.14159265f, true);
      // the start, 0.05 .. 3.10 (62 points), and the end
      QCOMPARE(path.elementCount(), 64);
      QVERIFY(near(path.elementAt(0).x, 0) && near(path.elementAt(0).y, -1));
      QVERIFY(near(path.elementAt(1).x, std::sin(0.05f), 1e-7));
      QVERIFY(near(path.elementAt(63).x, 0, 1e-6) && near(path.elementAt(63).y, 1, 1e-6));
      for (int i = 0; i < path.elementCount(); ++i)
        QVERIFY(path.elementAt(i).type != QPainterPath::CurveToElement);
    }

    void arcBackwardsAndRotated() {
      QPainterPath path;
      cowkit::juce::addCentredArc(path, 5, 5, 2, 1, 1.5707963f, 1.5707963f, 0.0f, true);
      // rotated a quarter turn: the point at 3 o'clock (7, 5) moves to 6 o'clock (5, 7)
      QVERIFY(near(path.elementAt(0).x, 5, 1e-5) && near(path.elementAt(0).y, 7, 1e-5));
      QVERIFY(near(path.elementAt(path.elementCount() - 1).x, 6, 1e-5));
    }

    void pieSegmentRing() {
      QPainterPath path;
      path.setFillRule(Qt::WindingFill);
      cowkit::juce::addPieSegment(path, 0, 0, 100, 100, 0.0f, 6.2831853f, 0.5f);
      QVERIFY(path.contains(QPointF(50, 10)));    // in the ring
      QVERIFY(!path.contains(QPointF(50, 50)));   // the middle left out
      // straight lines 0.05 radians apart: the widest point falls between two of them
      QRectF bounds = cowkit::juce::getBounds(path);
      QVERIFY(near(bounds.left(), 0, 0.1) && near(bounds.right(), 100, 0.1));
      QVERIFY(bounds.left() >= 0 && bounds.right() <= 100);
    }

    void pieSlice() {
      QPainterPath path;
      path.setFillRule(Qt::WindingFill);
      cowkit::juce::addPieSegment(path, 0, 0, 100, 100, 0.0f, 1.5707963f, 0.0f);
      QVERIFY(path.contains(QPointF(70, 30)));    // the quarter from 12 to 3 o'clock
      QVERIFY(!path.contains(QPointF(30, 30)));
      QVERIFY(!path.contains(QPointF(70, 70)));
    }

    void star() {
      QPainterPath path;
      cowkit::juce::addStar(path, QPointF(0.5, 0.5), 5, 0.2f, 0.4f);
      QCOMPARE(path.elementCount(), 11);   // ten points and the way back
      QVERIFY(near(path.elementAt(0).x, 0.5) && near(path.elementAt(0).y, 0.1));
      QVERIFY(near(path.elementAt(1).x, 0.5 + 0.2 * std::sin(0.6283185f), 1e-6));
    }

    void scaleToFit() {
      QPainterPath path;
      path.moveTo(0, 0);
      path.lineTo(1, 2);
      QTransform t = cowkit::juce::getTransformToScaleToFit(path, QRectF(0, 0, 10, 10), true);
      QCOMPARE(t.map(QPointF(0, 0)), QPointF(2.5, 0));
      QCOMPARE(t.map(QPointF(1, 2)), QPointF(7.5, 10));

      QTransform left = cowkit::juce::getTransformToScaleToFit(path, QRectF(0, 0, 10, 10), true, Qt::AlignLeft);
      QCOMPARE(left.map(QPointF(0, 0)), QPointF(0, 0));
      QTransform right = cowkit::juce::getTransformToScaleToFit(path, QRectF(0, 0, 10, 10), true, Qt::AlignRight);
      QCOMPARE(right.map(QPointF(1, 2)), QPointF(10, 10));

      QTransform stretch = cowkit::juce::getTransformToScaleToFit(path, QRectF(1, 1, 10, 10), false);
      QCOMPARE(stretch.map(QPointF(1, 2)), QPointF(11, 11));

      QCOMPARE(cowkit::juce::getTransformToScaleToFit(QPainterPath(), QRectF(0, 0, 10, 10), true), QTransform());
    }

    void arrowheads() {
      QPainterPath line;
      line.moveTo(0, 0);
      line.lineTo(1, 0);

      QPainterPathStroker stroke;
      stroke.setWidth(0.1);
      stroke.setJoinStyle(Qt::RoundJoin);
      stroke.setCapStyle(Qt::FlatCap);

      QPainterPath arrow;
      cowkit::juce::createStrokeWithArrowheads(stroke, arrow, line, 0.0f, 0.0f, 0.4f, 0.25f);
      QCOMPARE(arrow.fillRule(), Qt::WindingFill);
      QVERIFY(arrow.contains(QPointF(0.95, 0.0)));     // near the tip
      QVERIFY(arrow.contains(QPointF(0.8, 0.15)));     // the head is 0.16 wide here
      QVERIFY(!arrow.contains(QPointF(0.8, 0.17)));
      QVERIFY(arrow.contains(QPointF(0.5, 0.04)));     // the line, 0.05 each side
      QVERIFY(!arrow.contains(QPointF(0.5, 0.06)));
      QVERIFY(!arrow.contains(QPointF(-0.01, 0.0)));   // flat start
      QVERIFY(!arrow.contains(QPointF(1.01, 0.0)));    // nothing past the tip

      stroke.setCapStyle(Qt::RoundCap);
      cowkit::juce::createStrokeWithArrowheads(stroke, arrow, line, 0.0f, 0.0f, 0.4f, 0.25f);
      QVERIFY(arrow.contains(QPointF(-0.03, 0.0)));    // round start
      QVERIFY(!arrow.contains(QPointF(-0.03, 0.04)));
      QVERIFY(!arrow.contains(QPointF(1.01, 0.0)));    // the arrow end has no cap past the tip

      cowkit::juce::createStrokeWithArrowheads(stroke, arrow, line, 0.3f, 0.2f, 0.0f, 0.0f);
      QVERIFY(arrow.contains(QPointF(0.15, 0.1)));     // an arrowhead at the start instead
      QVERIFY(!arrow.contains(QPointF(0.1, 0.1)));     // (0.075 wide at 0.1)
      QVERIFY(!arrow.contains(QPointF(0.9, 0.1)));
    }

    void arrowheadAcrossACorner() {
      // shorter last segment than the arrowhead: the whole segment goes, the tip stays at the end
      QPainterPath line;
      line.moveTo(0, 0);
      line.lineTo(1, 0);
      line.lineTo(1, 0.1);
      QPainterPathStroker stroke;
      stroke.setWidth(0.1);
      stroke.setJoinStyle(Qt::RoundJoin);
      stroke.setCapStyle(Qt::FlatCap);
      QPainterPath arrow;
      cowkit::juce::createStrokeWithArrowheads(stroke, arrow, line, 0.0f, 0.0f, 0.4f, 0.25f);
      QVERIFY(arrow.contains(QPointF(0.99, 0.09)));
      QVERIFY(arrow.contains(QPointF(0.5, 0.0)));
    }
};

int runPathFunctionsTest(int argc, char** argv) {
  PathFunctionsTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "path_functions_test.moc"
