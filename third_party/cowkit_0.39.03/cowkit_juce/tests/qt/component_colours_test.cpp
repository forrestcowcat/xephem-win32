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

#include <cowkit_juce/juce_gui_basics/components/ComponentColours_qt.h>

#include <QTest>
#include <QWidget>

class ComponentColoursTest : public QObject {
  Q_OBJECT
  private slots:
    void ownColour() {
      QWidget widget;
      QVERIFY(!cowkit::juce::isColourSpecified(&widget, 0x42345678));
      cowkit::juce::setColour(&widget, 0x42345678, QColor(1, 2, 3, 4));
      QVERIFY(cowkit::juce::isColourSpecified(&widget, 0x42345678));
      QCOMPARE(cowkit::juce::findColour(&widget, 0x42345678), QColor(1, 2, 3, 4));
      cowkit::juce::setColour(&widget, 0x42345678, QColor(5, 6, 7));
      QCOMPARE(cowkit::juce::findColour(&widget, 0x42345678), QColor(5, 6, 7));
      cowkit::juce::removeColour(&widget, 0x42345678);
      QVERIFY(!cowkit::juce::isColourSpecified(&widget, 0x42345678));
      cowkit::juce::removeColour(&widget, 0x42345678);   // removing twice is harmless
    }

    void inheritedFromParents() {
      QWidget top;
      QWidget* middle = new QWidget(&top);
      QWidget* child = new QWidget(middle);
      cowkit::juce::setColour(&top, 7, Qt::red);
      QCOMPARE(cowkit::juce::findColour(child, 7, true), QColor(Qt::red));
      QCOMPARE(cowkit::juce::findColour(child, 7, false), QColor(0, 0, 0));   // JUCE: opaque black
      cowkit::juce::setColour(middle, 7, Qt::green);
      QCOMPARE(cowkit::juce::findColour(child, 7, true), QColor(Qt::green));
      QVERIFY(!cowkit::juce::isColourSpecified(child, 7));
    }

    void stopsAtTheWindow() {
      QWidget owner;
      cowkit::juce::setColour(&owner, 9, Qt::blue);
      QWidget* window = new QWidget(&owner, Qt::Window);
      QWidget* inside = new QWidget(window);
      QCOMPARE(cowkit::juce::findColour(inside, 9, true), QColor(0, 0, 0));
    }

    void defaultLookAndFeel() {
      QWidget widget;
      QCOMPARE(cowkit::juce::findColour(&widget, 11, true), QColor(0, 0, 0));
      cowkit::juce::setDefaultLookAndFeelColour(11, QColor(10, 20, 30));
      QCOMPARE(cowkit::juce::findColour(&widget, 11, true), QColor(10, 20, 30));
      QCOMPARE(cowkit::juce::findDefaultLookAndFeelColour(11), QColor(10, 20, 30));
      cowkit::juce::setColour(&widget, 11, QColor(1, 1, 1));
      QCOMPARE(cowkit::juce::findColour(&widget, 11, true), QColor(1, 1, 1));
      cowkit::juce::removeDefaultLookAndFeelColour(11);
      QCOMPARE(cowkit::juce::findDefaultLookAndFeelColour(11), QColor(0, 0, 0));
    }

    void manyIds() {
      QWidget widget;
      for (int i = 0; i < 70; ++i)
        cowkit::juce::setColour(&widget, 0x42345678 + i, QColor::fromRgba(0xff000000u + static_cast<unsigned>(i)));
      for (int i = 0; i < 70; ++i)
        QCOMPARE(cowkit::juce::findColour(&widget, 0x42345678 + i).rgba(), 0xff000000u + static_cast<unsigned>(i));
    }
};

int runComponentColoursTest(int argc, char** argv) {
  ComponentColoursTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "component_colours_test.moc"
