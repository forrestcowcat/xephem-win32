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

// call_out_box_test.cpp -- CowKit 0.23.0: JUCE's CallOutBox (CallOutBox_qt.h) and Path::addBubble.

#include <cowkit_juce/juce_gui_basics/windows/CallOutBox_qt.h>
#include <cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h>
#include <cowkit_juce/juce_graphics/geometry/PathFunctions_qt.h>

#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QObject>
#include <QDropEvent>
#include <QUrl>
#include <QMimeData>
#include <QPointer>
#include <QPushButton>
#include <QTest>
#include <QWheelEvent>
#include <QWidget>

namespace {
  // a widget that counts what reaches it
  class Target : public QWidget {
    public:
      int presses = 0, moves = 0, wheels = 0, releases = 0;
    protected:
      void mousePressEvent(QMouseEvent* e) override { ++presses; e->accept(); }
      void mouseReleaseEvent(QMouseEvent* e) override { ++releases; e->accept(); }
      void mouseMoveEvent(QMouseEvent* e) override { ++moves; e->accept(); }
      void wheelEvent(QWheelEvent* e) override { ++wheels; e->accept(); }
  };

  // a widget that takes drags and logs them
  class DropTarget : public QWidget {
    public:
      QStringList log;
      DropTarget() { setAcceptDrops(true); }
    protected:
      void dragEnterEvent(QDragEnterEvent* e) override { log << "enter"; e->acceptProposedAction(); }
      void dragMoveEvent(QDragMoveEvent* e) override { log << "move"; e->acceptProposedAction(); }
      void dropEvent(QDropEvent* e) override { log << "drop"; e->acceptProposedAction(); }
  };

  void press(QWidget* w, QPointF local) {
    QPointF global = w->mapToGlobal(local);
    QMouseEvent e(QEvent::MouseButtonPress, local, global, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(w, &e);
    QMouseEvent r(QEvent::MouseButtonRelease, local, global, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(w, &r);
  }

  struct Lnf : cowkit::juce::LookAndFeel, cowkit::juce::CallOutBox::LookAndFeelMethods {
    int drawn = 0;
    void drawCallOutBoxBackground(cowkit::juce::CallOutBox&, QPainter&, const QPainterPath&, QImage&) override { ++drawn; }
    int getCallOutBoxBorderSize(const cowkit::juce::CallOutBox&) override { return 12; }
    float getCallOutBoxCornerSize(const cowkit::juce::CallOutBox&) override { return 3.0f; }
  };
}

class CallOutBoxTest : public QObject {
  Q_OBJECT

  private slots:
    void init() {
      cowkit::juce::CallOutBox::foregroundProcessCheck() = [] { return true; };
    }

    // in a parent: the arrow below the area, the box under it within the parent, the content inside the
    // border (JUCE's defaults: border 20); the outline's tip at the target point
    void placedAsJuce() {
      QWidget parent;
      parent.setAttribute(Qt::WA_DontShowOnScreen);
      parent.resize(800, 600);
      parent.show();
      QWidget content;
      content.resize(100, 50);
      cowkit::juce::CallOutBox box(content, QRect(350, 100, 40, 20), &parent);
      QCOMPARE(box.getBorderSize(), 20);
      QCOMPARE(box.getTargetPoint(), QPointF(370, 120));
      QCOMPARE(box.size(), QSize(140, 90));
      // (JUCE: the box's middle on the line below the target, at the border less the arrow (4) further down:
      // 120 + 45 - 4 = 161, so the top is 116; centred on 370)
      QCOMPARE(box.pos(), QPoint(300, 116));
      QCOMPARE(content.pos(), QPoint(20, 20));
      QVERIFY(box.getOutline().contains(QPointF(box.getTargetPoint()) - box.pos() + QPointF(0, 1.5)));
      // (near the parent's bottom, the arrow goes above the area instead)
      box.updatePosition(QRect(350, 560, 40, 20), parent.rect());
      QCOMPARE(box.getTargetPoint(), QPointF(370, 560));
      // (its middle at 560 - (45 - 4) = 519: the top at 474; it reaches 4 pixels past the area's top, as JUCE)
      QCOMPARE(box.pos(), QPoint(300, 474));
    }

    // the content's size is followed (JUCE's childBoundsChanged)
    void followsContent() {
      QWidget parent;
      parent.setAttribute(Qt::WA_DontShowOnScreen);
      parent.resize(800, 600);
      parent.show();
      QWidget content;
      content.resize(100, 50);
      cowkit::juce::CallOutBox box(content, QRect(350, 100, 40, 20), &parent);
      content.resize(200, 80);
      QCOMPARE(box.size(), QSize(240, 120));
    }

    // the look-and-feel's border and corner when it has the methods; it draws
    void lookAndFeelMethods() {
      Lnf lnf;
      QWidget parent;
      parent.setAttribute(Qt::WA_DontShowOnScreen);
      parent.resize(800, 600);
      cowkit::juce::setLookAndFeel(&parent, &lnf);
      parent.show();
      QWidget content;
      content.resize(100, 50);
      cowkit::juce::CallOutBox box(content, QRect(350, 100, 40, 20), &parent);
      QCOMPARE(box.getBorderSize(), 16);   // (at least the arrow size, 16)
      box.setArrowSize(4.0f);
      QCOMPARE(box.getBorderSize(), 12);
      box.repaint();
      QVERIFY(lnf.drawn > 0);
    }

    // a press on something else: the box hides at once, stops being modal, and the press goes on to it;
    // launched, the box and its content are deleted afterwards
    void outsidePressGoesOn() {
      Target target;
      target.setAttribute(Qt::WA_DontShowOnScreen);
      target.resize(400, 300);
      target.show();
      auto content = std::make_unique<QWidget>();
      content->resize(100, 50);
      QPointer<QWidget> content_alive(content.get());
      QPointer<cowkit::juce::CallOutBox> box(&cowkit::juce::CallOutBox::launchAsynchronously(
          std::move(content), QRect(target.mapToGlobal(QPoint(10, 10)), QSize(20, 20)), nullptr));
      QVERIFY(box->isCurrentlyModal() && box->isVisible());
      press(&target, QPointF(300, 250));
      QCOMPARE(target.presses, 1);
      QVERIFY(!box->isVisible() && !box->isCurrentlyModal());
      QTRY_VERIFY(box.isNull() && content_alive.isNull());
    }

    // a press on the area the arrow points to: kept from what was pressed; within 200 ms nothing,
    // afterwards the box is dismissed later (not at once)
    void targetPressConsumed() {
      Target target;
      target.setAttribute(Qt::WA_DontShowOnScreen);
      target.resize(400, 300);
      target.show();
      auto content = std::make_unique<QWidget>();
      content->resize(100, 50);
      QRect area(target.mapToGlobal(QPoint(10, 10)), QSize(20, 20));
      QPointer<cowkit::juce::CallOutBox> box(&cowkit::juce::CallOutBox::launchAsynchronously(std::move(content), area, nullptr));
      press(&target, QPointF(15, 15));
      QCOMPARE(target.presses, 0);
      QCoreApplication::processEvents();
      QVERIFY(box && box->isVisible() && box->isCurrentlyModal());
      QTest::qWait(250);
      press(&target, QPointF(15, 15));
      QCOMPARE(target.presses, 0);
      QVERIFY(box && box->isVisible());
      QTRY_VERIFY(box.isNull());
    }

    // setDismissalMouseClicksAreAlwaysConsumed: any press outside is kept and dismisses later
    void alwaysConsumed() {
      Target target;
      target.setAttribute(Qt::WA_DontShowOnScreen);
      target.resize(400, 300);
      target.show();
      auto content = std::make_unique<QWidget>();
      content->resize(100, 50);
      QPointer<cowkit::juce::CallOutBox> box(&cowkit::juce::CallOutBox::launchAsynchronously(
          std::move(content), QRect(target.mapToGlobal(QPoint(10, 10)), QSize(20, 20)), nullptr));
      box->setDismissalMouseClicksAreAlwaysConsumed(true);
      QTest::qWait(250);
      press(&target, QPointF(300, 250));
      QCOMPARE(target.presses, 0);
      QTRY_VERIFY(box.isNull());
    }

    // a button whose press launches the box: its release still reaches it (JUCE blocks a mouseUp only when
    // its mouseDown was blocked), so it does not stay down; the release of a press made while modal is held
    // back (through the window system, as a real click)
    void releaseOfTheLaunchingPress() {
      QWidget window;
      window.resize(400, 300);
      QPushButton button("launch", &window);
      button.setGeometry(10, 10, 80, 30);
      Target target;
      target.setParent(&window);
      target.setGeometry(200, 150, 150, 100);
      window.show();
      QVERIFY(QTest::qWaitForWindowExposed(&window));
      QPointer<cowkit::juce::CallOutBox> box;
      QObject::connect(&button, &QPushButton::pressed, [&] {
        auto content = std::make_unique<QWidget>();
        content->resize(100, 50);
        box = &cowkit::juce::CallOutBox::launchAsynchronously(std::move(content), QRect(button.mapToGlobal(QPoint(0, 0)),
                                                                                            button.size()), nullptr);
      });
      QTest::mousePress(&button, Qt::LeftButton, Qt::NoModifier, QPoint(40, 15));
      QVERIFY(box && box->isCurrentlyModal() && button.isDown());
      QTest::mouseRelease(&button, Qt::LeftButton, Qt::NoModifier, QPoint(40, 15));
      QVERIFY(!button.isDown());
      QVERIFY(box && box->isCurrentlyModal());
      box->setDismissalMouseClicksAreAlwaysConsumed(true);
      QTest::mousePress(&target, Qt::LeftButton, Qt::NoModifier, QPoint(20, 20));
      QTest::mouseRelease(&target, Qt::LeftButton, Qt::NoModifier, QPoint(20, 20));
      QCOMPARE(target.presses, 0);
      QCOMPARE(target.releases, 0);
      if (box)
        box->dismiss();
      QTRY_VERIFY(box.isNull());
    }

    // 0.24.0: files dragged in from outside while modal (JUCE's ComponentPeer): entering and moving go on; a
    // drop is an input attempt -- elsewhere it dismisses the box and goes on, with the clicks always consumed
    // it is used up (taken, not delivered) and the box dismissed later
    void dropWhileModal() {
      DropTarget target;
      target.setAttribute(Qt::WA_DontShowOnScreen);
      target.resize(400, 300);
      target.show();
      QMimeData mime;
      mime.setUrls({ QUrl::fromLocalFile("/tmp/a.wav") });
      auto content = std::make_unique<QWidget>();
      content->resize(100, 50);
      QPointer<cowkit::juce::CallOutBox> box(&cowkit::juce::CallOutBox::launchAsynchronously(
          std::move(content), QRect(target.mapToGlobal(QPoint(10, 10)), QSize(20, 20)), nullptr));
      QDragEnterEvent enter(QPointF(300, 250), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
      QApplication::sendEvent(&target, &enter);
      QDragMoveEvent move(QPointF(301, 251), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
      QApplication::sendEvent(&target, &move);
      QCOMPARE(target.log, QStringList({ "enter", "move" }));
      QVERIFY(box && box->isCurrentlyModal());
      QDropEvent drop(QPointF(301, 251), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
      QApplication::sendEvent(&target, &drop);
      QCOMPARE(target.log, QStringList({ "enter", "move", "drop" }));
      QVERIFY(!box || !box->isCurrentlyModal());
      QTRY_VERIFY(box.isNull());

      target.log.clear();
      content = std::make_unique<QWidget>();
      content->resize(100, 50);
      box = &cowkit::juce::CallOutBox::launchAsynchronously(
          std::move(content), QRect(target.mapToGlobal(QPoint(10, 10)), QSize(20, 20)), nullptr);
      box->setDismissalMouseClicksAreAlwaysConsumed(true);
      QTest::qWait(250);
      QDropEvent consumed(QPointF(301, 251), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
      consumed.ignore();
      // (Qt delivers a drop only to a widget a drag entered)
      QApplication::sendEvent(&target, &enter);
      target.log.clear();
      QApplication::sendEvent(&target, &consumed);
      QVERIFY(target.log.isEmpty());
      // (taken with the copy action; for a widget Qt's own dispatch then reports whether a widget took it)
      QCOMPARE(consumed.dropAction(), Qt::CopyAction);
      QTRY_VERIFY(box.isNull());
    }

    // while modal the other mouse events for anything else are held back; Escape is an input attempt
    void blockedAndEscape() {
      Target target;
      target.setMouseTracking(true);
      target.setAttribute(Qt::WA_DontShowOnScreen);
      target.resize(400, 300);
      target.show();
      QWidget content;
      content.resize(100, 50);
      cowkit::juce::CallOutBox box(content, QRect(target.mapToGlobal(QPoint(10, 10)), QSize(20, 20)), nullptr);
      box.enterModalState(true);
      QMouseEvent move(QEvent::MouseMove, QPointF(5, 5), target.mapToGlobal(QPointF(5, 5)), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
      QApplication::sendEvent(&target, &move);
      QWheelEvent wheel(QPointF(5, 5), target.mapToGlobal(QPointF(5, 5)), QPoint(), QPoint(0, 120), Qt::NoButton,
                        Qt::NoModifier, Qt::NoScrollPhase, false);
      QApplication::sendEvent(&target, &wheel);
      QCOMPARE(target.moves, 0);
      QCOMPARE(target.wheels, 0);
      QCursor::setPos(target.mapToGlobal(QPoint(300, 250)));
      QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
      QApplication::sendEvent(&box, &escape);
      QVERIFY(!box.isCurrentlyModal() && !box.isVisible());
      QApplication::sendEvent(&target, &move);
      QCOMPARE(target.moves, 1);
    }

    // not the foreground process: launched boxes are dismissed (JUCE's 200 ms timer)
    void notForeground() {
      auto content = std::make_unique<QWidget>();
      content->resize(100, 50);
      QPointer<cowkit::juce::CallOutBox> box(&cowkit::juce::CallOutBox::launchAsynchronously(
          std::move(content), QRect(100, 100, 20, 20), nullptr));
      QTest::qWait(250);
      QVERIFY(box);
      cowkit::juce::CallOutBox::foregroundProcessCheck() = [] { return false; };
      QTRY_VERIFY(box.isNull());
    }

    // inside the box's window but outside the bubble (its corners): an input attempt there
    void outsideTheBubble() {
      QWidget content;
      content.resize(100, 50);
      cowkit::juce::CallOutBox box(content, QRect(400, 100, 20, 20), nullptr);
      box.enterModalState(true);
      QVERIFY(!box.getOutline().contains(QPointF(0.5, box.height() - 0.5)));
      press(&box, QPointF(0.5, box.height() - 0.5));
      QVERIFY(!box.isCurrentlyModal());
    }

    // addBubble: the arrow only on the side the tip is on; none when the tip is inside the body
    void bubble() {
      QPainterPath with_arrow, without;
      cowkit::juce::addBubble(with_arrow, QRectF(20, 20, 100, 50), QRectF(0, 0, 140, 90), QPointF(70, 2), 5.0f, 8.0f);
      cowkit::juce::addBubble(without, QRectF(20, 20, 100, 50), QRectF(0, 0, 140, 90), QPointF(70, 40), 5.0f, 8.0f);
      QVERIFY(with_arrow.contains(QPointF(70, 6)));
      QVERIFY(!without.contains(QPointF(70, 6)));
      QCOMPARE(with_arrow.elementCount(), without.elementCount() + 3);
    }
};

int runCallOutBoxTest(int argc, char** argv) {
  CallOutBoxTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "call_out_box_test.moc"
