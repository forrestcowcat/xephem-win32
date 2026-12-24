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

// SliderTest (CowKit 0.10.0): JUCE's Slider -- value and range, notifications (synchronous, later,
// listeners, the on... functions, drag start and end), the mouse, text, layout. (The comparison with
// JUCE 6.0.5's Slider itself is TESTS.md D1.)

#include "cowkit_juce/juce_gui_basics/widgets/Slider_qt.h"
#include "cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h"
#include "cowkit_juce/juce_gui_basics/components/ComponentColours_qt.h"

#include <QCoreApplication>
#include <QImage>
#include <QPainter>
#include <QMouseEvent>
#include <QObject>
#include <QPointer>
#include <QTest>
#include <QWheelEvent>

#include <memory>
#include <string>
#include <vector>

namespace {
  struct Counting : cowkit::juce::Slider {
    using cowkit::juce::Slider::Slider;
    int changed = 0, starts = 0, ends = 0;
    void valueChanged() override { changed++; }
    void startedDragging() override { starts++; }
    void stoppedDragging() override { ends++; }
  };

  struct Recording : cowkit::juce::Slider::Listener {
    int values = 0, starts = 0, ends = 0;
    std::function<void()> on_value;
    void sliderValueChanged(cowkit::juce::Slider*) override { values++; if (on_value) on_value(); }
    void sliderDragStarted(cowkit::juce::Slider*) override { starts++; }
    void sliderDragEnded(cowkit::juce::Slider*) override { ends++; }
  };

  void mouse(QWidget* widget, QEvent::Type type, QPointF position, Qt::MouseButtons buttons,
             Qt::KeyboardModifiers modifiers = Qt::NoModifier, quint64 time = 1000) {
    QMouseEvent event(type, position, position, position, type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                      buttons, modifiers);
    event.setTimestamp(time);
    QCoreApplication::sendEvent(widget, &event);
  }

  // (0.14.0) a look-and-feel that records the drawing calls Slider::paint makes
  struct DrawingLookAndFeel : cowkit::juce::LookAndFeel, cowkit::juce::Slider::LookAndFeelMethods {
    std::vector<std::string> calls;
    float pos = -1.0f, start = 0.0f, end = 0.0f;
    void drawLinearSlider(QPainter&, int, int, int, int, float slider_pos, float, float,
                          cowkit::juce::Slider::SliderStyle, cowkit::juce::Slider&) override {
      calls.push_back("linear");
      pos = slider_pos;
    }
    void drawRotarySlider(QPainter&, int, int, int, int, float slider_pos, float start_angle, float end_angle,
                          cowkit::juce::Slider&) override {
      calls.push_back("rotary");
      pos = slider_pos;
      start = start_angle;
      end = end_angle;
    }
  };

  // (0.14.0) the JUCE-named mouse hooks, in the order they are called
  struct Hooks : cowkit::juce::Slider {
    std::vector<std::string> calls;
    int resizes = 0;
    void resized() override { Slider::resized(); resizes++; }
    void mouseDown(QMouseEvent* e) override { calls.push_back("down"); Slider::mouseDown(e); }
    void mouseDrag(QMouseEvent* e) override { calls.push_back("drag"); Slider::mouseDrag(e); }
    void mouseUp(QMouseEvent* e) override { calls.push_back("up"); Slider::mouseUp(e); }
    void mouseDoubleClick(QMouseEvent* e) override { calls.push_back("double"); Slider::mouseDoubleClick(e); }
  };
}

class SliderTest : public QObject {
  Q_OBJECT

  private slots:
    void defaults() {
      cowkit::juce::Slider slider;
      QCOMPARE(slider.getSliderStyle(), cowkit::juce::Slider::LinearHorizontal);
      QCOMPARE(slider.getTextBoxPosition(), cowkit::juce::Slider::TextBoxLeft);
      QCOMPARE(slider.getMinimum(), 0.0);
      QCOMPARE(slider.getMaximum(), 10.0);
      QCOMPARE(slider.getValue(), 0.0);
      QCOMPARE(slider.getMouseDragSensitivity(), 250);
      QVERIFY(slider.getSliderSnapsToMousePosition());
      QVERIFY(slider.isScrollWheelEnabled());
      QVERIFY(!slider.isDoubleClickReturnEnabled());
      QCOMPARE(slider.getRotaryParameters().stopAtEnd, true);
    }

    void rangeAndSnapping() {
      cowkit::juce::Slider slider;
      slider.setRange(-1.0, 1.0, 0.25);
      slider.setValue(0.3, cowkit::juce::dontSendNotification);
      QCOMPARE(slider.getValue(), 0.25);
      slider.setValue(7.0, cowkit::juce::dontSendNotification);
      QCOMPARE(slider.getValue(), 1.0);
      slider.setValue(-7.0, cowkit::juce::dontSendNotification);
      QCOMPARE(slider.getValue(), -1.0);
      // a new range keeps the value inside it
      slider.setRange(0.0, 0.5, 0.0);
      QCOMPARE(slider.getValue(), 0.0);
      // decimal places from the interval
      slider.setRange(0.0, 10.0, 0.05);
      QCOMPARE(slider.getNumDecimalPlacesToDisplay(), 2);
      slider.setRange(0.0, 10.0, 1.0);
      QCOMPARE(slider.getNumDecimalPlacesToDisplay(), 0);
      slider.setRange(0.0, 10.0, 0.0);
      QCOMPARE(slider.getNumDecimalPlacesToDisplay(), 7);
    }

    void skew() {
      cowkit::juce::Slider slider;
      slider.setRange(0.0, 100.0);
      slider.setSkewFactorFromMidPoint(10.0);
      QVERIFY(std::abs(slider.proportionOfLengthToValue(0.5) - 10.0) < 1e-9);
      QVERIFY(std::abs(slider.valueToProportionOfLength(10.0) - 0.5) < 1e-9);
      slider.setSkewFactor(2.0, true);
      QCOMPARE(slider.proportionOfLengthToValue(0.5), 50.0);
    }

    void notifications() {
      Counting slider;
      Recording listener;
      int on_value = 0;
      slider.addListener(&listener);
      slider.onValueChange = [&] { on_value++; };
      slider.setValue(1.0, cowkit::juce::sendNotificationSync);
      QCOMPARE(slider.changed, 1);
      QCOMPARE(listener.values, 1);
      QCOMPARE(on_value, 1);
      slider.setValue(1.0, cowkit::juce::sendNotificationSync);   // the same: nothing
      QCOMPARE(slider.changed, 1);
      // later: valueChanged at once, the listeners once when the events are handled
      slider.setValue(2.0);
      slider.setValue(3.0);
      QCOMPARE(slider.changed, 3);
      QCOMPARE(listener.values, 1);
      QCoreApplication::processEvents();
      QCOMPARE(listener.values, 2);
      QCOMPARE(on_value, 2);
      slider.setValue(4.0, cowkit::juce::dontSendNotification);
      QCOMPARE(slider.changed, 3);
      slider.removeListener(&listener);
      slider.setValue(5.0, cowkit::juce::sendNotificationSync);
      QCOMPARE(listener.values, 2);
    }

    void listenerRemovedOrSliderDeletedInCallback() {
      auto slider = std::make_unique<cowkit::juce::Slider>();
      Recording first, second;
      // (0.12.0: the last added is called first, as JUCE's ListenerList)
      first.on_value = [&] { slider->removeListener(&second); };
      slider->addListener(&second);
      slider->addListener(&first);
      slider->setValue(1.0, cowkit::juce::sendNotificationSync);
      // removed before its turn; and as JUCE's iterator, which goes on from the new end of the list,
      // first is called a second time (TESTS 0.12.0 D1 checks this against JUCE)
      QCOMPARE(first.values, 2);
      QCOMPARE(second.values, 0);
      Recording deleting, after;
      cowkit::juce::Slider* raw = new cowkit::juce::Slider;
      deleting.on_value = [&] { delete raw; raw = nullptr; };
      raw->addListener(&after);
      raw->addListener(&deleting);
      raw->setValue(1.0, cowkit::juce::sendNotificationSync);
      QVERIFY(raw == nullptr);
      QCOMPARE(after.values, 0);    // nothing after the slider is gone
    }

    void dragAndNotifications() {
      Counting slider;
      Recording listener;
      slider.addListener(&listener);
      slider.setSliderStyle(cowkit::juce::Slider::RotaryHorizontalVerticalDrag);
      slider.setTextBoxStyle(cowkit::juce::Slider::NoTextBox, true, 0, 0);
      slider.resize(40, 40);
      slider.setRange(0.0, 1.0);
      slider.setMouseDragSensitivity(100);
      slider.setValue(0.5, cowkit::juce::dontSendNotification);
      mouse(&slider, QEvent::MouseButtonPress, QPointF(20, 20), Qt::LeftButton, Qt::NoModifier, 1000);
      QCOMPARE(slider.starts, 1);
      QCOMPARE(listener.starts, 1);
      mouse(&slider, QEvent::MouseMove, QPointF(30, 10), Qt::LeftButton, Qt::NoModifier, 1050);   // +10 right, +10 up
      QCOMPARE(slider.getValue(), 0.7);
      QCOMPARE(listener.values, 1);   // synchronous while dragging
      mouse(&slider, QEvent::MouseButtonRelease, QPointF(30, 10), Qt::NoButton, Qt::NoModifier, 1100);
      QCOMPARE(slider.ends, 1);
      QCOMPARE(listener.ends, 1);
      QCOMPARE(slider.getThumbBeingDragged(), -1);
    }

    void snapsToMouseAndLayoutBeforeShowing() {
      cowkit::juce::Slider slider;
      slider.setSliderStyle(cowkit::juce::Slider::LinearBar);
      slider.setTextBoxStyle(cowkit::juce::Slider::NoTextBox, true, 0, 0);
      slider.resize(102, 20);   // (not shown: no resize event; the slider lays itself out anyway)
      slider.setRange(0.0, 100.0);
      mouse(&slider, QEvent::MouseButtonPress, QPointF(26, 10), Qt::LeftButton);
      QCOMPARE(slider.getValue(), 25.0);   // the bar's region starts at 1 and is 100 long
      mouse(&slider, QEvent::MouseButtonRelease, QPointF(26, 10), Qt::NoButton);
      QCOMPARE(slider.getPositionOfValue(50.0), 51.0f);
    }

    void doubleClickAndAltClick() {
      Counting slider;
      slider.setSliderStyle(cowkit::juce::Slider::RotaryVerticalDrag);
      slider.setRange(0.0, 1.0);
      slider.setDoubleClickReturnValue(true, 0.25);
      slider.setValue(0.8, cowkit::juce::dontSendNotification);
      mouse(&slider, QEvent::MouseButtonDblClick, QPointF(5, 5), Qt::LeftButton);
      // (0.14.0: as JUCE, the double-click comes after the second click's release)
      QCOMPARE(slider.getValue(), 0.8);
      mouse(&slider, QEvent::MouseButtonRelease, QPointF(5, 5), Qt::NoButton);
      QCOMPARE(slider.getValue(), 0.25);
      slider.setValue(0.8, cowkit::juce::dontSendNotification);
      mouse(&slider, QEvent::MouseButtonPress, QPointF(5, 5), Qt::LeftButton, Qt::AltModifier);   // JUCE: Alt-click too
      QCOMPARE(slider.getValue(), 0.25);
      mouse(&slider, QEvent::MouseButtonRelease, QPointF(5, 5), Qt::NoButton);
      // out of the range: no
      slider.setDoubleClickReturnValue(true, 5.0);
      slider.setValue(0.8, cowkit::juce::dontSendNotification);
      mouse(&slider, QEvent::MouseButtonDblClick, QPointF(5, 5), Qt::LeftButton);
      mouse(&slider, QEvent::MouseButtonRelease, QPointF(5, 5), Qt::NoButton);
      QCOMPARE(slider.getValue(), 0.8);
    }

    void wheel() {
      Counting slider;
      slider.setSliderStyle(cowkit::juce::Slider::RotaryVerticalDrag);
      slider.setRange(0.0, 1.0);
      slider.setValue(0.5, cowkit::juce::dontSendNotification);
      QWheelEvent up(QPointF(5, 5), QPointF(5, 5), QPoint(), QPoint(0, 120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
      up.setTimestamp(10);
      QCoreApplication::sendEvent(&slider, &up);
      // a notch: 0.5 * 120 / 256 = 0.234 of the wheel, times 0.15 of the length
      QVERIFY(std::abs(slider.getValue() - (0.5 + 0.15 * 60.0 / 256.0)) < 1e-12);
      QVERIFY(up.isAccepted());
      QCOMPARE(slider.starts, 1);
      QCOMPARE(slider.ends, 1);
      double after_first = slider.getValue();
      QCoreApplication::sendEvent(&slider, &up);   // the same time again: once
      QCOMPARE(slider.getValue(), after_first);
      slider.setScrollWheelEnabled(false);
      QWheelEvent more(QPointF(5, 5), QPointF(5, 5), QPoint(), QPoint(0, 120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
      more.setTimestamp(20);
      QCoreApplication::sendEvent(&slider, &more);
      QVERIFY(!more.isAccepted());   // to the parent
      QCOMPARE(slider.getValue(), after_first);
    }

    void text() {
      cowkit::juce::Slider slider;
      slider.setRange(0.0, 100.0, 0.5);
      QCOMPARE(slider.getTextFromValue(3.26), QString("3.3"));   // (one decimal place, as an ostream writes it)
      slider.setTextValueSuffix(" %");
      QCOMPARE(slider.getTextFromValue(50.0), QString("50.0 %"));
      QCOMPARE(slider.getValueFromText("  +42.5 %"), 42.5);
      QCOMPARE(slider.getValueFromText("-1,5"), -1.0);
      QCOMPARE(slider.getValueFromText("abc"), 0.0);
      slider.setRange(0.0, 100.0, 1.0);
      slider.setTextValueSuffix(QString());
      QCOMPARE(slider.getTextFromValue(2.5), QString("2"));    // JUCE's roundToInt: halves to even
      QCOMPARE(slider.getTextFromValue(3.5), QString("4"));
    }

    void paintCallsTheLookAndFeel() {
      DrawingLookAndFeel look;
      cowkit::juce::Slider slider;
      slider.resize(100, 40);
      cowkit::juce::setLookAndFeel(&slider, &look);
      slider.setRange(0.0, 1.0);
      slider.setValue(0.25, cowkit::juce::dontSendNotification);
      slider.setSliderStyle(cowkit::juce::Slider::RotaryVerticalDrag);
      slider.setRotaryParameters(1.0f, 5.0f, true);
      QImage image(100, 40, QImage::Format_ARGB32_Premultiplied);
      image.fill(Qt::transparent);
      {
        QPainter g(&image);
        slider.paint(g);
      }
      QCOMPARE(look.calls, (std::vector<std::string>{"rotary"}));
      QCOMPARE(look.pos, 0.25f);
      QCOMPARE(look.start, 1.0f);
      QCOMPARE(look.end, 5.0f);

      // a LinearBar: drawLinearSlider, then JUCE's 1-pixel outline in textBoxOutlineColourId
      look.calls.clear();
      slider.setSliderStyle(cowkit::juce::Slider::LinearBar);
      cowkit::juce::setColour(&slider, cowkit::juce::Slider::textBoxOutlineColourId, QColor(255, 0, 0));
      image.fill(Qt::transparent);
      {
        QPainter g(&image);
        slider.paint(g);
      }
      QCOMPARE(look.calls, (std::vector<std::string>{"linear"}));
      QCOMPARE(image.pixel(50, 0), QColor(255, 0, 0).rgba());
      QCOMPARE(qAlpha(image.pixel(50, 20)), 0);

      // a look-and-feel that does not draw sliders: nothing
      cowkit::juce::LookAndFeel plain;
      cowkit::juce::setLookAndFeel(&slider, &plain);
      look.calls.clear();
      {
        QPainter g(&image);
        slider.paint(g);
      }
      QVERIFY(look.calls.empty());
      cowkit::juce::setLookAndFeel(&slider, nullptr);
    }

    void juceMouseHooksAndVirtualResized() {
      Hooks slider;
      slider.setSliderStyle(cowkit::juce::Slider::RotaryVerticalDrag);
      slider.setRange(0.0, 1.0);
      slider.resize(50, 50);
      slider.setAttribute(Qt::WA_DontShowOnScreen, true);
      slider.show();
      QVERIFY(slider.resizes >= 1);
      int resizes = slider.resizes;
      slider.resize(60, 50);
      QCOMPARE(slider.resizes, resizes + 1);

      mouse(&slider, QEvent::MouseButtonPress, QPointF(5, 5), Qt::LeftButton);
      mouse(&slider, QEvent::MouseMove, QPointF(5, 2), Qt::LeftButton);
      mouse(&slider, QEvent::MouseButtonRelease, QPointF(5, 2), Qt::NoButton);
      mouse(&slider, QEvent::MouseButtonDblClick, QPointF(5, 2), Qt::LeftButton);
      mouse(&slider, QEvent::MouseButtonRelease, QPointF(5, 2), Qt::NoButton);
      // (JUCE: the double-click is the second press, and its mouseDoubleClick follows the release)
      QCOMPARE(slider.calls, (std::vector<std::string>{"down", "drag", "up", "down", "up", "double"}));
    }

    void roundToIntIsJuces() {
      QCOMPARE(cowkit::juce::roundToInt(0.5), 0);
      QCOMPARE(cowkit::juce::roundToInt(1.5), 2);
      QCOMPARE(cowkit::juce::roundToInt(-0.5), 0);
      QCOMPARE(cowkit::juce::roundToInt(-1.5), -2);
      QCOMPARE(cowkit::juce::roundToInt(2.49), 2);
      QCOMPARE(cowkit::juce::roundToInt(-2.51), -3);
    }
};

int runSliderTest(int argc, char** argv) {
  SliderTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "slider_test.moc"
