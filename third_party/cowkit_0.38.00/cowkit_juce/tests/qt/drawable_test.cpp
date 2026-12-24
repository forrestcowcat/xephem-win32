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

#include <QTest>

#include <cmath>

namespace {
  QPainterPath outline(const char* svg) {
    auto drawable = cowkit::juce::Drawable::createFromImageData(svg, std::strlen(svg));
    return drawable ? drawable->getOutlineAsPath() : QPainterPath();
  }

  bool near(double a, double b, double tolerance = 1e-4) { return std::abs(a - b) <= tolerance; }

  bool boundsAre(const QPainterPath& path, double x, double y, double w, double h, double tolerance = 1e-4) {
    QRectF b = cowkit::juce::getBounds(path);
    bool same = near(b.x(), x, tolerance) && near(b.y(), y, tolerance) &&
                near(b.width(), w, tolerance) && near(b.height(), h, tolerance);
    if (!same)
      qWarning("bounds %g %g %g %g, expected %g %g %g %g", b.x(), b.y(), b.width(), b.height(), x, y, w, h);
    return same;
  }
}

class DrawableTest : public QObject {
  Q_OBJECT
  private slots:
    void notAnSvg() {
      const char png[] = "\x89PNG\r\n\x1a\n";
      QVERIFY(cowkit::juce::Drawable::createFromImageData(png, sizeof(png) - 1) == nullptr);
      const char other[] = "<html><body/></html>";
      QVERIFY(cowkit::juce::Drawable::createFromImageData(other, sizeof(other) - 1) == nullptr);
      QVERIFY(cowkit::juce::Drawable::createFromImageData(nullptr, 0) == nullptr);
    }

    void pathCommands() {
      QPainterPath p = outline("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 20 20'>"
                               "<path d='M0 4h10v10z'/></svg>");
      QCOMPARE(p.fillRule(), Qt::WindingFill);
      QVERIFY(boundsAre(p, 0, 4, 10, 10));
      QVERIFY(p.contains(QPointF(8, 10)));
      QVERIFY(!p.contains(QPointF(2, 12)));
    }

    void relativeAndImplicitLines() {
      // after m, more pairs are lines, relative too
      QPainterPath p = outline("<svg><path d='m 1 1 4 0 0 4 -4 0 z'/></svg>");
      QVERIFY(boundsAre(p, 1, 1, 4, 4));
      QVERIFY(p.contains(QPointF(3, 3)));
    }

    void arcs() {
      QPainterPath p = outline("<svg><path d='M0 10 A10 10 0 0 1 20 10 Z'/></svg>");
      QVERIFY(boundsAre(p, 0, 0, 20, 10, 0.01));   // straight lines 0.05 radians apart
      QVERIFY(p.contains(QPointF(10, 2)));
      QVERIFY(!p.contains(QPointF(1, 1)));
      // the short way round, the other side
      QPainterPath q = outline("<svg><path d='M0 10 A10 10 0 0 0 20 10 Z'/></svg>");
      QVERIFY(q.contains(QPointF(10, 18)));
    }

    void useAndTransforms() {
      QPainterPath p = outline(
          "<svg xmlns='http://www.w3.org/2000/svg' xmlns:xlink='http://www.w3.org/1999/xlink'>"
          "<defs><path id='a' d='M0 0L2 0L2 2L0 2Z'/></defs>"
          "<g transform='translate(10, 20)'><use xlink:href='#a' transform='scale(2)'/></g></svg>");
      QVERIFY(boundsAre(p, 10, 20, 4, 4));
      // defs on their own draw nothing
      QVERIFY(outline("<svg><defs><path id='a' d='M0 0L2 0L2 2Z'/></defs></svg>").isEmpty());
    }

    void transformList() {
      QPainterPath p = outline("<svg><path transform='translate(1 0) rotate(90)' d='M0 0L2 0L2 1Z'/></svg>");
      // rotate first: x along -> y down; then 1 to the right
      QVERIFY(boundsAre(p, 0, 0, 1, 2));
      QPainterPath m = outline("<svg><path transform='matrix(1 0 0 1 5 6)' d='M0 0L1 1L0 1Z'/></svg>");
      QVERIFY(boundsAre(m, 5, 6, 1, 1));
    }

    void strokesGiveTheirOutline() {
      QPainterPath p = outline("<svg><path d='M0 0L10 0' stroke='#000000' stroke-width='2'/></svg>");
      QVERIFY(boundsAre(p, 0, -1, 10, 2));
      QVERIFY(p.contains(QPointF(5, 0.5)));

      // a stroke that cannot be seen: the shape itself
      QPainterPath q = outline("<svg><path d='M0 0L10 0' stroke='#000000' stroke-opacity='0'/></svg>");
      QVERIFY(boundsAre(q, 0, 0, 10, 0));
      QPainterPath n = outline("<svg><path d='M0 0L10 0L10 5Z' stroke='none'/></svg>");
      QVERIFY(boundsAre(n, 0, 0, 10, 5));
      // the stroke given on an enclosing group, and in a style
      QPainterPath g = outline("<svg><g stroke='red' stroke-width='4'><path d='M0 0L10 0'/></g></svg>");
      QVERIFY(boundsAre(g, 0, -2, 10, 4));
      QPainterPath s = outline("<svg><path style='stroke: rgb(1,2,3); stroke-width:2' d='M0 0L10 0'/></svg>");
      QVERIFY(boundsAre(s, 0, -1, 10, 2));
      QPainterPath r = outline("<svg><path d='M0 0L10 0' stroke='black' stroke-width='2' stroke-linecap='round'/></svg>");
      QVERIFY(boundsAre(r, -1, -1, 12, 2, 1e-2));
    }

    void viewBoxPlacement() {
      QPainterPath p = outline("<svg width='100' height='50' viewBox='0 0 10 10' preserveAspectRatio='xMidYMid meet'>"
                               "<path d='M0 0L10 0L10 10L0 10Z'/></svg>");
      QVERIFY(boundsAre(p, 25, 0, 50, 50));
      QPainterPath left = outline("<svg width='100' height='50' viewBox='0 0 10 10' preserveAspectRatio='xMinYMid'>"
                                  "<path d='M0 0L10 0L10 10L0 10Z'/></svg>");
      QVERIFY(boundsAre(left, 0, 0, 50, 50));
      // without preserveAspectRatio the viewBox moves nothing (as JUCE)
      QPainterPath none = outline("<svg width='100' height='50' viewBox='0 0 10 10'>"
                                  "<path d='M0 0L10 0L10 10L0 10Z'/></svg>");
      QVERIFY(boundsAre(none, 0, 0, 10, 10));
    }

    void shapes() {
      QVERIFY(boundsAre(outline("<svg><rect x='1' y='2' width='3' height='4'/></svg>"), 1, 2, 3, 4));
      QVERIFY(boundsAre(outline("<svg><rect x='0' y='0' width='10' height='10' rx='2'/></svg>"), 0, 0, 10, 10));
      QVERIFY(boundsAre(outline("<svg><circle cx='5' cy='5' r='2'/></svg>"), 3, 3, 4, 4));
      QVERIFY(boundsAre(outline("<svg><ellipse cx='5' cy='5' rx='2' ry='1'/></svg>"), 3, 4, 4, 2));
      QVERIFY(boundsAre(outline("<svg><polygon points='0,0 4,0 4,3'/></svg>"), 0, 0, 4, 3));
      QPainterPath line = outline("<svg><line x1='0' y1='0' x2='3' y2='0' stroke='black' stroke-width='2'/></svg>");
      QVERIFY(boundsAre(line, 0, -1, 3, 2));
    }

    void lonePointsWidenTheBounds() {
      // an 'M' with nothing drawn after it still counts for the bounds (Vital's logo), but
      // fills nothing
      QPainterPath p = outline("<svg><path d='M 10,10 L 20,10 L 20,20 Z M 100,50M 30,30 L 40,30 L 40,40 Z M 0,0'/></svg>");
      QVERIFY(boundsAre(p, 0, 0, 100, 50, 1e-5));
      QVERIFY(!p.contains(QPointF(100, 50)) && !p.contains(QPointF(50, 25)));
      QVERIFY(p.contains(QPointF(18, 12)));
      // a stroke leaves them out, as JUCE's
      QPainterPath s = outline("<svg><path d='M 10,10 L 20,10 M 100,50' stroke='black' stroke-width='2'/></svg>");
      QVERIFY(boundsAre(s, 10, 9, 10, 2));
    }

    void units() {
      // 1in is 96 units, as JUCE
      QPainterPath p = outline("<svg><rect x='0' y='0' width='1in' height='10mm'/></svg>");
      QVERIFY(boundsAre(p, 0, 0, 96, 96.0f / 25.4f * 10.0f, 1e-3));
    }
};

int runDrawableTest(int argc, char** argv) {
  DrawableTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "drawable_test.moc"
