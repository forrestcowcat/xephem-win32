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

#include "cowkit_juce/juce_audio_devices/midi_io/MidiMessageCollector.h"
#include "cowkit_juce/juce_core/maths/BigInteger.h"
#include "cowkit_juce/juce_core/time/Time.h"

#include <QObject>
#include <QTest>

#include <thread>

using cowkit::juce::BigInteger;
using cowkit::juce::MidiBuffer;
using cowkit::juce::MidiMessage;
using cowkit::juce::MidiMessageCollector;
using cowkit::juce::Time;

// 0.35.0: MidiMessageCollector (JUCE's; also compared with JUCE's own under a fake clock, not shipped), Time,
// BigInteger.
class MidiMessageCollectorTest : public QObject {
  Q_OBJECT

  private slots:
    void timeGoesForward() {
      double first = Time::getMillisecondCounterHiRes();
      std::this_thread::sleep_for(std::chrono::milliseconds(20));
      double second = Time::getMillisecondCounterHiRes();
      QVERIFY(second - first >= 19.0);
      QVERIFY(second - first < 1000.0);
    }

    // a message stamped now, read in a block soon after: towards the end of the block (fewer source samples
    // than the block), in the block, the queue then empty
    void messageLandsInTheBlock() {
      MidiMessageCollector collector;
      collector.reset(48000.0);
      MidiMessage note = MidiMessage::noteOn(1, 60, 1.0f);
      note.setTimeStamp(Time::getMillisecondCounterHiRes() * 0.001);
      collector.addMessageToQueue(note);
      MidiBuffer block;
      collector.removeNextBlockOfMessages(block, 4096);
      QCOMPARE(block.getNumEvents(), 1);
      int position = (*block.begin()).samplePosition;
      QVERIFY(position >= 0 && position < 4096);
      QVERIFY(position > 4096 - 48 * 50);   // (under 50 ms went by)
      MidiBuffer next;
      collector.removeNextBlockOfMessages(next, 4096);
      QVERIFY(next.isEmpty());
    }

    // more time than the block: squeezed in, in order, all inside it
    void longGapIsSqueezed() {
      MidiMessageCollector collector;
      collector.reset(1000.0);
      double start = Time::getMillisecondCounterHiRes() * 0.001;
      for (int i = 0; i < 5; ++i) {
        MidiMessage note = MidiMessage::noteOn(1, 60 + i, 1.0f);
        note.setTimeStamp(start + 0.02 * i);
        collector.handleIncomingMidiMessage(nullptr, note);
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(120));
      MidiBuffer block;
      collector.removeNextBlockOfMessages(block, 16);
      QCOMPARE(block.getNumEvents(), 5);
      int last = -1;
      int note = 60;
      for (auto event : block) {
        QVERIFY(event.samplePosition >= last && event.samplePosition <= 15);
        QCOMPARE(static_cast<int>(event.data[1]), note++);
        last = event.samplePosition;
      }
    }

    // more than a second of samples ahead: the oldest messages dropped; reset empties the queue
    void oldMessagesDroppedAndReset() {
      MidiMessageCollector collector;
      collector.reset(100.0);
      double start = Time::getMillisecondCounterHiRes() * 0.001;
      MidiMessage early = MidiMessage::noteOn(1, 60, 1.0f);
      early.setTimeStamp(start + 0.05);
      MidiMessage late = MidiMessage::noteOn(1, 61, 1.0f);
      late.setTimeStamp(start + 3.0);   // 300 samples: the ones below 200 go
      collector.addMessageToQueue(early);
      collector.addMessageToQueue(late);
      MidiBuffer block;
      collector.removeNextBlockOfMessages(block, 1000);
      QCOMPARE(block.getNumEvents(), 1);
      QCOMPARE(static_cast<int>((*block.begin()).data[1]), 61);

      collector.addMessageToQueue(early);
      collector.reset(100.0);
      MidiBuffer after_reset;
      collector.removeNextBlockOfMessages(after_reset, 1000);
      QVERIFY(after_reset.isEmpty());
    }

    void bigIntegerAsJuce() {
      BigInteger bits;
      QVERIFY(bits.isZero());
      QCOMPARE(bits.getHighestBit(), -1);
      // (0.36.0) findNextSetBit
      QCOMPARE(bits.findNextSetBit(0), -1);
      {
        BigInteger some;
        some.setBit(3);
        some.setBit(40);
        QCOMPARE(some.findNextSetBit(0), 3);
        QCOMPARE(some.findNextSetBit(3), 3);
        QCOMPARE(some.findNextSetBit(4), 40);
        QCOMPARE(some.findNextSetBit(41), -1);
        QCOMPARE(some.findNextSetBit(-5), 3);
      }
      bits.setRange(0, 2, true);
      bits.setBit(40);
      QCOMPARE(bits.countNumberOfSetBits(), 3);
      QCOMPARE(bits.getHighestBit(), 40);
      QVERIFY(bits[1] && !bits[2] && bits[40] && !bits[-1] && !bits[500]);
      bits.clearBit(40);
      BigInteger two;
      two.setRange(-3, 5, true);   // (JUCE: from 0, two bits)
      QVERIFY(bits == two);
      two.setBit(1, false);
      QVERIFY(bits != two);
      bits.clear();
      QVERIFY(bits.isZero());
    }
};

int runMidiMessageCollectorTest(int argc, char** argv) {
  MidiMessageCollectorTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "midi_message_collector_test.moc"
