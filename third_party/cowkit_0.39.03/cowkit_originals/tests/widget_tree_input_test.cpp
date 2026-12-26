/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts. WidgetTreeInputQt was first written for
 * his Qt port of Vital (1.0.6.12, RhiWindow) as the port's own code (the original has nothing of
 * it: JUCE did this inside its OpenGLContext); no Vital or JUCE code is used.
 * Needs Qt 6 Widgets (and Qt's private QApplicationPrivate::setActiveWindow, Qt6::WidgetsPrivate).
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

// WidgetTreeInputTest (CowKit 0.8.0): a QWindow's input passed on to a widget tree that is not on the
// screen.

#include "cowkit_originals/input/WidgetTreeInput_qt.h"

#include <QApplication>
#include <QDropEvent>
#include <QElapsedTimer>
#include <QImage>
#include <QMimeData>
#include <QMouseEvent>
#include <QObject>
#include <QTest>
#include <QToolTip>
#include <QWheelEvent>
#include <QWidget>
#include <QWindow>

#include <functional>
#include <memory>

namespace {
  QStringList event_log;

  class Recorder : public QWidget {
    public:
      Recorder(const QString& name, QWidget* parent, QRect bounds, bool accept_mouse = true) :
          QWidget(parent), name_(name), accept_mouse_(accept_mouse) {
        setGeometry(bounds);
      }

    protected:
      void log(const QString& what) { event_log << name_ + ":" + what; }
      void mouse(const char* what, QMouseEvent* e) {
        log(QStringLiteral("%1 %2,%3 %4").arg(what).arg(e->position().x()).arg(e->position().y())
                                         .arg(static_cast<int>(e->buttons())));
        e->setAccepted(accept_mouse_);
      }
      void mousePressEvent(QMouseEvent* e) override { mouse("press", e); }
      void mouseMoveEvent(QMouseEvent* e) override { mouse("move", e); }
      void mouseReleaseEvent(QMouseEvent* e) override { mouse("release", e); }
      void wheelEvent(QWheelEvent* e) override {
        log(QStringLiteral("wheel %1").arg(e->angleDelta().y()));
        e->accept();
      }
      void keyPressEvent(QKeyEvent* e) override {
        log(QStringLiteral("key %1 %2").arg(e->text()).arg(hasFocus() ? "focus" : "nofocus"));
        e->accept();
      }
      void focusInEvent(QFocusEvent*) override { log("focusin"); }
      void enterEvent(QEnterEvent* e) override {
        log(QStringLiteral("enter %1,%2").arg(e->position().x()).arg(e->position().y()));
      }
      void leaveEvent(QEvent*) override { log("leave"); }

      void dragEnterEvent(QDragEnterEvent* e) override {
        log("dragenter");
        e->acceptProposedAction();
      }
      void dragMoveEvent(QDragMoveEvent* e) override {
        log(QStringLiteral("dragmove %1,%2").arg(e->position().x()).arg(e->position().y()));
        e->acceptProposedAction();
      }
      void dropEvent(QDropEvent* e) override {
        log("drop " + e->mimeData()->text());
        e->acceptProposedAction();
      }

    private:
      QString name_;
      bool accept_mouse_;
  };

  // A window that draws nothing and passes its input on, as a window that draws the tree would.
  class InputWindow : public QWindow {
    public:
      explicit InputWindow(QWidget* content) : input_(this, content) {
        setSurfaceType(QSurface::RasterSurface);
        resize(content->size());
      }
      cowkit::originals::WidgetTreeInputQt& input() { return input_; }
      QObject* focusObject() const override {
        QObject* focus = input_.focusObject();
        return focus ? focus : QWindow::focusObject();
      }

    protected:
      bool event(QEvent* event) override {
        if (input_.handleEvent(event))
          return true;
        return QWindow::event(event);
      }

    private:
      cowkit::originals::WidgetTreeInputQt input_;
  };

  // (0.37.3) counts its paintEvents
  class PaintCounter : public QWidget {
    public:
      PaintCounter(QWidget* parent, QRect bounds) : QWidget(parent) { setGeometry(bounds); }
      int paints = 0;

    protected:
      void paintEvent(QPaintEvent*) override { ++paints; }
  };

  struct Scene {
    QWidget top;
    Recorder* a;
    Recorder* b;
    Recorder* parent;
    Recorder* child;
    Recorder* ignoring;
    Recorder* disabled;
    Recorder* focus;
    Recorder* tip;
    Recorder* hand;
    Recorder* dropper;
    Recorder* doomed;
    std::unique_ptr<InputWindow> window;

    Scene() {
      top.resize(400, 300);
      a = new Recorder("a", &top, QRect(10, 10, 50, 50));
      b = new Recorder("b", &top, QRect(100, 10, 50, 50));
      parent = new Recorder("parent", &top, QRect(200, 10, 100, 100));
      child = new Recorder("child", parent, QRect(20, 20, 40, 40));
      child->setMouseTracking(true);
      ignoring = new Recorder("ignoring", parent, QRect(60, 60, 30, 30), false);
      disabled = new Recorder("disabled", parent, QRect(5, 70, 20, 20));
      disabled->setEnabled(false);
      focus = new Recorder("focus", &top, QRect(10, 120, 50, 50));
      focus->setFocusPolicy(Qt::ClickFocus);
      tip = new Recorder("tip", &top, QRect(100, 120, 50, 50));
      tip->setToolTip("CowKit tooltip");
      hand = new Recorder("hand", &top, QRect(200, 150, 50, 50));
      hand->setCursor(Qt::PointingHandCursor);
      dropper = new Recorder("dropper", &top, QRect(10, 200, 80, 80));
      dropper->setAcceptDrops(true);
      doomed = new Recorder("doomed", &top, QRect(300, 200, 50, 50));
      window = std::make_unique<InputWindow>(&top);
      window->show();
      // (what showing the window brings -- the offscreen platform sends an Enter -- is handled
      // before the test's own events)
      QTest::qWait(50);
      event_log.clear();
    }

    void mouse(QEvent::Type type, QPointF position, Qt::MouseButton button, Qt::MouseButtons buttons) {
      QMouseEvent event(type, position, position, window->mapToGlobal(position), button, buttons, Qt::NoModifier);
      QCoreApplication::sendEvent(window.get(), &event);
    }
  };

  bool waitFor(const std::function<bool()>& condition, int timeout_ms) {
    QElapsedTimer timer;
    timer.start();
    while (!condition()) {
      if (timer.elapsed() > timeout_ms)
        return false;
      QTest::qWait(5);
    }
    return true;
  }

  const Qt::MouseButton kLeft = Qt::LeftButton;
}

class WidgetTreeInputTest : public QObject {
  Q_OBJECT

  private slots:
    void treeIsShownOffScreen() {
      Scene scene;
      QVERIFY(scene.top.testAttribute(Qt::WA_DontShowOnScreen));
      QVERIFY(scene.child->isVisible());
      QCOMPARE(scene.top.childAt(230, 40), scene.child);
    }

    void pressedWidgetGetsTheDrag() {
      Scene scene;
      scene.mouse(QEvent::MouseMove, QPointF(20, 20), Qt::NoButton, Qt::NoButton);
      scene.mouse(QEvent::MouseButtonPress, QPointF(20, 20), kLeft, kLeft);
      scene.mouse(QEvent::MouseMove, QPointF(120, 30), Qt::NoButton, kLeft);
      scene.mouse(QEvent::MouseButtonRelease, QPointF(120, 30), kLeft, Qt::NoButton);
      QCOMPARE(event_log, QStringList({ "a:enter 10,10", "a:press 10,10 1", "a:move 110,20 1", "a:release 110,20 0",
                                        "a:leave", "b:enter 20,20" }));
    }

    void enterLeaveOrderAndTracking() {
      Scene scene;
      scene.mouse(QEvent::MouseMove, QPointF(120, 30), Qt::NoButton, Qt::NoButton);
      event_log.clear();
      scene.mouse(QEvent::MouseMove, QPointF(230, 40), Qt::NoButton, Qt::NoButton);
      scene.mouse(QEvent::MouseMove, QPointF(232, 42), Qt::NoButton, Qt::NoButton);
      QCOMPARE(event_log, QStringList({ "b:leave", "parent:enter 30,30", "child:enter 10,10", "child:move 10,10 0",
                                        "child:move 12,12 0" }));
      QVERIFY(scene.child->underMouse() && scene.parent->underMouse() && !scene.b->underMouse());
      event_log.clear();
      QEvent leave(QEvent::Leave);
      QCoreApplication::sendEvent(scene.window.get(), &leave);
      QCOMPARE(event_log, QStringList({ "child:leave", "parent:leave" }));
    }

    void propagationAndDisabled() {
      Scene scene;
      scene.mouse(QEvent::MouseButtonPress, QPointF(275, 75), kLeft, kLeft);
      scene.mouse(QEvent::MouseButtonRelease, QPointF(275, 75), kLeft, Qt::NoButton);
      QVERIFY(event_log.contains("ignoring:press 15,5 1"));
      QVERIFY(event_log.contains("parent:press 75,65 1"));
      event_log.clear();
      scene.mouse(QEvent::MouseButtonPress, QPointF(210, 85), kLeft, kLeft);
      scene.mouse(QEvent::MouseButtonRelease, QPointF(210, 85), kLeft, Qt::NoButton);
      QVERIFY(!event_log.join(" ").contains("disabled:press"));
      QVERIFY(event_log.contains("parent:press 10,75 1"));
    }

    void wheel() {
      Scene scene;
      QWheelEvent wheel(QPointF(120, 30), scene.window->mapToGlobal(QPointF(120, 30)), QPoint(), QPoint(0, 120),
                        Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
      QCoreApplication::sendEvent(scene.window.get(), &wheel);
      QVERIFY(event_log.contains("b:wheel 120"));
    }

    void clickFocusAndKeys() {
      Scene scene;
      scene.window->requestActivate();
      waitFor([&] { return QGuiApplication::focusWindow() == scene.window.get(); }, 2000);
      scene.mouse(QEvent::MouseButtonPress, QPointF(30, 140), kLeft, kLeft);
      scene.mouse(QEvent::MouseButtonRelease, QPointF(30, 140), kLeft, Qt::NoButton);
      QVERIFY(waitFor([&] { return scene.focus->hasFocus(); }, 2000));
      QKeyEvent key(QEvent::KeyPress, Qt::Key_C, Qt::NoModifier, "c");
      QCoreApplication::sendEvent(scene.window.get(), &key);
      QVERIFY(event_log.contains("focus:focusin"));
      QVERIFY(event_log.contains("focus:key c focus"));
      QCOMPARE(QApplication::focusWidget(), scene.focus);
      QCOMPARE(scene.window->focusObject(), scene.focus);
    }

    void toolTip() {
      Scene scene;
      scene.mouse(QEvent::MouseMove, QPointF(120, 140), Qt::NoButton, Qt::NoButton);
      QVERIFY(waitFor([] { return QToolTip::isVisible(); }, 3000));
      QCOMPARE(QToolTip::text(), QString("CowKit tooltip"));
      scene.mouse(QEvent::MouseButtonPress, QPointF(120, 140), kLeft, kLeft);
      QVERIFY(waitFor([] { return !QToolTip::isVisible(); }, 2000));
      scene.mouse(QEvent::MouseButtonRelease, QPointF(120, 140), kLeft, Qt::NoButton);
    }

    void cursor() {
      Scene scene;
      scene.mouse(QEvent::MouseMove, QPointF(220, 170), Qt::NoButton, Qt::NoButton);
      QCOMPARE(scene.window->cursor().shape(), Qt::PointingHandCursor);
      scene.mouse(QEvent::MouseMove, QPointF(120, 30), Qt::NoButton, Qt::NoButton);
      QCOMPARE(scene.window->cursor().shape(), Qt::ArrowCursor);
      scene.mouse(QEvent::MouseMove, QPointF(220, 170), Qt::NoButton, Qt::NoButton);
      scene.mouse(QEvent::MouseButtonPress, QPointF(220, 170), kLeft, kLeft);
      scene.mouse(QEvent::MouseMove, QPointF(120, 30), Qt::NoButton, kLeft);
      QCOMPARE(scene.window->cursor().shape(), Qt::PointingHandCursor);
      scene.mouse(QEvent::MouseButtonRelease, QPointF(120, 30), kLeft, Qt::NoButton);
      QCOMPARE(scene.window->cursor().shape(), Qt::ArrowCursor);
    }

    void dragAndDrop() {
      Scene scene;
      QMimeData mime;
      mime.setText("preset.vital");
      QDragEnterEvent enter(QPointF(30, 220), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
      QCoreApplication::sendEvent(scene.window.get(), &enter);
      QDragMoveEvent move(QPointF(40, 230), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
      QCoreApplication::sendEvent(scene.window.get(), &move);
      QDropEvent drop(QPointF(40, 230), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
      QCoreApplication::sendEvent(scene.window.get(), &drop);
      QDragEnterEvent elsewhere(QPointF(120, 30), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
      QCoreApplication::sendEvent(scene.window.get(), &elsewhere);
      QVERIFY(enter.isAccepted());
      QVERIFY(drop.isAccepted());
      QVERIFY(!elsewhere.isAccepted());
      QCOMPARE(event_log, QStringList({ "dropper:dragenter", "dropper:dragmove 30,30", "dropper:drop preset.vital" }));
    }

    // 0.37.3: setComponentPaintingEnabled(false) -- Qt no longer paints the tree when a widget changes
    // (JUCE's OpenGLContext::setComponentPaintingEnabled); QWidget::render still paints it.
    void componentPaintingOff() {
      Scene scene;
      PaintCounter* counter = new PaintCounter(&scene.top, QRect(300, 10, 40, 40));
      counter->show();
      QTest::qWait(50);
      QVERIFY(scene.window->input().isComponentPaintingEnabled());
      counter->paints = 0;
      counter->update();
      QVERIFY(waitFor([&]() { return counter->paints > 0; }, 1000));   // on (the default): Qt paints it

      scene.window->input().setComponentPaintingEnabled(false);
      QTest::qWait(50);
      counter->paints = 0;
      counter->update();
      scene.top.update();
      QTest::qWait(200);
      QCOMPARE(counter->paints, 0);

      QImage image(counter->size(), QImage::Format_ARGB32_Premultiplied);
      counter->render(&image);
      QCOMPARE(counter->paints, 1);

      scene.window->input().setComponentPaintingEnabled(true);    // on again: what was waiting is painted
      QVERIFY(waitFor([&]() { return counter->paints > 1; }, 1000));
    }

    void deletedWhilePressed() {
      Scene scene;
      scene.mouse(QEvent::MouseButtonPress, QPointF(320, 220), kLeft, kLeft);
      delete scene.doomed;
      scene.mouse(QEvent::MouseMove, QPointF(330, 230), Qt::NoButton, kLeft);
      scene.mouse(QEvent::MouseButtonRelease, QPointF(330, 230), kLeft, Qt::NoButton);
      event_log.clear();
      scene.mouse(QEvent::MouseMove, QPointF(20, 20), Qt::NoButton, Qt::NoButton);
      QVERIFY(event_log.contains("a:enter 10,10"));
    }
};

int runWidgetTreeInputTest(int argc, char** argv) {
  WidgetTreeInputTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "widget_tree_input_test.moc"
