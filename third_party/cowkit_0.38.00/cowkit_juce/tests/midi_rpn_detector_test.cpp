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

#include "cowkit_juce/juce_audio_basics/midi/MidiRPNDetector.h"

#include <QObject>
#include <QTest>

using cowkit::juce::MidiRPNDetector;
using cowkit::juce::MidiRPNMessage;

class MidiRPNDetectorTest : public QObject {
  Q_OBJECT

  private slots:
    void sevenBitRpn() {
      MidiRPNDetector detector;
      MidiRPNMessage rpn;
      QVERIFY(!detector.parseControllerMessage(2, 101, 0, rpn));
      QVERIFY(!detector.parseControllerMessage(2, 100, 7, rpn));
      QVERIFY(detector.parseControllerMessage(2, 6, 42, rpn));
      QCOMPARE(rpn.channel, 2);
      QCOMPARE(rpn.parameterNumber, 7);
      QCOMPARE(rpn.value, 42);
      QVERIFY(!rpn.isNRPN);
      QVERIFY(!rpn.is14BitValue);
    }

    void fourteenBitRpnLsbBeforeMsb() {
      MidiRPNDetector detector;
      MidiRPNMessage rpn;
      QVERIFY(!detector.parseControllerMessage(1, 100, 44, rpn));
      QVERIFY(!detector.parseControllerMessage(1, 101, 2, rpn));
      QVERIFY(!detector.parseControllerMessage(1, 38, 94, rpn));
      QVERIFY(detector.parseControllerMessage(1, 6, 1, rpn));
      QCOMPARE(rpn.parameterNumber, 300);
      QCOMPARE(rpn.value, 222);
      QVERIFY(rpn.is14BitValue);
    }

    void lsbAfterMsbIsNotReported() {
      MidiRPNDetector detector;
      MidiRPNMessage rpn;
      detector.parseControllerMessage(1, 101, 0, rpn);
      detector.parseControllerMessage(1, 100, 0, rpn);
      QVERIFY(detector.parseControllerMessage(1, 6, 12, rpn));
      QVERIFY(!detector.parseControllerMessage(1, 38, 5, rpn));
      // a second data entry MSB now carries the LSB seen before it
      QVERIFY(detector.parseControllerMessage(1, 6, 12, rpn));
      QVERIFY(rpn.is14BitValue);
      QCOMPARE(rpn.value, (12 << 7) + 5);
    }

    void parameterNumberClearsValue() {
      MidiRPNDetector detector;
      MidiRPNMessage rpn;
      detector.parseControllerMessage(1, 38, 5, rpn);
      detector.parseControllerMessage(1, 101, 0, rpn);
      detector.parseControllerMessage(1, 100, 6, rpn);
      QVERIFY(detector.parseControllerMessage(1, 6, 15, rpn));
      QVERIFY(!rpn.is14BitValue);
      QCOMPARE(rpn.value, 15);
    }

    void channelsAreSeparate() {
      MidiRPNDetector detector;
      MidiRPNMessage rpn;
      detector.parseControllerMessage(1, 101, 0, rpn);
      detector.parseControllerMessage(16, 101, 0, rpn);
      detector.parseControllerMessage(1, 100, 6, rpn);
      QVERIFY(!detector.parseControllerMessage(16, 6, 3, rpn));   // channel 16 has no LSB yet
      detector.parseControllerMessage(16, 100, 0, rpn);
      QVERIFY(detector.parseControllerMessage(1, 6, 15, rpn));
      QCOMPARE(rpn.channel, 1);
      QCOMPARE(rpn.parameterNumber, 6);
      QVERIFY(detector.parseControllerMessage(16, 6, 2, rpn));
      QCOMPARE(rpn.channel, 16);
      QCOMPARE(rpn.parameterNumber, 0);
      QCOMPARE(rpn.value, 2);
    }

    void wrongOrderAndUnrelatedControllers() {
      MidiRPNDetector detector;
      MidiRPNMessage rpn;
      QVERIFY(!detector.parseControllerMessage(2, 6, 42, rpn));
      QVERIFY(!detector.parseControllerMessage(2, 101, 0, rpn));
      QVERIFY(!detector.parseControllerMessage(2, 100, 7, rpn));
      QVERIFY(!detector.parseControllerMessage(2, 1, 99, rpn));    // mod wheel in between
      QVERIFY(!detector.parseControllerMessage(2, 74, 99, rpn));
      QVERIFY(detector.parseControllerMessage(2, 6, 42, rpn));
      QCOMPARE(rpn.parameterNumber, 7);
    }

    void nrpn() {
      MidiRPNDetector detector;
      MidiRPNMessage rpn;
      detector.parseControllerMessage(3, 99, 1, rpn);
      detector.parseControllerMessage(3, 98, 2, rpn);
      QVERIFY(detector.parseControllerMessage(3, 6, 9, rpn));
      QVERIFY(rpn.isNRPN);
      QCOMPARE(rpn.parameterNumber, (1 << 7) + 2);
    }

    void resetAndBadChannel() {
      MidiRPNDetector detector;
      MidiRPNMessage rpn;
      detector.parseControllerMessage(1, 101, 0, rpn);
      detector.parseControllerMessage(1, 100, 0, rpn);
      detector.reset();
      QVERIFY(!detector.parseControllerMessage(1, 6, 2, rpn));
      QVERIFY(!detector.parseControllerMessage(0, 6, 2, rpn));
      QVERIFY(!detector.parseControllerMessage(17, 6, 2, rpn));
    }
};

int runMidiRPNDetectorTest(int argc, char** argv) {
  MidiRPNDetectorTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "midi_rpn_detector_test.moc"
