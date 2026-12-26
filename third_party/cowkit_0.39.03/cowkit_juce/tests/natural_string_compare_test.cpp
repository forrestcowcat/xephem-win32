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

#include "cowkit_juce/juce_core/text/NaturalStringCompare.h"

#include <QObject>
#include <QTest>

#include <algorithm>
#include <string>
#include <vector>

using cowkit::juce::compareNatural;

namespace {
  int sign(int value) { return (value > 0) - (value < 0); }
}

class NaturalStringCompareTest : public QObject {
  Q_OBJECT

  private slots:
    void equalAndEmpty() {
      QCOMPARE(compareNatural(U"", U""), 0);
      QCOMPARE(compareNatural(U"abc", U"abc"), 0);
      QCOMPARE(sign(compareNatural(U"", U"a")), -1);
      QCOMPARE(sign(compareNatural(U"a", U"")), 1);
    }

    void numbersAsNumbers() {
      QCOMPARE(sign(compareNatural(U"track 2", U"track 10")), -1);
      QCOMPARE(sign(compareNatural(U"track 10", U"track 2")), 1);
      QCOMPARE(sign(compareNatural(U"a9b", U"a10b")), -1);
      QCOMPARE(compareNatural(U"x12y", U"x12y"), 0);
      QCOMPARE(sign(compareNatural(U"x12a", U"x12b")), -1);
    }

    void leadingZeroComparesDigitByDigit() {
      QCOMPARE(sign(compareNatural(U"v0.10", U"v0.9")), 1);    // only a run that starts with 0 goes digit by digit; 10 > 9
      QCOMPARE(sign(compareNatural(U"007", U"01")), -1);
      QCOMPARE(sign(compareNatural(U"01", U"012")), -1);
    }

    void caseInsensitiveByDefault() {
      QCOMPARE(compareNatural(U"Bass", U"bass"), 0);
      QVERIFY(compareNatural(U"Bass", U"bass", true) != 0);
      QCOMPARE(sign(compareNatural(U"apple", U"Banana")), -1);
    }

    void whitespace() {
      QCOMPARE(compareNatural(U"a   b", U"a b"), 0);        // a run of spaces is one separator
      QCOMPARE(compareNatural(U"  a", U"a"), 0);            // leading space skipped
      QCOMPARE(sign(compareNatural(U"a b", U"ab")), -1);    // the side with the space sorts first
      QCOMPARE(sign(compareNatural(U"a", U"a ")), -1);      // the shorter one ends first
    }

    void lettersAfterPunctuation() {
      QCOMPARE(sign(compareNatural(U"a-b", U"ab")), -1);    // '-' sorts before a letter
      QCOMPARE(sign(compareNatural(U"_x", U"0x")), -1);     // '_' before a digit
      QCOMPARE(sign(compareNatural(U"a/b", U"a\\b")), -1);  // two punctuation marks: code point
    }

    void sortsPresetNames() {
      std::vector<std::u32string> names = { U"Pad 10", U"pad 2", U"Bass 1", U"Pad 1", U"bass 01" };
      std::sort(names.begin(), names.end(), [](const std::u32string& a, const std::u32string& b) {
        return compareNatural(a, b) < 0;
      });
      QCOMPARE(names[0], std::u32string(U"bass 01"));
      QCOMPARE(names[1], std::u32string(U"Bass 1"));
      QCOMPARE(names[2], std::u32string(U"Pad 1"));
      QCOMPARE(names[3], std::u32string(U"pad 2"));
      QCOMPARE(names[4], std::u32string(U"Pad 10"));
    }
};

int runNaturalStringCompareTest(int argc, char** argv) {
  NaturalStringCompareTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "natural_string_compare_test.moc"
