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

// LookAndFeelTest (CowKit 0.9.0): JUCE's LookAndFeel objects, a widget's own, the one that applies,
// lookAndFeelChanged, and findColour with look-and-feels.

#include "cowkit_juce/juce_gui_basics/components/ComponentColours_qt.h"
#include "cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h"

#include <QObject>
#include <QTest>
#include <QWidget>

#include <memory>

namespace {
  class ChangeCounter : public QWidget {
    public:
      using QWidget::QWidget;
      int changes = 0;
    protected:
      bool event(QEvent* e) override {
        if (e->type() == cowkit::juce::lookAndFeelChangedEvent())
          changes++;
        return QWidget::event(e);
      }
  };

  constexpr int kId = 0x1234;
}

class LookAndFeelTest : public QObject {
  Q_OBJECT

  private slots:
    void colours() {
      cowkit::juce::LookAndFeel look_and_feel;
      QVERIFY(!look_and_feel.isColourSpecified(kId));
      QCOMPARE(look_and_feel.findColour(kId), QColor(0, 0, 0));
      look_and_feel.setColour(kId, QColor(10, 20, 30, 40));
      QVERIFY(look_and_feel.isColourSpecified(kId));
      QCOMPARE(look_and_feel.findColour(kId), QColor(10, 20, 30, 40));
      look_and_feel.removeColour(kId);
      QVERIFY(!look_and_feel.isColourSpecified(kId));
    }

    void whichApplies() {
      cowkit::juce::LookAndFeel outer, inner;
      QWidget top;
      QWidget* middle = new QWidget(&top);
      QWidget* leaf = new QWidget(middle);
      QCOMPARE(&cowkit::juce::getLookAndFeel(leaf), &cowkit::juce::LookAndFeel::getDefaultLookAndFeel());
      cowkit::juce::setLookAndFeel(&top, &outer);
      QCOMPARE(&cowkit::juce::getLookAndFeel(leaf), &outer);
      QVERIFY(cowkit::juce::getOwnLookAndFeel(leaf) == nullptr);
      cowkit::juce::setLookAndFeel(middle, &inner);
      QCOMPARE(&cowkit::juce::getLookAndFeel(leaf), &inner);
      QCOMPARE(&cowkit::juce::getLookAndFeel(&top), &outer);
      cowkit::juce::setLookAndFeel(middle, nullptr);
      QCOMPARE(&cowkit::juce::getLookAndFeel(leaf), &outer);
    }

    void deletedLookAndFeelIsNotFollowed() {
      QWidget top;
      QWidget* leaf = new QWidget(&top);
      cowkit::juce::LookAndFeel outer;
      cowkit::juce::setLookAndFeel(&top, &outer);
      {
        cowkit::juce::LookAndFeel gone;
        cowkit::juce::setLookAndFeel(leaf, &gone);
        QCOMPARE(&cowkit::juce::getLookAndFeel(leaf), &gone);
      }
      QCOMPARE(&cowkit::juce::getLookAndFeel(leaf), &outer);
    }

    void defaultLookAndFeel() {
      cowkit::juce::LookAndFeel replacement;
      cowkit::juce::LookAndFeel& built_in = cowkit::juce::LookAndFeel::getDefaultLookAndFeel();
      cowkit::juce::LookAndFeel::setDefaultLookAndFeel(&replacement);
      QCOMPARE(&cowkit::juce::LookAndFeel::getDefaultLookAndFeel(), &replacement);
      cowkit::juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
      QCOMPARE(&cowkit::juce::LookAndFeel::getDefaultLookAndFeel(), &built_in);
      // setDefaultLookAndFeelColour is the default look-and-feel's setColour
      cowkit::juce::setDefaultLookAndFeelColour(kId, QColor(1, 2, 3));
      QCOMPARE(built_in.findColour(kId), QColor(1, 2, 3));
      cowkit::juce::removeDefaultLookAndFeelColour(kId);
      QVERIFY(!built_in.isColourSpecified(kId));
    }

    void changedEvent() {
      cowkit::juce::LookAndFeel look_and_feel;
      ChangeCounter top;
      ChangeCounter* child = new ChangeCounter(&top);
      ChangeCounter* grandchild = new ChangeCounter(child);
      cowkit::juce::setLookAndFeel(&top, &look_and_feel);
      QCOMPARE(top.changes, 1);
      QCOMPARE(child->changes, 1);
      QCOMPARE(grandchild->changes, 1);
      cowkit::juce::setLookAndFeel(&top, &look_and_feel);   // the same again: nothing
      QCOMPARE(top.changes, 1);
      cowkit::juce::setLookAndFeel(child, &look_and_feel);
      QCOMPARE(top.changes, 1);
      QCOMPARE(child->changes, 2);
      QCOMPARE(grandchild->changes, 2);
    }

    void findColourWithLookAndFeels() {
      // JUCE's Component::findColour: own colour; else the parent's when inheriting, unless the
      // widget's own look-and-feel has the colour; else the applying look-and-feel's
      cowkit::juce::LookAndFeel outer, inner;
      outer.setColour(kId, QColor(100, 0, 0));
      QWidget top;
      QWidget* middle = new QWidget(&top);
      QWidget* leaf = new QWidget(middle);
      cowkit::juce::setLookAndFeel(&top, &outer);
      QCOMPARE(cowkit::juce::findColour(leaf, kId), QColor(100, 0, 0));          // (not inheriting: the look-and-feel's)
      cowkit::juce::setColour(&top, kId, QColor(0, 100, 0));
      QCOMPARE(cowkit::juce::findColour(leaf, kId, true), QColor(0, 100, 0));   // the parent's colour
      QCOMPARE(cowkit::juce::findColour(leaf, kId, false), QColor(100, 0, 0));
      cowkit::juce::setLookAndFeel(middle, &inner);
      QCOMPARE(cowkit::juce::findColour(leaf, kId, true), QColor(0, 100, 0));   // inner lacks it: still inherits
      inner.setColour(kId, QColor(0, 0, 100));
      QCOMPARE(cowkit::juce::findColour(leaf, kId, true), QColor(0, 0, 100));   // middle's look-and-feel has it
      QCOMPARE(cowkit::juce::findColour(leaf, kId, false), QColor(0, 0, 100));
      cowkit::juce::setColour(leaf, kId, QColor(7, 7, 7));
      QCOMPARE(cowkit::juce::findColour(leaf, kId, true), QColor(7, 7, 7));
    }
};

int runLookAndFeelTest(int argc, char** argv) {
  LookAndFeelTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "look_and_feel_test.moc"
