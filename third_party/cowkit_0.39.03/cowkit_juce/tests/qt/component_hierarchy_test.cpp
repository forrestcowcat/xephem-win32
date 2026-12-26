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

// ComponentHierarchyTest (CowKit 0.14.0): JUCE's parentHierarchyChanged as CowKit sends it --
// addChildComponent / addAndMakeVisible / removeChildComponent tell the child and every widget inside
// it, the widget first, then its children from the top one down; a widget deleted while it is told
// stops it; JUCE's MouseWheelDetails from Qt's wheel event; BubbleComponent's names.

#include "cowkit_juce/juce_gui_basics/misc/BubbleComponent_qt.h"
#include "cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h"
#include "cowkit_juce/juce_gui_basics/buttons/Button_qt.h"
#include "cowkit_juce/juce_gui_basics/layout/ScrollBar_qt.h"
#include "cowkit_juce/juce_gui_basics/layout/Viewport_qt.h"
#include "cowkit_juce/juce_gui_basics/widgets/Slider_qt.h"
#include "cowkit_juce/juce_gui_basics/mouse/MouseWheelDetails_qt.h"

#include <QEvent>
#include <QImage>
#include <QObject>
#include <QPointer>
#include <QTest>
#include <QWheelEvent>
#include <QStringList>
#include <QWidget>

#include <string>
#include <vector>

namespace {
  std::vector<std::string>* g_calls = nullptr;

  struct Told : QWidget {
    Told(const char* name, QWidget* parent = nullptr) : QWidget(parent), name_(name) { }
    std::string name_;
    int told = 0;
    bool delete_self = false;
    bool event(QEvent* e) override {
      if (e->type() == cowkit::juce::parentHierarchyChangedEvent()) {
        told++;
        if (g_calls)
          g_calls->push_back(name_);
        if (delete_self) {
          delete this;
          return true;
        }
      }
      return QWidget::event(e);
    }
  };

  // 0.14.3: a widget that overrides setVisible, as Vital's Overlay does
  struct VisibleCounter : QWidget {
    std::vector<bool> calls;
    void setVisible(bool visible) override {
      calls.push_back(visible);
      QWidget::setVisible(visible);
    }
  };
}

class ComponentHierarchyTest : public QObject {
  Q_OBJECT

  private slots:
    // 0.26.0: JUCE's Component starts with empty bounds and no resized call until setBounds changes the size;
    // the widgets that stand for Components start so too (startWithEmptyBounds). A plain QWidget (the
    // negative case) starts 640 x 480 and gets a resize event when first shown.
    void setBoundsAtOnce() {
      // (0.28.0) setBounds on a widget in a hidden parent: the move and resize come at once, in that order, and
      // not again when it is shown; nothing when the bounds are the same; a visible one as plain setGeometry
      struct Events : QWidget {
        QStringList seen;
        explicit Events(QWidget* parent) : QWidget(parent) { }
        bool event(QEvent* e) override {
          if (e->type() == QEvent::Move)
            seen << QString("move %1,%2").arg(pos().x()).arg(pos().y());
          if (e->type() == QEvent::Resize)
            seen << QString("resize %1x%2").arg(width()).arg(height());
          return QWidget::event(e);
        }
      };
      QWidget top;
      top.resize(300, 200);
      QWidget hidden_parent(&top);
      hidden_parent.setVisible(false);
      Events child(&hidden_parent);
      cowkit::juce::startWithEmptyBounds(&child);
      top.show();
      QCoreApplication::processEvents();
      child.seen.clear();
      cowkit::juce::setBounds(&child, QRect(10, 20, 30, 40));
      QCOMPARE(child.seen, QStringList({ "move 10,20", "resize 30x40" }));
      cowkit::juce::setBounds(&child, QRect(10, 20, 50, 40));
      QCOMPARE(child.seen, QStringList({ "move 10,20", "resize 30x40", "resize 50x40" }));
      cowkit::juce::setBounds(&child, QRect(10, 20, 50, 40));
      QCOMPARE(child.seen.size(), 3);
      hidden_parent.setVisible(true);
      QCoreApplication::processEvents();
      QCOMPARE(child.seen.size(), 3);
      cowkit::juce::setBounds(&child, QRect(1, 2, 3, 4));
      QCOMPARE(child.seen, QStringList({ "move 10,20", "resize 30x40", "resize 50x40", "move 1,2", "resize 3x4" }));
      // (a negative size is 0, as JUCE's)
      cowkit::juce::setBounds(&child, QRect(1, 2, -5, 4));
      QCOMPARE(child.size(), QSize(0, 4));
      // (plain setGeometry on the hidden one keeps them for later -- the Qt way this is for)
      hidden_parent.setVisible(false);
      child.seen.clear();
      child.setGeometry(5, 5, 60, 60);
      QVERIFY(child.seen.isEmpty());
    }

    void emptyBoundsWhenMade() {
      struct ResizeCounter : QObject {
        int resizes = 0;
        bool eventFilter(QObject* object, QEvent* event) override {
          (void)object;
          if (event->type() == QEvent::Resize)
            ++resizes;
          return false;
        }
      };
      struct PlainButton : cowkit::juce::Button {
        PlainButton() : cowkit::juce::Button("button") { }
        void paintButton(QPainter& g, bool highlighted, bool down) override { (void)g; (void)highlighted; (void)down; }
      };
      QWidget top;
      top.resize(300, 200);
      top.show();
      auto* empty = new QWidget;
      cowkit::juce::startWithEmptyBounds(empty);
      // (one with a child: Qt sizes a shown child to its children unless it has been given a size)
      auto* parent_of_one = new QWidget;
      cowkit::juce::startWithEmptyBounds(parent_of_one);
      auto* inner = new QWidget(parent_of_one);
      inner->setGeometry(5, 5, 30, 20);
      auto* plain = new QWidget;
      auto* button = new PlainButton;
      auto* slider = new cowkit::juce::Slider("slider");
      auto* viewport = new cowkit::juce::Viewport("viewport");
      auto* scroll_bar = new cowkit::juce::ScrollBar(false);
      std::vector<QWidget*> widgets = { empty, parent_of_one, button, slider, viewport, scroll_bar };
      std::vector<ResizeCounter> counters(widgets.size());
      ResizeCounter plain_counter;
      for (size_t i = 0; i < widgets.size(); ++i) {
        QCOMPARE(widgets[i]->geometry(), QRect());
        widgets[i]->installEventFilter(&counters[i]);
      }
      QCOMPARE(viewport->getViewedComponent(), nullptr);
      QCOMPARE(plain->size(), QSize(640, 480));
      plain->installEventFilter(&plain_counter);

      for (QWidget* widget : widgets)
        cowkit::juce::addAndMakeVisible(&top, widget);
      scroll_bar->setVisible(true);
      cowkit::juce::addAndMakeVisible(&top, plain);
      QCoreApplication::processEvents();
      QImage image(300, 200, QImage::Format_ARGB32);
      top.render(&image);
      QCoreApplication::processEvents();
      for (size_t i = 0; i < widgets.size(); ++i) {
        QCOMPARE(widgets[i]->geometry(), QRect());
        QCOMPARE(counters[i].resizes, 0);
      }
      QCOMPARE(plain->size(), QSize(640, 480));
      QCOMPARE(plain_counter.resizes, 1);

      // bounds given later: one resize event each, as JUCE's resized; a move only: none
      for (size_t i = 0; i < widgets.size(); ++i) {
        widgets[i]->setGeometry(10, 20, 50, 40);
        widgets[i]->setGeometry(15, 25, 50, 40);
        QCOMPARE(widgets[i]->geometry(), QRect(15, 25, 50, 40));
        // (the scroll bar hides itself while its range fits, as JUCE's; Qt keeps a hidden widget's resize
        // event until it is shown, JUCE calls resized at once -- a difference of Qt's, not of the bounds)
        QCOMPARE(counters[i].resizes, widgets[i]->isHidden() ? 0 : 1);
      }
      for (size_t i = 0; i < widgets.size(); ++i)
        widgets[i]->removeEventFilter(&counters[i]);
      plain->removeEventFilter(&plain_counter);
    }

    void toldInJucesOrder() {
      std::vector<std::string> calls;
      g_calls = &calls;
      QWidget top;
      Told section("section");
      Told a("a", &section), b("b", &section);
      Told a1("a1", &a);
      calls.clear();
      cowkit::juce::addAndMakeVisible(&top, &section);
      // (the section, then its children from the last (top) one: b, then a and a's child)
      QCOMPARE(calls, (std::vector<std::string>{"section", "b", "a", "a1"}));
      QCOMPARE(section.parentWidget(), &top);
      QVERIFY(!section.isHidden());

      calls.clear();
      cowkit::juce::addChildComponent(&top, &section);   // already its child: nothing
      QVERIFY(calls.empty());

      cowkit::juce::removeChildComponent(&top, &section);
      QCOMPARE(section.parentWidget(), nullptr);
      QCOMPARE(calls, (std::vector<std::string>{"section", "b", "a", "a1"}));
      g_calls = nullptr;
    }

    void movingTellsTwice() {
      // (JUCE takes it out of the old parent first, which tells it, and then tells it again)
      QWidget one, two;
      Told child("child");
      cowkit::juce::addChildComponent(&one, &child);
      QCOMPARE(child.told, 1);
      cowkit::juce::addChildComponent(&two, &child);
      QCOMPARE(child.told, 3);
      QCOMPARE(child.parentWidget(), &two);
      QVERIFY(child.isHidden());   // (addChildComponent keeps it hidden, as JUCE)
    }

    // 0.14.3: JUCE's addChildComponent does not call setVisible (the override is not called); its
    // addAndMakeVisible calls setVisible (true) once
    void setVisibleOverrideAsJuce() {
      // (the parents first, so that they are deleted after the children on the stack)
      QWidget top;
      top.setAttribute(Qt::WA_DontShowOnScreen);
      top.show();
      QWidget other;
      other.setAttribute(Qt::WA_DontShowOnScreen);
      other.show();
      VisibleCounter hidden_child;
      cowkit::juce::addChildComponent(&top, &hidden_child);
      QVERIFY(hidden_child.calls.empty());
      QVERIFY(hidden_child.isHidden());
      VisibleCounter shown_child;
      cowkit::juce::addAndMakeVisible(&top, &shown_child);
      QCOMPARE(shown_child.calls, std::vector<bool>({ true }));
      QVERIFY(shown_child.isVisible());
      // moved to another parent while shown: stays shown, still no setVisible; taken out: hidden (a
      // widget without a parent is a window), still no setVisible
      cowkit::juce::addChildComponent(&other, &shown_child);
      QCOMPARE(shown_child.calls, std::vector<bool>({ true }));
      QVERIFY(!shown_child.isHidden());
      cowkit::juce::removeChildComponent(&other, &shown_child);
      QCOMPARE(shown_child.calls, std::vector<bool>({ true }));
      QVERIFY(shown_child.isHidden() && shown_child.parentWidget() == nullptr);
    }

    void plainSetParentDoesNotTell() {
      QWidget top;
      Told child("child");
      child.setParent(&top);
      QCOMPARE(child.told, 0);
    }

    void deletedWhileTold() {
      QWidget top;
      QWidget* section = new QWidget;
      Told* doomed = new Told("doomed", section);
      Told* other = new Told("other", section);   // on top: told first
      doomed->delete_self = true;
      QPointer<Told> safe(doomed);
      cowkit::juce::addAndMakeVisible(&top, section);
      QVERIFY(safe.isNull());
      QCOMPARE(other->told, 1);
      delete section;
    }

    void clicksOnChildrenOnly() {
      // 0.17.0: JUCE's setInterceptsMouseClicks: (false, true) -- where no child takes the click, it
      // goes to what is behind; (false, false) -- nothing in it takes clicks
      QWidget top;
      top.resize(200, 200);
      QWidget* behind = new QWidget(&top);
      behind->setGeometry(0, 0, 200, 200);
      QWidget* middle = new QWidget(&top);
      middle->setGeometry(0, 0, 200, 200);
      QWidget* a = new QWidget(middle);
      a->setGeometry(10, 10, 30, 30);
      QWidget* glass = new QWidget(middle);
      glass->setGeometry(100, 100, 50, 50);
      glass->setAttribute(Qt::WA_TransparentForMouseEvents);
      top.show();
      QCOMPARE(top.childAt(60, 60), middle);

      cowkit::juce::setInterceptsMouseClicks(middle, false, true);
      QCOMPARE(top.childAt(20, 20), a);
      QCOMPARE(top.childAt(60, 60), behind);
      QCOMPARE(top.childAt(120, 120), behind);
      a->move(50, 50);
      QCOMPARE(top.childAt(60, 60), a);
      QCOMPARE(top.childAt(20, 20), behind);
      a->hide();
      QCOMPARE(top.childAt(60, 60), behind);
      a->show();
      QWidget* b = new QWidget(middle);
      b->setGeometry(150, 10, 20, 20);
      b->show();
      QCOMPARE(top.childAt(155, 15), b);
      delete b;
      QCOMPARE(top.childAt(155, 15), behind);

      cowkit::juce::setInterceptsMouseClicks(middle, true, true);
      QCOMPARE(top.childAt(20, 20), middle);
      QCOMPARE(top.childAt(60, 60), a);
      cowkit::juce::setInterceptsMouseClicks(middle, false, false);
      QCOMPARE(top.childAt(60, 60), behind);
      cowkit::juce::setInterceptsMouseClicks(middle, true, true);
      QCOMPARE(top.childAt(60, 60), a);

      // 0.31.0: one inside another (Vital's ModulationManager holds its destinations so): a child of the inner
      // one that moves, shows or hides changes the outer one's mask as well
      QWidget outer_top;
      outer_top.resize(200, 200);
      QWidget* outer_behind = new QWidget(&outer_top);
      outer_behind->setGeometry(0, 0, 200, 200);
      QWidget* outer = new QWidget(&outer_top);
      outer->setGeometry(0, 0, 200, 200);
      cowkit::juce::setInterceptsMouseClicks(outer, false, true);
      QWidget* inner = new QWidget(outer);
      inner->setGeometry(0, 0, 200, 200);
      cowkit::juce::setInterceptsMouseClicks(inner, false, true);
      outer_top.show();
      QCOMPARE(outer_top.childAt(60, 60), outer_behind);
      QWidget* target = new QWidget(inner);
      target->setGeometry(50, 50, 20, 20);
      target->show();
      QCOMPARE(outer_top.childAt(60, 60), target);
      target->move(100, 100);
      QCOMPARE(outer_top.childAt(60, 60), outer_behind);
      QCOMPARE(outer_top.childAt(110, 110), target);
      target->hide();
      QCOMPARE(outer_top.childAt(110, 110), outer_behind);
    }

    void wheelDetails() {
      QWheelEvent up(QPointF(1, 1), QPointF(1, 1), QPoint(), QPoint(0, 120), Qt::NoButton, Qt::NoModifier,
                     Qt::NoScrollPhase, false);
      cowkit::juce::MouseWheelDetails details = cowkit::juce::MouseWheelDetails::fromQt(&up);
      QCOMPARE(details.deltaY, 60.0f / 256.0f);
      QCOMPARE(details.deltaX, 0.0f);
      QVERIFY(!details.isReversed && !details.isSmooth && !details.isInertial);
      QWheelEvent big(QPointF(1, 1), QPointF(1, 1), QPoint(), QPoint(-5000, 0), Qt::NoButton, Qt::NoModifier,
                      Qt::ScrollMomentum, true);
      details = cowkit::juce::MouseWheelDetails::fromQt(&big);
      QCOMPARE(details.deltaX, -1000.0f / 256.0f);
      QVERIFY(details.isReversed && details.isInertial);
    }

    void bubbleNames() {
      QCOMPARE(int(cowkit::juce::BubbleComponent::above), 1);
      QCOMPARE(int(cowkit::juce::BubbleComponent::below), 2);
      QCOMPARE(int(cowkit::juce::BubbleComponent::left), 4);
      QCOMPARE(int(cowkit::juce::BubbleComponent::right), 8);
      QCOMPARE(int(cowkit::juce::BubbleComponent::backgroundColourId), 0x1000af0);
      QCOMPARE(int(cowkit::juce::BubbleComponent::outlineColourId), 0x1000af1);
    }

    void localPointAsJuce() {
      // (0.31.0) getLocalPoint / getLocalArea between widgets that are not each other's ancestors
      using cowkit::juce::getLocalPoint;
      using cowkit::juce::getLocalArea;
      QWidget root;
      root.setGeometry(50, 60, 300, 200);
      QWidget a(&root), a1(&a), b(&root), b1(&b);
      a.setGeometry(10, 20, 100, 100);
      a1.setGeometry(3, 4, 20, 20);
      b.setGeometry(100, 5, 100, 100);
      b1.setGeometry(7, 8, 20, 20);
      QCOMPARE(getLocalPoint(&b1, &a1, QPoint(1, 1)), QPoint(14 - 107, 25 - 13));
      QCOMPARE(getLocalPoint(&a1, &a1, QPoint(5, 6)), QPoint(5, 6));
      QCOMPARE(getLocalPoint(&root, &a1, QPoint(0, 0)), QPoint(13, 24));
      QCOMPARE(getLocalPoint(&a1, &root, QPoint(13, 24)), QPoint(0, 0));
      QCOMPARE(getLocalArea(&b, &a1, QRect(0, 0, 20, 20)), QRect(13 - 100, 24 - 5, 20, 20));
      // (a null source is the screen)
      QCOMPARE(getLocalPoint(&a1, nullptr, a1.mapToGlobal(QPoint(2, 3))), QPoint(2, 3));
    }
};

int runComponentHierarchyTest(int argc, char** argv) {
  ComponentHierarchyTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "component_hierarchy_test.moc"
