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

// ComponentBoundsConstrainerTest (CowKit 0.32.0): JUCE's ComponentBoundsConstrainer and
// ResizableCornerComponent as cowkit::juce's do them -- the numbers are JUCE 6.0.5's (checked against it with
// the not-shipped comparison program of Vital 1.0.6.61: 400,000 random checkBounds and every pixel of the
// corner's hit test for sizes up to 40 x 40, CHANGES there).

#include "cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h"
#include "cowkit_juce/juce_gui_basics/layout/ComponentBoundsConstrainer_qt.h"
#include "cowkit_juce/juce_gui_basics/layout/ResizableCornerComponent_qt.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QTest>
#include <QWidget>

namespace {
  struct CountingConstrainer : cowkit::juce::ComponentBoundsConstrainer {
    int starts = 0;
    int ends = 0;
    void resizeStart() override { ++starts; }
    void resizeEnd() override { ++ends; }
  };

  void send(QWidget* w, QEvent::Type type, QPointF global, Qt::MouseButton button, Qt::MouseButtons buttons) {
    QPointF local = global - QPointF(w->mapToGlobal(QPoint(0, 0)));
    QMouseEvent e(type, local, global, global, button, buttons, Qt::NoModifier);
    QCoreApplication::sendEvent(w, &e);
  }
}

class ComponentBoundsConstrainerTest : public QObject {
  Q_OBJECT

  private slots:
    void checkBoundsAsJuce() {
      cowkit::juce::ComponentBoundsConstrainer constrainer;
      constrainer.setMinimumSize(100, 50);
      constrainer.setFixedAspectRatio(2.0);
      // stretching right and bottom: the old shape wider than the new one keeps the width
      QRect bounds(0, 0, 300, 100);
      constrainer.checkBounds(bounds, QRect(0, 0, 200, 100), QRect(0, 0, 1000, 800), false, false, true, true);
      QCOMPARE(bounds, QRect(0, 0, 300, 150));

      // stretching left: the left edge limited by the largest width, the right edge stays
      cowkit::juce::ComponentBoundsConstrainer limited;
      limited.setSizeLimits(10, 10, 400, 400);
      bounds = QRect(-300, 0, 600, 100);
      limited.checkBounds(bounds, QRect(100, 0, 200, 100), QRect(0, 0, 1000, 800), false, true, false, false);
      QCOMPARE(bounds, QRect(-100, 0, 400, 100));

      // how much must stay on the screen off the top
      cowkit::juce::ComponentBoundsConstrainer onscreen;
      onscreen.setMinimumOnscreenAmounts(20, 0, 0, 0);
      bounds = QRect(0, -500, 300, 100);
      onscreen.checkBounds(bounds, bounds, QRect(0, 0, 1000, 800), false, false, false, false);
      QCOMPARE(bounds, QRect(0, -80, 300, 100));

      // an empty result is left as it is
      cowkit::juce::ComponentBoundsConstrainer plain;
      bounds = QRect(5, 5, 0, 10);
      plain.setFixedAspectRatio(1.0);
      plain.checkBounds(bounds, QRect(), QRect(0, 0, 100, 100), false, false, false, false);
      QCOMPARE(bounds, QRect(5, 5, 0, 10));
    }

    void cornerHitTestAsJuce() {
      cowkit::juce::ResizableCornerComponent corner(nullptr, nullptr);
      cowkit::juce::setBounds(&corner, QRect(0, 0, 18, 18));
      // JUCE: height - height * x / width, less a quarter of the height
      QVERIFY(!corner.hitTest(0, 0));
      QVERIFY(corner.hitTest(17, 17));
      QVERIFY(corner.hitTest(9, 5));
      QVERIFY(!corner.hitTest(9, 4));
      for (int y = 0; y < 18; ++y)
        for (int x = 0; x < 18; ++x)
          QCOMPARE(corner.mask().contains(QPoint(x, y)), corner.hitTest(x, y));
    }

    void cornerDragsAsJuce() {
      QWidget editor;
      cowkit::juce::setBounds(&editor, QRect(0, 0, 400, 300));
      CountingConstrainer constrainer;
      constrainer.setMinimumSize(100, 75);
      constrainer.setFixedAspectRatio(4.0 / 3.0);
      auto* corner = new cowkit::juce::ResizableCornerComponent(&editor, &constrainer);
      corner->setParent(&editor);
      cowkit::juce::setBounds(corner, QRect(382, 282, 18, 18));

      QPointF start = QPointF(corner->mapToGlobal(QPoint(15, 15)));
      send(corner, QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
      QCOMPARE(constrainer.starts, 1);
      // 40 right and 40 down: both edges stretched; the old shape is wider, so the width follows the height
      send(corner, QEvent::MouseMove, start + QPointF(40, 40), Qt::NoButton, Qt::LeftButton);
      QCOMPARE(editor.geometry(), QRect(0, 0, 453, 340));
      // (the distance is from the press on the screen, wherever the corner is now; the old shape, 453 x 340,
      // is narrower than 300 x 200, so the height follows the width)
      send(corner, QEvent::MouseMove, start + QPointF(-100, -100), Qt::NoButton, Qt::LeftButton);
      QCOMPARE(editor.geometry(), QRect(0, 0, 300, 225));
      send(corner, QEvent::MouseButtonRelease, start + QPointF(-100, -100), Qt::LeftButton, Qt::NoButton);
      QCOMPARE(constrainer.ends, 1);
      // a move with no press does nothing
      send(corner, QEvent::MouseMove, start + QPointF(50, 50), Qt::NoButton, Qt::NoButton);
      QCOMPARE(editor.geometry(), QRect(0, 0, 300, 225));
    }
};

int runComponentBoundsConstrainerTest(int argc, char** argv) {
  ComponentBoundsConstrainerTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "component_bounds_constrainer_test.moc"
