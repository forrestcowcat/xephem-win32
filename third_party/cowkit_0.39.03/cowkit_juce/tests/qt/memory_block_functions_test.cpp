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

// MemoryBlockFunctionsTest (CowKit 0.25.0): JUCE's MemoryBlock::loadFromHexString. (The comparison with
// JUCE 6.0.5 itself is TESTS.md D12.)

#include "cowkit_juce/juce_core/memory/MemoryBlockFunctions_qt.h"

#include <QObject>
#include <QTest>

class MemoryBlockFunctionsTest : public QObject {
  Q_OBJECT

  private slots:
    void plainHex() {
      QCOMPARE(cowkit::juce::loadFromHexString(u"52494646"), QByteArray("RIFF"));
      QCOMPARE(cowkit::juce::loadFromHexString(u"00ff7F80"), QByteArray::fromHex("00ff7f80"));
      QCOMPARE(cowkit::juce::loadFromHexString(u""), QByteArray());
    }

    void skipsWhatIsNotADigit() {
      QCOMPARE(cowkit::juce::loadFromHexString(u"52 49-46:46\n"), QByteArray("RIFF"));
      QCOMPARE(cowkit::juce::loadFromHexString(u"5é2"), QByteArray("R"));
    }

    void oddDigitDropped() {
      // (JUCE: the last half byte is dropped; Qt's fromHex makes it the first byte's low half)
      QCOMPARE(cowkit::juce::loadFromHexString(u"414"), QByteArray("A"));
      QVERIFY(cowkit::juce::loadFromHexString(u"414") != QByteArray::fromHex("414"));
    }

    void lettersPastFAreDigits() {
      // (JUCE takes every letter: g = 16, z = 35; the value runs into the high half, the byte keeps 8 bits)
      QCOMPARE(cowkit::juce::loadFromHexString(u"g0"), QByteArray(1, static_cast<char>(0x00)));   // 16 << 4 = 256
      QCOMPARE(cowkit::juce::loadFromHexString(u"0z"), QByteArray(1, static_cast<char>(35)));
      QCOMPARE(cowkit::juce::loadFromHexString(u"Zz"), QByteArray(1, static_cast<char>(((35 << 4) | 35) & 0xff)));
      // (negative control: Qt's fromHex reads them otherwise)
      QVERIFY(cowkit::juce::loadFromHexString(u"0z") != QByteArray::fromHex("0z"));
    }

    void nulEnds() {
      QString text = QStringLiteral("4142");
      text.append(QChar(0));
      text.append(QStringLiteral("4344"));
      QCOMPARE(cowkit::juce::loadFromHexString(text), QByteArray("AB"));
    }
};

int runMemoryBlockFunctionsTest(int argc, char** argv) {
  MemoryBlockFunctionsTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "memory_block_functions_test.moc"
