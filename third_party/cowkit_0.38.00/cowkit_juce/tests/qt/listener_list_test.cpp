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

// ListenerListTest (CowKit 0.12.0): JUCE's ListenerList -- the order (the last added first), the list
// changing while it is called, the bail-out checker; ModifierKeys; findParentComponentOfClass and
// BailOutChecker.

#include "cowkit_juce/juce_core/containers/ListenerList.h"
#include "cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h"
#include "cowkit_juce/juce_gui_basics/keyboard/ModifierKeys_qt.h"

#include <QGuiApplication>
#include <QMouseEvent>
#include <QObject>
#include <QTest>
#include <QWidget>

#include <functional>
#include <vector>

namespace {
  struct L {
    int id;
    std::function<void()> action;
  };

  struct Bail {
    bool* flag;
    bool shouldBailOut() const { return *flag; }
  };

  struct Marker {
    virtual ~Marker() = default;
  };
  struct MarkedWidget : QWidget, Marker {
    using QWidget::QWidget;
  };
}

class ListenerListTest : public QObject {
  Q_OBJECT

  private slots:
    void orderAddRemove() {
      cowkit::juce::ListenerList<L> list;
      L a{1, {}}, b{2, {}}, c{3, {}};
      list.add(&a);
      list.add(&b);
      list.add(&a);       // once only
      list.add(nullptr);  // not added
      list.add(&c);
      QCOMPARE(list.size(), 3);
      std::vector<int> called;
      list.call([&](L& l) { called.push_back(l.id); });
      QCOMPARE(called, (std::vector<int>{3, 2, 1}));
      list.remove(&b);
      QVERIFY(!list.contains(&b));
      called.clear();
      list.callExcluding(&c, [&](L& l) { called.push_back(l.id); });
      QCOMPARE(called, (std::vector<int>{1}));
    }

    void changedWhileCalled() {
      cowkit::juce::ListenerList<L> list;
      std::vector<int> called;
      L a{1, {}}, b{2, {}}, c{3, {}}, d{4, {}};
      // c removes itself: b and a still called
      c.action = [&] { list.remove(&c); };
      list.add(&a); list.add(&b); list.add(&c);
      list.call([&](L& l) { called.push_back(l.id); if (l.action) l.action(); });
      QCOMPARE(called, (std::vector<int>{3, 2, 1}));
      // b adds d: d is not called this time (it comes after the place reached)
      called.clear();
      list.remove(&c);
      b.action = [&] { list.add(&d); };
      list.call([&](L& l) { called.push_back(l.id); if (l.action) l.action(); });
      QCOMPARE(called, (std::vector<int>{2, 1}));
      // d removes the two before it: JUCE's iterator goes on from the new end, which is d again
      called.clear();
      b.action = {};
      d.action = [&] { list.remove(&a); list.remove(&b); };
      list.call([&](L& l) { called.push_back(l.id); if (l.action) l.action(); });
      QCOMPARE(called, (std::vector<int>{4, 4}));
    }

    void bailOut() {
      cowkit::juce::ListenerList<L> list;
      bool gone = false;
      std::vector<int> called;
      L a{1, {}}, b{2, [&] { gone = true; }};
      list.add(&a); list.add(&b);
      list.callChecked(Bail{&gone}, [&](L& l) { called.push_back(l.id); if (l.action) l.action(); });
      QCOMPARE(called, (std::vector<int>{2}));
    }

    void modifierKeys() {
      using cowkit::juce::ModifierKeys;
      ModifierKeys right = ModifierKeys::fromQt(Qt::NoModifier, Qt::RightButton);
      QVERIFY(right.isPopupMenu());
      QVERIFY(right.isRightButtonDown());
      QVERIFY(!right.isAnyModifierKeyDown());
      ModifierKeys keys = ModifierKeys::fromQt(Qt::ShiftModifier | Qt::AltModifier, Qt::LeftButton | Qt::MiddleButton);
      QVERIFY(keys.isShiftDown() && keys.isAltDown() && !keys.isCtrlDown());
      QCOMPARE(keys.getNumMouseButtonsDown(), 2);
      QCOMPARE(keys.withoutMouseButtons().getRawFlags(), ModifierKeys::shiftModifier | ModifierKeys::altModifier);
#if !defined(Q_OS_MACOS)
      ModifierKeys ctrl = ModifierKeys::fromQt(Qt::ControlModifier, Qt::LeftButton);
      QVERIFY(ctrl.isCommandDown() && ctrl.isCtrlDown() && !ctrl.isPopupMenu());
      QVERIFY(!ModifierKeys::fromQt(Qt::MetaModifier, Qt::NoButton).isAnyModifierKeyDown());
#endif
      // a release: the released button still counts (JUCE's mouseUp)
      QMouseEvent release(QEvent::MouseButtonRelease, QPointF(1, 1), QPointF(1, 1), QPointF(1, 1),
                          Qt::RightButton, Qt::NoButton, Qt::NoModifier);
      QVERIFY(ModifierKeys::fromMouseEvent(&release).isPopupMenu());
      QMouseEvent press(QEvent::MouseButtonPress, QPointF(1, 1), QPointF(1, 1), QPointF(1, 1),
                        Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
      QCOMPARE(ModifierKeys::fromMouseEvent(&press).getRawFlags(), int(ModifierKeys::leftButtonModifier));

      // (0.30.0) getCurrentModifiersRealtime: the keys asked of the platform. Offscreen (the tests' platform)
      // answers with the keys its last event left, so a key sent here is seen; a real system is asked
      // about its real keyboard, which nobody is pressing.
      QWidget widget;
      widget.show();
      if (QGuiApplication::platformName() == QLatin1String("offscreen")) {
        QTest::keyPress(&widget, Qt::Key_Alt, Qt::AltModifier);
        QVERIFY(ModifierKeys::getCurrentModifiersRealtime().isAltDown());
        QVERIFY(!ModifierKeys::getCurrentModifiersRealtime().isShiftDown());
        QTest::keyRelease(&widget, Qt::Key_Alt, Qt::NoModifier);
      }
      QVERIFY(!ModifierKeys::getCurrentModifiersRealtime().isAltDown());
      QVERIFY(!ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown());
    }

    void findParentAndBailOutChecker() {
      MarkedWidget top;
      QWidget middle(&top);
      QWidget child(&middle);
      QCOMPARE(cowkit::juce::findParentComponentOfClass<Marker>(&child), static_cast<Marker*>(&top));
      QCOMPARE(cowkit::juce::findParentComponentOfClass<MarkedWidget>(&middle), &top);
      QVERIFY(cowkit::juce::findParentComponentOfClass<Marker>(&top) == nullptr);   // not itself
      // a window's parent widget is not looked at (JUCE: a desktop component has no parent)
      MarkedWidget owner;
      QWidget dialog(&owner, Qt::Window);
      QWidget in_dialog(&dialog);
      QVERIFY(cowkit::juce::findParentComponentOfClass<Marker>(&in_dialog) == nullptr);
      QVERIFY(cowkit::juce::findParentComponentOfClass<Marker>(&dialog) == nullptr);

      QWidget* doomed = new QWidget;
      cowkit::juce::BailOutChecker checker(doomed);
      QVERIFY(!checker.shouldBailOut());
      delete doomed;
      QVERIFY(checker.shouldBailOut());
    }
};

int runListenerListTest(int argc, char** argv) {
  ListenerListTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "listener_list_test.moc"
