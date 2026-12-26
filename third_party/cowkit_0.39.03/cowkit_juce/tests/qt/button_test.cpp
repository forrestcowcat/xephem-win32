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

// ButtonTest (CowKit 0.12.0): JUCE's Button and ToggleButton -- states, clicks from the mouse and the
// return key, toggling, radio groups, the order of the messages, a button deleted in a callback,
// interpolatedWith / withMultipliedAlpha. (The comparison with JUCE 6.0.5's Button itself is
// TESTS.md D1.)

#include "cowkit_juce/juce_gui_basics/buttons/Button_qt.h"
#include "cowkit_juce/juce_gui_basics/buttons/HyperlinkButton_qt.h"
#include "cowkit_juce/juce_gui_basics/buttons/ShapeButton_qt.h"
#include "cowkit_juce/juce_graphics/fonts/GlyphArrangement_qt.h"
#include "cowkit_juce/juce_gui_basics/components/ComponentColours_qt.h"
#include "cowkit_juce/juce_graphics/colour/ColourFunctions_qt.h"
#include "cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h"

#include <QCoreApplication>
#include <QEnterEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QObject>
#include <QPainter>
#include <QTest>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {
  std::vector<std::string>* g_log = nullptr;
  void log(const std::string& s) { if (g_log) g_log->push_back(s); }

  struct Logged : cowkit::juce::ToggleButton {
    using cowkit::juce::ToggleButton::ToggleButton;
    cowkit::juce::ModifierKeys last_mods;
    void clicked(const cowkit::juce::ModifierKeys& mods) override { last_mods = mods; log("clicked"); }
    void buttonStateChanged() override { log("state" + std::to_string(int(getState()))); }
    using cowkit::juce::Button::internalClickCallback;
  };

  struct PlainButton : cowkit::juce::Button {
    using cowkit::juce::Button::Button;
    void paintButton(QPainter&, bool, bool) override { }
  };

  struct Rec : cowkit::juce::Button::Listener {
    std::string name;
    std::function<void()> on_click;
    explicit Rec(std::string n) : name(std::move(n)) { }
    void buttonClicked(cowkit::juce::Button*) override { log(name + ".clicked"); if (on_click) on_click(); }
    void buttonStateChanged(cowkit::juce::Button*) override { log(name + ".state"); }
  };

  void mouse(QWidget* w, QEvent::Type type, QPointF p, Qt::MouseButton button, Qt::MouseButtons buttons) {
    QMouseEvent e(type, p, p, p, button, buttons, Qt::NoModifier);
    QCoreApplication::sendEvent(w, &e);
  }
  void enter(QWidget* w, QPointF p) {
    QEnterEvent e(p, p, p);
    QCoreApplication::sendEvent(w, &e);
  }
}

class ButtonTest : public QObject {
  Q_OBJECT

  private:
    std::vector<std::string> log_;

  private slots:
    void init() { log_.clear(); g_log = &log_; }
    void cleanup() { g_log = nullptr; }

    void clickOnReleaseToggles() {
      Logged b("b");
      b.resize(20, 20);
      b.setVisible(true);   // (as JUCE: a button that is not visible stays normal)
      QCOMPARE(b.getButtonText(), QString("b"));
      QCOMPARE(b.objectName(), QString("b"));
      enter(&b, {5, 5});
      QCOMPARE(b.getState(), cowkit::juce::Button::buttonOver);
      mouse(&b, QEvent::MouseButtonPress, {5, 5}, Qt::LeftButton, Qt::LeftButton);
      QVERIFY(b.isDown());
      QVERIFY(!b.getToggleState());
      log_.clear();
      mouse(&b, QEvent::MouseButtonRelease, {5, 5}, Qt::LeftButton, Qt::NoButton);
      QVERIFY(b.getToggleState());
      // JUCE: over after the release, then the flash (never painted) puts it down again, then the
      // toggle sends its click and its state message
      QCOMPARE(log_, (std::vector<std::string>{"state1", "state2", "clicked", "state2"}));
      // (a toggling click sends the current modifiers, as JUCE's setToggleState, not the event's)
    }

    void dragOutCancels() {
      Logged b("b");
      b.resize(20, 20);
      b.setVisible(true);   // (as JUCE: a button that is not visible stays normal)
      mouse(&b, QEvent::MouseButtonPress, {5, 5}, Qt::LeftButton, Qt::LeftButton);
      mouse(&b, QEvent::MouseMove, {40, 5}, Qt::NoButton, Qt::LeftButton);
      QCOMPARE(b.getState(), cowkit::juce::Button::buttonNormal);
      mouse(&b, QEvent::MouseButtonRelease, {40, 5}, Qt::LeftButton, Qt::NoButton);
      QVERIFY(!b.getToggleState());
      // back in before the release: clicks
      mouse(&b, QEvent::MouseButtonPress, {5, 5}, Qt::LeftButton, Qt::LeftButton);
      mouse(&b, QEvent::MouseMove, {40, 5}, Qt::NoButton, Qt::LeftButton);
      mouse(&b, QEvent::MouseMove, {6, 6}, Qt::NoButton, Qt::LeftButton);
      QVERIFY(b.isDown());
      mouse(&b, QEvent::MouseButtonRelease, {6, 6}, Qt::LeftButton, Qt::NoButton);
      QVERIFY(b.getToggleState());
    }

    void triggeredOnMouseDownAndRightClick() {
      Logged b("b");
      b.resize(20, 20);
      b.setVisible(true);   // (as JUCE: a button that is not visible stays normal)
      b.setTriggeredOnMouseDown(true);
      mouse(&b, QEvent::MouseButtonPress, {5, 5}, Qt::RightButton, Qt::RightButton);
      QVERIFY(b.getToggleState());
      mouse(&b, QEvent::MouseButtonRelease, {5, 5}, Qt::RightButton, Qt::NoButton);
      QVERIFY(b.getToggleState());   // not again on the release
      // a click that does not toggle: the modifiers reach clicked; a right release is a popup click
      b.setTriggeredOnMouseDown(false);
      b.setClickingTogglesState(false);
      mouse(&b, QEvent::MouseButtonPress, {5, 5}, Qt::RightButton, Qt::RightButton);
      mouse(&b, QEvent::MouseButtonRelease, {5, 5}, Qt::RightButton, Qt::NoButton);
      QVERIFY(b.last_mods.isPopupMenu());
      // a second button while one is down is neither a press nor a release
      log_.clear();
      mouse(&b, QEvent::MouseButtonPress, {5, 5}, Qt::LeftButton, Qt::LeftButton);
      mouse(&b, QEvent::MouseButtonPress, {5, 5}, Qt::RightButton, Qt::LeftButton | Qt::RightButton);
      mouse(&b, QEvent::MouseButtonRelease, {5, 5}, Qt::RightButton, Qt::LeftButton);
      QVERIFY(std::count(log_.begin(), log_.end(), "clicked") == 0);
      mouse(&b, QEvent::MouseButtonRelease, {5, 5}, Qt::LeftButton, Qt::NoButton);
      QVERIFY(std::count(log_.begin(), log_.end(), "clicked") == 1);
    }

    void setToggleStateMessages() {
      Logged b("b");
      Rec first("first"), second("second");
      b.addListener(&first);
      b.addListener(&second);
      b.setToggleState(true, cowkit::juce::sendNotification);
      // clicked, the listeners from the last added, then the state message
      QCOMPARE(log_, (std::vector<std::string>{"clicked", "second.clicked", "first.clicked", "state0",
                                               "second.state", "first.state"}));
      log_.clear();
      b.setToggleState(true, cowkit::juce::sendNotification);   // the same: nothing
      QVERIFY(log_.empty());
      b.setToggleState(false, cowkit::juce::dontSendNotification);
      QCOMPARE(log_, (std::vector<std::string>{"state0"}));   // only buttonStateChanged
      int on_click = 0, on_state = 0;
      b.onClick = [&] { on_click++; };
      b.onStateChange = [&] { on_state++; };
      b.setToggleState(true, cowkit::juce::sendNotification);
      QCOMPARE(on_click, 1);
      QCOMPARE(on_state, 1);
    }

    void radioGroup() {
      QWidget parent;
      Logged a("a", &parent), b("b", &parent), c("c", &parent);
      a.setRadioGroupId(7);
      b.setRadioGroupId(7);
      a.setToggleState(true, cowkit::juce::dontSendNotification);
      b.setToggleState(true, cowkit::juce::dontSendNotification);
      QVERIFY(!a.getToggleState());
      QVERIFY(b.getToggleState());
      c.setToggleState(true, cowkit::juce::dontSendNotification);   // not in the group
      QVERIFY(b.getToggleState());
      // a click on the one that is on keeps it on
      b.internalClickCallback(cowkit::juce::ModifierKeys());
      QVERIFY(b.getToggleState());
      a.internalClickCallback(cowkit::juce::ModifierKeys());
      QVERIFY(a.getToggleState() && !b.getToggleState());
    }

    void deletedInListener() {
      auto* b = new Logged("b");
      Rec first("first"), second("second");
      second.on_click = [&] { delete b; b = nullptr; };
      b->addListener(&first);
      b->addListener(&second);
      int on_click = 0;
      b->onClick = [&] { on_click++; };
      b->setToggleState(true, cowkit::juce::sendNotification);
      QVERIFY(b == nullptr);
      QCOMPARE(log_, (std::vector<std::string>{"clicked", "second.clicked"}));
      QCOMPARE(on_click, 0);
    }

    void triggerClickAndReturnKey() {
      Logged b("b");
      b.triggerClick();
      QVERIFY(!b.getToggleState());   // later
      QCoreApplication::processEvents();
      QVERIFY(b.getToggleState());
      QVERIFY(b.isDown());            // the flash (released by the timer after a paint)
      QKeyEvent key(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
      QCoreApplication::sendEvent(&b, &key);
      QVERIFY(key.isAccepted());
      QCoreApplication::processEvents();
      QVERIFY(!b.getToggleState());
      QKeyEvent other(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier);
      QCoreApplication::sendEvent(&b, &other);
      QVERIFY(!other.isAccepted());   // passed on, as JUCE
      b.setEnabled(false);
      QCOMPARE(b.getState(), cowkit::juce::Button::buttonNormal);   // enablementChanged
      b.triggerClick();
      QCoreApplication::processEvents();
      QVERIFY(!b.getToggleState());
    }

    void autoRepeat() {
      PlainButton b("r");
      b.resize(20, 20);
      b.setVisible(true);
      int clicks = 0;
      b.onClick = [&] { clicks++; };
      b.setRepeatSpeed(30, 10);
      mouse(&b, QEvent::MouseButtonPress, {5, 5}, Qt::LeftButton, Qt::LeftButton);
      QTRY_VERIFY_WITH_TIMEOUT(clicks >= 3, 2000);
      mouse(&b, QEvent::MouseButtonRelease, {5, 5}, Qt::LeftButton, Qt::NoButton);
    }

    void shapeButtonAsJuce() {
      // (0.18.0) colours by state; the "on" colours only with shouldUseOnColours
      cowkit::juce::ShapeButton b("shape", QColor(1, 1, 1), QColor(2, 2, 2), QColor(3, 3, 3));
      QCOMPARE(b.objectName(), QString("shape"));
      QCOMPARE(b.getFillColour(false, false), QColor(1, 1, 1));
      QCOMPARE(b.getFillColour(true, false), QColor(2, 2, 2));
      QCOMPARE(b.getFillColour(true, true), QColor(3, 3, 3));
      b.setOnColours(QColor(11, 11, 11), QColor(12, 12, 12), QColor(13, 13, 13));
      b.setToggleState(true, cowkit::juce::dontSendNotification);
      QCOMPARE(b.getFillColour(false, false), QColor(1, 1, 1));
      b.shouldUseOnColours(true);
      QCOMPARE(b.getFillColour(true, false), QColor(12, 12, 12));
      QCOMPARE(b.getFillColour(false, true), QColor(13, 13, 13));

      // setShape: moved to the corner, the button sized to it (plus 1; 4 more each way with a shadow)
      QPainterPath square;
      square.addRect(10, 20, 30, 15);
      b.setShape(square, true, true, false);
      QCOMPARE(b.size(), QSize(31, 16));
      QCOMPARE(b.getShape().boundingRect(), QRectF(0, 0, 30, 15));
      b.setShape(square, true, true, true);
      QCOMPARE(b.size(), QSize(39, 24));
      QCOMPARE(b.getShape().boundingRect(), QRectF(4, 4, 30, 15));
      // Vital's use: an empty shape, resized -- 9 x 9 (the empty bounds, 4 more each way), drawing nothing
      b.setShape(QPainterPath(), true, true, true);
      QCOMPARE(b.size(), QSize(9, 9));

      // the area the shape is fitted into: less the border and half the outline; 4% smaller when down
      b.resize(100, 50);
      b.setBorderSize(QMargins(2, 3, 4, 5));
      b.setOutline(QColor(0, 0, 0), 2.0f);
      QCOMPARE(b.getShapeArea(false), QRectF(3, 4, 92, 40));
      QRectF down = b.getShapeArea(true);
      QVERIFY(std::abs(down.x() - (3 + 0.04 * 92)) < 1e-4 && std::abs(down.width() - 92 * 0.92) < 1e-3);

      // painted: an empty shape leaves the image clear; a square fills its area with the state colour
      auto paint = [](cowkit::juce::ShapeButton& button, bool over, bool down) {
        QImage image(button.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter g(&image);
        button.paintButton(g, over, down);
        g.end();
        return image;
      };
      cowkit::juce::ShapeButton empty("empty", Qt::black, Qt::black, Qt::black);
      empty.setShape(QPainterPath(), true, true, true);
      empty.resize(40, 20);
      QImage nothing = paint(empty, true, true);
      bool clear = true;
      for (int y = 0; y < nothing.height(); ++y)
        for (int x = 0; x < nothing.width(); ++x)
          clear = clear && qAlpha(nothing.pixel(x, y)) == 0;
      QVERIFY(clear);
      cowkit::juce::ShapeButton filled("filled", QColor(255, 0, 0), QColor(0, 255, 0), QColor(0, 0, 255));
      QPainterPath unit;
      unit.addRect(0, 0, 10, 10);
      filled.setShape(unit, false, false, false);
      filled.resize(20, 20);
      QCOMPARE(paint(filled, false, false).pixel(10, 10), qRgba(255, 0, 0, 255));
      QCOMPARE(paint(filled, true, false).pixel(10, 10), qRgba(0, 255, 0, 255));
      QCOMPARE(paint(filled, true, true).pixel(10, 10), qRgba(0, 0, 255, 255));
      filled.setEnabled(false);   // (JUCE: a disabled button is drawn as normal)
      QCOMPARE(paint(filled, true, true).pixel(10, 10), qRgba(255, 0, 0, 255));
      QCOMPARE(paint(filled, true, true).pixel(0, 0), qRgba(255, 0, 0, 255));   // (fills the whole area)
    }

    void shapeButtonClicks() {
      // Vital's use: triggered on mouse down, a listener
      cowkit::juce::ShapeButton b("shape", Qt::black, Qt::black, Qt::black);
      b.setShape(QPainterPath(), true, true, true);
      b.resize(30, 20);
      b.setVisible(true);
      Rec rec("r");
      b.addListener(&rec);
      b.setTriggeredOnMouseDown(true);
      enter(&b, {5, 5});
      mouse(&b, QEvent::MouseButtonPress, {5, 5}, Qt::LeftButton, Qt::LeftButton);
      QVERIFY(std::find(log_.begin(), log_.end(), "r.clicked") != log_.end());
      mouse(&b, QEvent::MouseButtonRelease, {5, 5}, Qt::LeftButton, Qt::NoButton);
      QCOMPARE(std::count(log_.begin(), log_.end(), std::string("r.clicked")), 1L);
    }

    void hyperlinkButtonAsJuce() {
      // (0.18.0) the URL: well formed when the part before '?' is not empty; the tooltip is that part
      cowkit::juce::HyperlinkButton empty_link("Download a new version", "");
      QVERIFY(!empty_link.isURLWellFormed());
      QCOMPARE(empty_link.getButtonText(), QString("Download a new version"));
      QCOMPARE(empty_link.cursor().shape(), Qt::PointingHandCursor);
      cowkit::juce::HyperlinkButton link("Store", "https://example.com/store?author=a+b");
      QVERIFY(link.isURLWellFormed());
      QCOMPARE(link.toolTip(), QString("https://example.com/store"));
      cowkit::juce::HyperlinkButton parameters_only("x", "?a=1");
      QVERIFY(!parameters_only.isURLWellFormed());

      // the font: JUCE's Font (14, underlined), 70% of the height while resizing to fit
      link.resize(200, 40);
      QFont font = link.getFontToUse();
      QVERIFY(font.underline());
      QVERIFY(std::abs(cowkit::juce::getHeight(font) - 28.0f) < 0.01f);
      QFont light = cowkit::juce::withPointHeight(QFont(), 14.0f);
      link.setFont(light, false, Qt::AlignHCenter);
      QCOMPARE(link.getFontToUse(), light);
      link.changeWidthToFitText();
      QCOMPARE(link.width(), cowkit::juce::getStringWidth(light, "Store") + 6);

      // drawn in textColourId: the text's pixels are that colour, darker under the mouse
      struct Painted : cowkit::juce::HyperlinkButton {
        using cowkit::juce::HyperlinkButton::HyperlinkButton;
        using cowkit::juce::HyperlinkButton::paintButton;
      };
      Painted painted("Store", "");
      painted.resize(120, 30);
      painted.setFont(cowkit::juce::withPointHeight(QFont(), 20.0f), false, Qt::AlignHCenter);
      cowkit::juce::setColour(&painted, cowkit::juce::HyperlinkButton::textColourId, QColor(200, 100, 50));
      auto darkest = [&](bool over, bool down) {
        QImage image(painted.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter g(&image);
        painted.paintButton(g, over, down);
        g.end();
        QRgb found = 0;
        for (int y = 0; y < image.height(); ++y)
          for (int x = 0; x < image.width(); ++x)
            if (qAlpha(image.pixel(x, y)) == 255)
              found = image.pixel(x, y);
        return found;
      };
      QCOMPARE(darkest(false, false), qRgba(200, 100, 50, 255));
      QCOMPARE(darkest(true, false), cowkit::juce::darker(QColor(200, 100, 50), 0.4f).rgba());
      QCOMPARE(darkest(true, true), cowkit::juce::darker(QColor(200, 100, 50), 1.3f).rgba());
    }

    // 0.33.0: TextButton as JUCE 6.0.5's: the name is the text (and the tooltip with the two-argument one); paint
    // draws the background in buttonColourId (off) or buttonOnColourId (on), then the text, through the
    // look-and-feel; changeWidthToFitText takes its width; without such a look-and-feel nothing is drawn
    void textButtonAsJuce() {
      struct Methods : cowkit::juce::LookAndFeel, cowkit::juce::TextButton::LookAndFeelMethods {
        std::vector<std::string> calls;
        QColor background;
        void drawButtonBackground(QPainter&, cowkit::juce::Button&, const QColor& colour, bool over, bool down) override {
          background = colour;
          calls.push_back(std::string("background") + (over ? "+over" : "") + (down ? "+down" : ""));
        }
        void drawButtonText(QPainter&, cowkit::juce::TextButton& button, bool, bool) override {
          calls.push_back("text " + button.getButtonText().toStdString());
        }
        QFont getTextButtonFont(cowkit::juce::TextButton&, int) override { return QFont(); }
        int getTextButtonWidthToFitText(cowkit::juce::TextButton&, int height) override { return 3 * height + 1; }
      } methods;

      cowkit::juce::TextButton empty;
      QCOMPARE(empty.getButtonText(), QString());
      struct OpenButton : cowkit::juce::TextButton {
        using cowkit::juce::TextButton::TextButton;
        using cowkit::juce::TextButton::paintButton;
      } plain("LOAD");
      QCOMPARE(plain.getButtonText(), QString("LOAD"));
      QCOMPARE(plain.objectName(), QString("LOAD"));
      cowkit::juce::TextButton tipped("Go", "a tip");
      QCOMPARE(tipped.getButtonText(), QString("Go"));
      QCOMPARE(tipped.toolTip(), QString("a tip"));
      QCOMPARE(static_cast<int>(cowkit::juce::TextButton::buttonColourId), 0x1000100);
      QCOMPARE(static_cast<int>(cowkit::juce::TextButton::buttonOnColourId), 0x1000101);
      QCOMPARE(static_cast<int>(cowkit::juce::TextButton::textColourOffId), 0x1000102);
      QCOMPARE(static_cast<int>(cowkit::juce::TextButton::textColourOnId), 0x1000103);

      plain.resize(40, 10);
      QImage image(40, 10, QImage::Format_ARGB32_Premultiplied);
      {
        QPainter g(&image);
        plain.paintButton(g, false, false);   // a plain look-and-feel: nothing drawn, no call
      }
      cowkit::juce::setLookAndFeel(&plain, &methods);
      cowkit::juce::setColour(&plain, cowkit::juce::TextButton::buttonColourId, QColor(1, 2, 3));
      cowkit::juce::setColour(&plain, cowkit::juce::TextButton::buttonOnColourId, QColor(4, 5, 6));
      {
        QPainter g(&image);
        plain.paintButton(g, true, false);
        QCOMPARE(methods.background, QColor(1, 2, 3));
        plain.setToggleState(true, cowkit::juce::dontSendNotification);
        plain.paintButton(g, false, true);
        QCOMPARE(methods.background, QColor(4, 5, 6));
      }
      QCOMPARE(methods.calls, (std::vector<std::string>{"background+over", "text LOAD", "background+down", "text LOAD"}));
      QCOMPARE(plain.getBestWidthForHeight(10), 31);
      plain.changeWidthToFitText(12);
      QCOMPARE(plain.size(), QSize(37, 12));
      plain.changeWidthToFitText();
      QCOMPARE(plain.size(), QSize(37, 12));
      cowkit::juce::setLookAndFeel(&plain, nullptr);
    }

    void colourFunctions() {
      QColor a = QColor::fromRgba(0xff102030), b = QColor::fromRgba(0x80f0e0d0);
      QCOMPARE(cowkit::juce::interpolatedWith(a, b, 0.0f).rgba(), a.rgba());
      QCOMPARE(cowkit::juce::interpolatedWith(a, b, 1.0f).rgba(), b.rgba());
      QRgb half = cowkit::juce::interpolatedWith(a, b, 0.5f).rgba();
      QCOMPARE(qAlpha(half), 0xbf);    // 0xff + ((0x80 - 0xff) * 128 >> 8), JUCE's arithmetic
      QCOMPARE(cowkit::juce::withMultipliedAlpha(b, 0.5f).rgba(), QColor::fromRgba(0x40f0e0d0).rgba());
      QCOMPARE(cowkit::juce::withMultipliedAlpha(b, 3.0f).rgba(), QColor::fromRgba(0xfff0e0d0).rgba());
    }
};

int runButtonTest(int argc, char** argv) {
  ButtonTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "button_test.moc"
