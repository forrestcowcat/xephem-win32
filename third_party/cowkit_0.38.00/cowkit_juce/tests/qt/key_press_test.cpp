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

#include "cowkit_juce/juce_gui_basics/keyboard/KeyPress_qt.h"

#include <QObject>
#include <QTest>
#include <QWindow>

using cowkit::juce::KeyPress;

// 0.35.0: KeyPress::isKeyCurrentlyDown -- off Windows, the keys seen going down and up by the application's windows
// (on Windows it asks the system, as JUCE's: nothing to drive from here, only that an untouched key is up).
class KeyPressTest : public QObject {
  Q_OBJECT

  private slots:
    void keysTracked() {
      QVERIFY(!KeyPress::isKeyCurrentlyDown('q'));
#if !defined(_WIN32)
      QWindow window;
      QTest::keyPress(&window, Qt::Key_A);
      QVERIFY(KeyPress::isKeyCurrentlyDown('a'));
      QVERIFY(KeyPress::isKeyCurrentlyDown('A'));
      QVERIFY(!KeyPress::isKeyCurrentlyDown('s'));
      QTest::keyPress(&window, Qt::Key_Space);
      QVERIFY(KeyPress::isKeyCurrentlyDown(KeyPress::spaceKey));
      QTest::keyPress(&window, Qt::Key_Semicolon);
      QVERIFY(KeyPress::isKeyCurrentlyDown(';'));
      QTest::keyRelease(&window, Qt::Key_A);
      QVERIFY(!KeyPress::isKeyCurrentlyDown('a'));
      QVERIFY(KeyPress::isKeyCurrentlyDown(' '));
      // an auto-repeated release is not a release
      QKeyEvent repeat(QEvent::KeyRelease, Qt::Key_Space, Qt::NoModifier, QString(), true);
      QCoreApplication::sendEvent(&window, &repeat);
      QVERIFY(KeyPress::isKeyCurrentlyDown(' '));
      QTest::keyRelease(&window, Qt::Key_Space);
      QTest::keyRelease(&window, Qt::Key_Semicolon);
      QVERIFY(!KeyPress::isKeyCurrentlyDown(' '));
#endif
      KeyPress key('z', cowkit::juce::ModifierKeys(cowkit::juce::ModifierKeys::shiftModifier), 'Z');
      QCOMPARE(key.getKeyCode(), static_cast<int>('z'));
      QCOMPARE(key.getTextCharacter(), static_cast<int>('Z'));
      QVERIFY(key.getModifiers().isShiftDown());
    }
};

int runKeyPressTest(int argc, char** argv) {
  KeyPressTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "key_press_test.moc"
