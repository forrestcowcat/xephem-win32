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
// mouse_input_source_test.cpp -- CowKit 0.21.0: JUCE MouseInputSource's unbounded movement and cursor
// (MouseInputSource_qt.h). The platform is replaced: a 1920 x 1080 monitor, and moving the cursor is
// recorded, the next event then coming from where it was put (as the system's would).

#include <cowkit_juce/juce_gui_basics/mouse/MouseInputSource_qt.h>

#include <QMouseEvent>
#include <QObject>
#include <QTest>
#include <QWidget>

#include <vector>

namespace {
  // a component that hands its events through its source, as Vital's do; it records what JUCE's
  // mouseDown / mouseDrag / mouseUp would have been given
  class Component : public QWidget {
    public:
      Component() : source(this) {
        source.monitor_area = [](const QRect&) { return QRect(0, 0, 1920, 1080); };
        source.set_raw_mouse_position = [this](QPointF p) { moved_to.push_back(p); };
        resize(200, 100);
      }

      cowkit::juce::MouseInputSource source;
      std::vector<QPointF> downs, drags, ups, moves;
      std::vector<QPointF> moved_to;
      bool unbounded_on_down = false;

      void press(QPointF global) {
        QMouseEvent e(QEvent::MouseButtonPress, global - origin, global, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        source.handleMousePress(&e, [this](QMouseEvent* j) {
          if (j->type() == QEvent::MouseMove) {
            moves.push_back(j->position());
            return;
          }
          downs.push_back(j->position());
          if (unbounded_on_down) {
            source.hideCursor();
            source.enableUnboundedMouseMovement(true);
          }
        });
      }
      void drag(QPointF global, Qt::MouseButtons buttons = Qt::LeftButton) {
        QMouseEvent e(QEvent::MouseMove, global - origin, global, Qt::NoButton, buttons, Qt::NoModifier);
        source.handleMouseMove(&e, [this](QMouseEvent* j) {
          if (j->buttons() != Qt::NoButton)
            drags.push_back(j->position());
          else
            moves.push_back(j->position());
        });
      }
      void release(QPointF global) {
        QMouseEvent e(QEvent::MouseButtonRelease, global - origin, global, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        source.handleMouseRelease(&e, [this](QMouseEvent* j) { ups.push_back(j->position()); });
      }

      QPointF origin = QPointF(100, 50);
  };
} // namespace

class MouseInputSourceTest : public QObject {
  Q_OBJECT

  private slots:
    // without the unbounded movement the positions are the events' own; a move to the same screen
    // position again is nothing (JUCE's setScreenPos)
    void positionsAsTheyAre() {
      Component c;
      c.press(QPointF(150, 80));
      c.drag(QPointF(160, 85));
      c.drag(QPointF(160, 85));
      c.drag(QPointF(170, 90));
      c.release(QPointF(171, 91));
      QCOMPARE(c.downs.size(), size_t(1));
      QCOMPARE(c.downs[0], QPointF(50, 30));
      // (the source was elsewhere: JUCE's mouseMove to the press's position first)
      QCOMPARE(c.moves.size(), size_t(1));
      QCOMPARE(c.moves[0], QPointF(50, 30));
      QCOMPARE(c.drags.size(), size_t(2));
      QCOMPARE(c.drags[0], QPointF(60, 35));
      QCOMPARE(c.drags[1], QPointF(70, 40));
      QCOMPARE(c.ups.size(), size_t(1));
      QCOMPARE(c.ups[0], QPointF(71, 41));
      QVERIFY(c.moved_to.empty());
      QVERIFY(!c.source.isDragging());
    }

    // turned on while dragging: past the monitor's user area reduced by 2 the cursor goes to the
    // component's centre and the offset keeps the positions going; the cursor is hidden; on the release
    // the unbounded movement is off and the cursor back within the component, its own cursor again
    void unboundedPastTheEdge() {
      Component c;
      c.setCursor(Qt::PointingHandCursor);
      c.unbounded_on_down = true;
      c.press(QPointF(150, 80));
      QVERIFY(c.source.isUnboundedMouseMovementEnabled());
      QCOMPARE(c.cursor().shape(), Qt::BlankCursor);
      c.drag(QPointF(150, 2));                 // inside: 2 is in [2, 1078)
      QVERIFY(c.moved_to.empty());
      c.drag(QPointF(150, 1.5));               // out: to the centre (200, 100), offset (-50, -98.5)
      QCOMPARE(c.moved_to.size(), size_t(1));
      QCOMPARE(c.moved_to[0], QPointF(200, 100));
      QCOMPARE(c.source.unboundedMouseOffset(), QPointF(-50, -98.5));
      QCOMPARE(c.drags.back(), QPointF(50, -48.5));  // (sent before the offset changed, as JUCE)
      c.drag(QPointF(200, 100));               // the system's move to where the cursor was put
      QCOMPARE(c.drags.back(), QPointF(50, -48.5));
      c.drag(QPointF(200, 90));
      QCOMPARE(c.drags.back(), QPointF(50, -58.5));
      QCOMPARE(c.cursor().shape(), Qt::BlankCursor);
      // the component's mouseUp as Vital's DragMagnifyingGlass: normal cursor, off, back where it was pressed
      QMouseEvent e(QEvent::MouseButtonRelease, QPointF(100, 40), QPointF(200, 90), Qt::LeftButton, Qt::NoButton,
                    Qt::NoModifier);
      c.source.handleMouseRelease(&e, [&c](QMouseEvent* j) {
        c.ups.push_back(j->position());
        QVERIFY(!c.source.isDragging());
        c.source.showMouseCursor(QCursor(Qt::ArrowCursor));
        QCOMPARE(c.cursor().shape(), Qt::BlankCursor);   // (still on: none, whatever is asked)
        c.source.enableUnboundedMouseMovement(false);
        c.source.setScreenPosition(QPointF(150, 80));
      });
      QCOMPARE(c.ups.back(), QPointF(50, -58.5));
      QVERIFY(!c.source.isUnboundedMouseMovementEnabled());
      QCOMPARE(c.source.unboundedMouseOffset(), QPointF());
      // (turning it off put the cursor within the component: (200, 90) is in it; then where it was pressed)
      QCOMPARE(c.moved_to.size(), size_t(3));
      QCOMPARE(c.moved_to[1], QPointF(200, 90));
      QCOMPARE(c.moved_to[2], QPointF(150, 80));
      QCOMPARE(c.cursor().shape(), Qt::PointingHandCursor);
    }

    // turning it off puts the cursor within the component's screen bounds (right and bottom edges in)
    void offConstrainsToTheComponent() {
      Component c;
      c.press(QPointF(150, 80));
      c.source.enableUnboundedMouseMovement(true);
      c.drag(QPointF(900, 700));
      c.source.enableUnboundedMouseMovement(false);
      QCOMPARE(c.moved_to.size(), size_t(1));
      QCOMPARE(c.moved_to[0], QPointF(300, 150));
    }

    // only while dragging (JUCE: enable && isDragging())
    void onlyWhileDragging() {
      Component c;
      c.source.enableUnboundedMouseMovement(true);
      QVERIFY(!c.source.isUnboundedMouseMovementEnabled());
      c.press(QPointF(150, 80));
      c.release(QPointF(150, 80));
      c.source.enableUnboundedMouseMovement(true);
      QVERIFY(!c.source.isUnboundedMouseMovementEnabled());
    }

    // kept visible until off screen: the cursor shows until the first time it is put back, and back
    // inside it goes where the unbounded position is, the offset cleared
    void keptVisibleUntilOffscreen() {
      Component c;
      c.press(QPointF(150, 80));
      c.source.enableUnboundedMouseMovement(true, true);
      QVERIFY(c.cursor().shape() != Qt::BlankCursor);
      c.drag(QPointF(1919, 80));               // out (x < 1918 is in)
      QCOMPARE(c.moved_to.back(), QPointF(200, 100));
      QCOMPARE(c.source.unboundedMouseOffset(), QPointF(1719, -20));
      c.drag(QPointF(200, 100));
      QCOMPARE(c.cursor().shape(), Qt::BlankCursor);
      c.drag(QPointF(100, 100));               // unbounded (1819, 80): inside, so the cursor goes there
      QCOMPARE(c.moved_to.back(), QPointF(1819, 80));
      QCOMPARE(c.source.unboundedMouseOffset(), QPointF());
      c.drag(QPointF(1819, 80));
      QVERIFY(c.cursor().shape() != Qt::BlankCursor);
      QCOMPARE(c.drags.back(), QPointF(1719, 30));
    }

    // hideCursor lasts until the next move (JUCE's revealCursor on each move); a secondary button is no event
    void hideUntilTheNextMove() {
      Component c;
      c.source.hideCursor();
      QCOMPARE(c.cursor().shape(), Qt::BlankCursor);
      c.drag(QPointF(150, 80), Qt::NoButton);
      // (its own again: none set, the arrow; Qt keeps WA_SetCursor on a window after unsetCursor)
      QCOMPARE(c.cursor().shape(), Qt::ArrowCursor);
      QCOMPARE(c.moves.size(), size_t(1));
      c.press(QPointF(150, 80));
      QMouseEvent second(QEvent::MouseButtonPress, QPointF(60, 30), QPointF(160, 80), Qt::RightButton,
                         Qt::LeftButton | Qt::RightButton, Qt::NoModifier);
      bool raw = false;
      c.source.handleMousePress(&second, [&raw](QMouseEvent* j) { raw = j->button() == Qt::RightButton; });
      QVERIFY(raw);
      QCOMPARE(c.downs.size(), size_t(1));
      QMouseEvent second_up(QEvent::MouseButtonRelease, QPointF(60, 30), QPointF(160, 80), Qt::RightButton,
                            Qt::LeftButton, Qt::NoModifier);
      c.source.handleMouseRelease(&second_up, [](QMouseEvent*) { });
      QVERIFY(c.source.isDragging());
    }
};

int runMouseInputSourceTest(int argc, char** argv) {
  MouseInputSourceTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "mouse_input_source_test.moc"
