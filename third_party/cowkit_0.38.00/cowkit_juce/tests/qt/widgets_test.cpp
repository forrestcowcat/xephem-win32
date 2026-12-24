/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file uses only the C++ standard library.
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

#include "cowkit_juce/juce_gui_basics/widgets/ComboBox_qt.h"
#include "cowkit_juce/juce_gui_basics/widgets/Label_qt.h"
#include "cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_V4_qt.h"
#include "cowkit_juce/juce_gui_basics/components/ComponentColours_qt.h"
#include "cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h"
#include "cowkit_juce/juce_graphics/colour/ColourFunctions_qt.h"
#include "cowkit_juce/juce_graphics/contexts/GraphicsFunctions_qt.h"
#include "cowkit_juce/juce_graphics/fonts/GlyphArrangement_qt.h"

#include <QImage>
#include <QObject>
#include <QPainter>
#include <QTest>
#include <QWheelEvent>
#include <cstdlib>

using namespace cowkit::juce;

// 0.36.0: Label, ComboBox, LookAndFeel_V4, fillCheckerBoard, withMultipliedSaturation, isColourChangeEvent. (Their
// behaviour against JUCE 6.0.5 is compared in the AudioDeviceSelectorComponent comparison and a pixel comparison,
// not shipped; these are the rules, one by one.)
class WidgetsTest : public QObject {
  Q_OBJECT

  private slots:
    // 0.37.4: attaching a label opens no window of its own (it was shown before it had a parent: Vital's
    // About section, a small window flashing at start -- Forrest, 2026-12-23)
    void labelAttachedOpensNoWindow() {
      struct ShownWindows : QObject {
        int shown = 0;
        bool eventFilter(QObject* watched, QEvent* event) override {
          // (the widget's own event: the label is still 0 x 0 then, and only Windows gives that a window of
          // the system's; elsewhere Qt marks it shown and opens nothing)
          if (event->type() == QEvent::Show && watched->isWidgetType() && static_cast<QWidget*>(watched)->isWindow())
            ++shown;
          return QObject::eventFilter(watched, event);
        }
      } windows;
      QWidget parent;
      parent.resize(400, 300);
      QWidget owner(&parent);
      owner.setVisible(true);          // (as addAndMakeVisible: shown in a parent that is not on the screen)
      QWidget free_owner;              // no parent yet
      qApp->installEventFilter(&windows);
      Label label(QString(), "Output:");
      label.attachToComponent(&owner, true);
      Label waiting(QString(), "Input:");
      waiting.attachToComponent(&free_owner, true);
      free_owner.setParent(&parent);
      free_owner.setVisible(true);
      qApp->removeEventFilter(&windows);
      QCOMPARE(windows.shown, 0);
      QVERIFY(!label.isHidden());
      QCOMPARE(waiting.parentWidget(), &parent);
      QVERIFY(!waiting.isHidden());
    }

    void labelAttached() {
      QWidget parent;
      parent.resize(400, 300);
      QWidget owner(&parent);
      setBounds(&owner, QRect(150, 40, 200, 24));
      LookAndFeel_V4 look_and_feel;
      setLookAndFeel(&parent, &look_and_feel);
      Label label(QString(), "Output:");
      label.attachToComponent(&owner, true);
      QCOMPARE(label.parentWidget(), &parent);
      int width = roundToInt(getStringWidthFloat(label.getFont(), "Output:") + 0.5f) + 10;
      QCOMPARE(label.geometry(), QRect(150 - width, 40, width, 24));
      // it follows the owner
      setBounds(&owner, QRect(160, 70, 100, 30));
      QCOMPARE(label.geometry(), QRect(160 - width, 70, width, 30));
      // at most the owner's x
      setBounds(&owner, QRect(20, 70, 100, 30));
      QCOMPARE(label.geometry(), QRect(0, 70, 20, 30));
      // a longer text: wider
      setBounds(&owner, QRect(300, 70, 50, 30));
      label.setText("Audio buffer size:", dontSendNotification);
      int longer = roundToInt(getStringWidthFloat(label.getFont(), "Audio buffer size:") + 0.5f) + 10;
      QCOMPARE(label.width(), longer);
      // the owner's own visibility
      owner.setVisible(false);
      QVERIFY(label.isHidden());
      owner.setVisible(true);
      QVERIFY(!label.isHidden());
      // above: border + 6 + the font's height
      Label above(QString(), "Above");
      above.attachToComponent(&owner, false);
      int height = 1 + 1 + 6 + roundToInt(getHeight(above.getFont()) + 0.5f);
      QCOMPARE(above.geometry(), QRect(300, 70 - height, 50, height));
      // the owner deleted: no longer attached
      {
        auto* gone = new QWidget(&parent);
        Label left(QString(), "x");
        left.attachToComponent(gone, true);
        QVERIFY(left.getAttachedComponent() == gone);
        delete gone;
        QVERIFY(left.getAttachedComponent() == nullptr);
      }
      // text notification: at once, only when asked for
      int changes = 0;
      label.onTextChange = [&changes] { ++changes; };
      label.setText("a", dontSendNotification);
      label.setText("b", sendNotification);
      label.setText("b", sendNotification);
      QCOMPARE(changes, 1);
    }

    void comboBoxItemsAndText() {
      ComboBox box;
      box.addItem("One", 1);
      box.addItem("", 2);        // (not added: no text)
      box.addItem("Zero", 0);    // (not added: id 0)
      box.addSeparator();
      box.addItem("Two", 2);
      box.addItem("None", -1);
      QCOMPARE(box.getNumItems(), 3);
      QCOMPARE(box.getItemText(1), QString("Two"));
      QCOMPARE(box.getItemId(2), -1);
      QCOMPARE(box.getSelectedId(), 0);
      QCOMPARE(box.getText(), QString());

      int changes = 0;
      box.onChange = [&changes] { ++changes; };
      box.setSelectedId(2, dontSendNotification);
      QCOMPARE(box.getText(), QString("Two"));
      QCOMPARE(box.getSelectedId(), 2);
      QCOMPARE(changes, 0);
      // a notification: later, one for several changes
      box.setSelectedId(1);
      box.setSelectedId(-1);
      QCOMPARE(changes, 0);
      QCoreApplication::processEvents();
      QCOMPARE(changes, 1);
      // the same again: nothing
      box.setSelectedId(-1);
      QCoreApplication::processEvents();
      QCOMPARE(changes, 1);
      // sync
      box.setSelectedId(1, sendNotificationSync);
      QCOMPARE(changes, 2);
      // setText: the item with the text, else the text with no item
      box.setText("Two", dontSendNotification);
      QCOMPARE(box.getSelectedId(), 2);
      box.setText("Something", dontSendNotification);
      QCOMPARE(box.getSelectedId(), 0);
      QCOMPARE(box.getText(), QString("Something"));
      // an id that is not there: an empty text
      box.setSelectedId(77, dontSendNotification);
      QCOMPARE(box.getText(), QString());
      QCOMPARE(box.getSelectedId(), 0);
      // a choice in the list
      box.setSelectedId(1, dontSendNotification);
      emit box.activated(box.findText("Two"));
      QCoreApplication::processEvents();
      QCOMPARE(box.getSelectedId(), 2);
      QCOMPARE(changes, 3);
      // keys: down / up one item (with a notification)
      QTest::keyClick(&box, Qt::Key_Down);
      QCOMPARE(box.getSelectedId(), -1);
      QTest::keyClick(&box, Qt::Key_Down);
      QCOMPARE(box.getSelectedId(), -1);
      QTest::keyClick(&box, Qt::Key_Up);
      QCOMPARE(box.getSelectedId(), 2);
      // clear: no items, an empty text
      box.clear(dontSendNotification);
      QCOMPARE(box.getNumItems(), 0);
      QCOMPARE(box.getText(), QString());
      // the wheel is not taken
      QWheelEvent wheel(QPointF(5, 5), QPointF(5, 5), QPoint(), QPoint(0, 120), Qt::NoButton, Qt::NoModifier,
                        Qt::NoScrollPhase, false);
      QCoreApplication::sendEvent(&box, &wheel);
      QVERIFY(!wheel.isAccepted());
    }

    void comboBoxLabelAndColours() {
      LookAndFeel_V4 look_and_feel;
      ComboBox box;
      setLookAndFeel(&box, &look_and_feel);
      setBounds(&box, QRect(0, 0, 200, 24));
      Label* label = nullptr;
      for (QWidget* w : box.findChildren<QWidget*>())
        if (auto* l = dynamic_cast<Label*>(w)) label = l;
      QVERIFY(label != nullptr);
      // V4: the text box less 30 at the right, the font at most 16, 0.85 of the height
      QCOMPARE(label->geometry(), QRect(1, 1, 170, 22));
      QVERIFY(std::abs(getHeight(label->getFont()) - std::min(16.0f, 24 * 0.85f)) < 0.01f);
      QVERIFY(label->testAttribute(Qt::WA_TransparentForMouseEvents));
      // the box's text colour goes to its label when the box's colours change
      QCOMPARE(findColour(label, Label::textColourId), QColor(255, 255, 255));
      setColour(&box, ComboBox::textColourId, QColor(10, 20, 30));
      QCOMPARE(findColour(label, Label::textColourId), QColor(10, 20, 30));
      QCOMPARE(findColour(label, Label::backgroundColourId).alpha(), 0);
    }

    void lookAndFeelV4() {
      LookAndFeel_V4 look_and_feel;
      // JUCE's dark scheme
      QCOMPARE(look_and_feel.findColour(TextButton::buttonColourId), QColor::fromRgba(0xff263238));
      QCOMPARE(look_and_feel.findColour(ComboBox::outlineColourId), QColor::fromRgba(0xff8e989b));
      QCOMPARE(look_and_feel.findColour(ToggleButton::tickDisabledColourId).alpha(), 128);
      TextButton button("Test");
      QVERIFY(std::abs(getHeight(look_and_feel.getTextButtonFont(button, 24)) - 14.4f) < 0.01f);
      QVERIFY(std::abs(getHeight(look_and_feel.getTextButtonFont(button, 40)) - 16.0f) < 0.01f);
      QCOMPARE(look_and_feel.getTextButtonWidthToFitText(button, 24),
               getStringWidth(look_and_feel.getTextButtonFont(button, 24), "Test") + 24);
      ToggleButton toggle("A toggle");
      setBounds(&toggle, QRect(0, 0, 10, 20));
      look_and_feel.changeToggleButtonWidthToFitText(toggle);
      QFont font = withHeight(QFont(), 15.0f);
      // (0.36.2: within a pixel -- the tick's width is 15 x 1.1 = 16.5 or a hair over it, rounded as JUCE rounds
      // (half to even): 16 under MSVC's /fp:fast, 17 under GCC; JUCE's own arithmetic either way)
      QVERIFY(std::abs(toggle.width() - (getStringWidth(font, "A toggle") + 17 + 14)) <= 1);
      // the tick is in the box
      QRectF tick = look_and_feel.getTickShape(1.0f).boundingRect();
      QVERIFY(tick.left() >= -1e-6 && tick.top() >= -1e-6 && tick.right() <= 1.0 + 1e-6 && tick.bottom() <= 1.0 + 1e-6);
      // a label draws its background and text in its colours
      Label label(QString(), "W");
      setLookAndFeel(&label, &look_and_feel);   // (V4's outline: transparent)
      setBounds(&label, QRect(0, 0, 40, 30));
      setColour(&label, Label::backgroundColourId, QColor(0, 0, 255));
      setColour(&label, Label::textColourId, QColor(255, 0, 0));
      QImage image(40, 30, QImage::Format_ARGB32_Premultiplied);
      image.fill(0);
      {
        QPainter g(&image);
        look_and_feel.drawLabel(g, label);
      }
      QCOMPARE(image.pixel(39, 29), qRgb(0, 0, 255));
      bool red = false;
      for (int y = 0; y < 30; ++y)
        for (int x = 0; x < 40; ++x)
          red = red || qRed(image.pixel(x, y)) > 200;
      QVERIFY(red);
    }

    void checkerBoardAndColours() {
      QImage image(60, 50, QImage::Format_ARGB32_Premultiplied);
      image.fill(0);
      {
        QPainter g(&image);
        // (the area from 5, 5: the squares counted from its corner)
        fillCheckerBoard(g, QRectF(5, 5, 50, 40), 20.0f, 20.0f, QColor(255, 0, 0), QColor(0, 0, 255));
      }
      QCOMPARE(image.pixel(2, 2), qRgba(0, 0, 0, 0));
      QCOMPARE(image.pixel(10, 10), qRgb(255, 0, 0));
      QCOMPARE(image.pixel(30, 10), qRgb(0, 0, 255));
      // (the squares' edges at 25 and 45: from the area's corner, not from 0)
      QCOMPARE(image.pixel(22, 10), qRgb(255, 0, 0));
      QCOMPARE(image.pixel(27, 10), qRgb(0, 0, 255));
      QCOMPARE(image.pixel(10, 30), qRgb(0, 0, 255));
      QCOMPARE(image.pixel(30, 30), qRgb(255, 0, 0));
      QCOMPARE(image.pixel(56, 30), qRgba(0, 0, 0, 0));
      // one colour: one fill
      image.fill(0);
      {
        QPainter g(&image);
        fillCheckerBoard(g, QRectF(0, 0, 60, 50), 20.0f, 20.0f, QColor(0, 255, 0), QColor(0, 255, 0));
      }
      QCOMPARE(image.pixel(30, 30), qRgb(0, 255, 0));

      // withMultipliedSaturation: JUCE's HSB, at most 1
      QColor grey = QColor::fromRgb(100, 100, 100);
      QCOMPARE(withMultipliedSaturation(grey, 2.0f), grey);
      QColor half = withSaturation(QColor::fromRgb(200, 50, 50), 0.5f);
      QCOMPARE(withMultipliedSaturation(half, 2.0f), withSaturation(QColor::fromRgb(200, 50, 50), 1.0f));
      QCOMPARE(withMultipliedSaturation(half, 0.0f), withSaturation(half, 0.0f));

      // isColourChangeEvent
      struct Watcher : QWidget {
        int colour_changes = 0;
        bool event(QEvent* e) override {
          if (isColourChangeEvent(e))
            ++colour_changes;
          return QWidget::event(e);
        }
      } watcher;
      setColour(&watcher, 0x1234, QColor(1, 2, 3));
      watcher.setProperty("something", 3);
      QCOMPARE(watcher.colour_changes, 1);
    }
};

int runWidgetsTest(int argc, char** argv) {
  WidgetsTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "widgets_test.moc"
