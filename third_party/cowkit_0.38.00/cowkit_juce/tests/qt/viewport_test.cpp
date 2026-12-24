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

// ViewportTest (CowKit 0.15.0): JUCE's Viewport and ScrollBar as cowkit::juce::Viewport / cowkit::juce::ScrollBar
// do them -- the numbers below are
// what JUCE 6.0.5's own Viewport gives in the same steps (checked against it with the not-shipped
// comparison program of Vital 1.0.6.30, CHANGES there).

#include "cowkit_juce/juce_gui_basics/layout/ScrollBar_qt.h"
#include "cowkit_juce/juce_gui_basics/layout/Viewport_qt.h"

#include <QCoreApplication>

#include <cmath>

#include <QPointer>
#include <QTest>
#include <QWheelEvent>
#include <QWidget>

#include <string>
#include <vector>

namespace {
  struct LoggingViewport : cowkit::juce::Viewport {
    std::vector<QRect> areas;
    void visibleAreaChanged(const QRect& area) override { areas.push_back(area); }
  };

  QWheelEvent wheel(QPoint angle, Qt::KeyboardModifiers modifiers = Qt::NoModifier) {
    return QWheelEvent(QPointF(1, 1), QPointF(1, 1), QPoint(), angle, Qt::NoButton, modifiers, Qt::NoScrollPhase, false);
  }
}

class ViewportTest : public QObject {
  Q_OBJECT

  private slots:
    void contentClampedAndAreaReported() {
      QWidget top;
      top.setAttribute(Qt::WA_DontShowOnScreen);
      top.resize(400, 400);
      auto viewport = new LoggingViewport();
      viewport->setParent(&top);
      viewport->setGeometry(0, 0, 100, 80);
      top.show();
      auto content = new QWidget();
      content->resize(100, 300);
      viewport->setViewedComponent(content);
      // a 100 x 300 content in 100 x 80: the vertical bar shows (8 wide, LookAndFeel_V4), the content
      // holder is 92 wide
      QVERIFY(!viewport->getVerticalScrollBar().isHidden());
      QVERIFY(viewport->getHorizontalScrollBar().isHidden() == false);   // 100 > 92 now: both
      QCOMPARE(viewport->getViewPosition(), QPoint(0, 0));
      // beyond the end: clamped to 300 - 72
      viewport->setViewPosition(0, 1000);
      QCOMPARE(viewport->getViewPositionY(), 300 - viewport->getMaximumVisibleHeight());
      QCOMPARE(content->y(), -viewport->getViewPositionY());
      QVERIFY(!viewport->areas.empty());
      QCOMPARE(viewport->areas.back().topLeft(), viewport->getViewPosition());
    }

    void contentPutBackWhereTheViewIs() {
      // (Vital's ModulationMatrix sets its content's bounds itself; JUCE puts it back)
      QWidget top;
      top.setAttribute(Qt::WA_DontShowOnScreen);
      top.resize(400, 400);
      auto viewport = new cowkit::juce::Viewport();
      viewport->setParent(&top);
      viewport->setGeometry(0, 0, 100, 80);
      viewport->setScrollBarsShown(false, false, true, false);
      top.show();
      auto content = new QWidget();
      content->resize(100, 300);
      viewport->setViewedComponent(content);
      viewport->setViewPosition(0, 50);
      content->setGeometry(0, 20, 100, 400);
      QCOMPARE(content->pos(), QPoint(0, 0));
      QCOMPARE(viewport->getViewPositionY(), 0);
      QVERIFY(viewport->getVerticalScrollBar().isHidden());
    }

    void wheelAsJuce() {
      QWidget top;
      top.setAttribute(Qt::WA_DontShowOnScreen);
      top.resize(400, 400);
      auto viewport = new cowkit::juce::Viewport();
      viewport->setParent(&top);
      viewport->setGeometry(0, 0, 100, 80);
      viewport->setScrollBarsShown(false, false, true, false);
      top.show();
      auto content = new QWidget();
      content->resize(100, 1000);
      viewport->setViewedComponent(content);

      // one notch down: JUCE's delta 60 / 256, x 14 x 16 = 52.5 -> 52 (roundToInt: halves to even)
      QWheelEvent down = wheel(QPoint(0, -120));
      QCoreApplication::sendEvent(viewport, &down);
      QCOMPARE(viewport->getViewPositionY(), 52);
      QVERIFY(down.isAccepted());
      // with Ctrl: not used, passed on
      QWheelEvent ctrl = wheel(QPoint(0, -120), Qt::ControlModifier);
      QCoreApplication::sendEvent(viewport, &ctrl);
      QCOMPARE(viewport->getViewPositionY(), 52);
      QVERIFY(!ctrl.isAccepted());
      // a tiny turn still moves one pixel
      QWheelEvent tiny = wheel(QPoint(0, -1));
      QCoreApplication::sendEvent(viewport, &tiny);
      QCOMPARE(viewport->getViewPositionY(), 53);
      // horizontal: not allowed here, so not used
      QWheelEvent sideways = wheel(QPoint(-120, 0));
      QCoreApplication::sendEvent(viewport, &sideways);
      QCOMPARE(viewport->getViewPositionX(), 0);
      QVERIFY(!sideways.isAccepted());
    }

    void scrollBarAsJuce() {
      QWidget parent;
      parent.setAttribute(Qt::WA_DontShowOnScreen);
      parent.show();
      auto bar = new cowkit::juce::ScrollBar(true);
      bar->setParent(&parent);
      // JUCE: a new bar is not visible until setVisible (true); then only if it is needed (autoHide)
      QVERIFY(bar->isHidden());
      bar->setVisible(true);
      QVERIFY(bar->isHidden());   // total 0..1, visible 0..1: covers it all
      bar->setRangeLimits(0.0, 100.0, cowkit::juce::dontSendNotification);
      bar->setCurrentRange(10.0, 30.0, cowkit::juce::dontSendNotification);
      QVERIFY(!bar->isHidden());
      QCOMPARE(bar->getCurrentRangeStart(), 10.0);
      // kept inside: a start past the end is moved back
      bar->setCurrentRange(90.0, 30.0, cowkit::juce::dontSendNotification);
      QCOMPARE(bar->getCurrentRangeStart(), 70.0);
      // a visible range longer than the total becomes the total, and the bar hides
      bar->setCurrentRange(5.0, 500.0, cowkit::juce::dontSendNotification);
      QCOMPARE(bar->getCurrentRangeStart(), 0.0);
      QCOMPARE(bar->getCurrentRangeSize(), 100.0);
      QVERIFY(bar->isHidden());
    }

    void scrollBarNotifiesAsynchronously() {
      struct Listener : cowkit::juce::ScrollBar::Listener {
        std::vector<double> starts;
        void scrollBarMoved(cowkit::juce::ScrollBar*, double start) override { starts.push_back(start); }
      } listener;
      cowkit::juce::ScrollBar bar(true);
      bar.addListener(&listener);
      bar.setRangeLimits(0.0, 100.0, cowkit::juce::dontSendNotification);
      bar.setCurrentRange(0.0, 10.0, cowkit::juce::dontSendNotification);
      bar.setCurrentRangeStart(20.0);   // (sendNotificationAsync)
      bar.setCurrentRangeStart(30.0);
      QVERIFY(listener.starts.empty());
      QCoreApplication::processEvents();
      // once, with the latest start
      QCOMPARE(listener.starts, std::vector<double>({ 30.0 }));
      bar.setCurrentRangeStart(40.0, cowkit::juce::sendNotificationSync);
      QCOMPARE(listener.starts, std::vector<double>({ 30.0, 40.0 }));
      // the wheel: 10 x one notch's JUCE delta (60 / 256), x the single step 0.1, up
      QWheelEvent notch = wheel(QPoint(0, 120));
      QCoreApplication::sendEvent(&bar, &notch);
      bar.handleUpdateNowIfNeeded();
      // (within 1e-9: MSVC's /fp:fast and GCC's -ffast-math may round the last bit differently)
      QVERIFY(std::abs(bar.getCurrentRangeStart() - (40.0 - 0.1 * static_cast<double>(10.0f * (60.0f / 256.0f)))) < 1e-9);
    }

    void scrollBarCancelPendingUpdate() {
      // 0.17.0: JUCE's cancelPendingUpdate: the waiting notification is dropped
      struct Listener : cowkit::juce::ScrollBar::Listener {
        std::vector<double> starts;
        void scrollBarMoved(cowkit::juce::ScrollBar*, double start) override { starts.push_back(start); }
      } listener;
      cowkit::juce::ScrollBar bar(true);
      bar.addListener(&listener);
      bar.setRangeLimits(0.0, 100.0, cowkit::juce::dontSendNotification);
      bar.setCurrentRange(0.0, 10.0, cowkit::juce::dontSendNotification);
      bar.setCurrentRangeStart(20.0);
      bar.cancelPendingUpdate();
      QCoreApplication::processEvents();
      QVERIFY(listener.starts.empty());
      bar.handleUpdateNowIfNeeded();
      QVERIFY(listener.starts.empty());
      // triggered again afterwards: delivered
      bar.setCurrentRangeStart(30.0);
      QCoreApplication::processEvents();
      QCOMPARE(listener.starts, std::vector<double>({ 30.0 }));
    }

    void deletesHandedOverContent() {
      QPointer<QWidget> handed;
      {
        cowkit::juce::Viewport viewport;
        QWidget keep;
        viewport.setViewedComponent(&keep, false);
        viewport.setViewedComponent(nullptr);
        QVERIFY(keep.parentWidget() == nullptr);
        auto content = new QWidget();
        handed = content;
        viewport.setViewedComponent(content);
      }
      QVERIFY(handed.isNull());
    }
};

int runViewportTest(int argc, char** argv) {
  ViewportTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "viewport_test.moc"
