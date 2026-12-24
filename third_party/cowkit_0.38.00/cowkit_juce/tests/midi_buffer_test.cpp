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

#include "cowkit_juce/juce_audio_basics/midi/MidiBuffer.h"

#include <QObject>
#include <QTest>

#include <limits>

#include <vector>

using cowkit::juce::MidiBuffer;
using cowkit::juce::MidiMessage;
using cowkit::juce::MidiMessageMetadata;

namespace {
  std::vector<int> positions(const MidiBuffer& buffer) {
    std::vector<int> result;
    for (const MidiMessageMetadata metadata : buffer)
      result.push_back(metadata.samplePosition);
    return result;
  }

  std::vector<int> notes(const MidiBuffer& buffer) {
    std::vector<int> result;
    for (const MidiMessageMetadata metadata : buffer)
      result.push_back(metadata.getMessage().getNoteNumber());
    return result;
  }
}

class MidiBufferTest : public QObject {
  Q_OBJECT

  private slots:
    // 0.35.0: JUCE's findNextSamplePosition: the first event at the position or after it
    void findNextSamplePositionAsJuce() {
      MidiBuffer buffer;
      buffer.addEvent(MidiMessage(0x90, 60, 100), 10);
      buffer.addEvent(MidiMessage(0x90, 61, 100), -5);
      buffer.addEvent(MidiMessage(0x90, 62, 100), 10);
      buffer.addEvent(MidiMessage(0x90, 63, 100), 40);
      QCOMPARE((*buffer.findNextSamplePosition(-100)).samplePosition, -5);
      QCOMPARE((*buffer.findNextSamplePosition(0)).samplePosition, 10);
      QCOMPARE(static_cast<int>((*buffer.findNextSamplePosition(10)).data[1]), 60);
      QCOMPARE((*buffer.findNextSamplePosition(11)).samplePosition, 40);
      QVERIFY(buffer.findNextSamplePosition(41) == buffer.cend());
    }

    void emptyBuffer() {
      MidiBuffer buffer;
      QVERIFY(buffer.isEmpty());
      QCOMPARE(buffer.getNumEvents(), 0);
      QCOMPARE(buffer.getFirstEventTime(), 0);
      QCOMPARE(buffer.getLastEventTime(), 0);
      QVERIFY(buffer.begin() == buffer.end());
    }

    void keepsTimeOrder() {
      MidiBuffer buffer;
      buffer.addEvent(MidiMessage(0x90, 1, 100), 30);
      buffer.addEvent(MidiMessage(0x90, 2, 100), 10);
      buffer.addEvent(MidiMessage(0x90, 3, 100), 20);
      QCOMPARE(positions(buffer), (std::vector<int>{ 10, 20, 30 }));
      QCOMPARE(notes(buffer), (std::vector<int>{ 2, 3, 1 }));
      QCOMPARE(buffer.getFirstEventTime(), 10);
      QCOMPARE(buffer.getLastEventTime(), 30);
    }

    void samePositionKeepsAddOrder() {
      MidiBuffer buffer;
      buffer.addEvent(MidiMessage(0x90, 1, 100), 5);
      buffer.addEvent(MidiMessage(0x90, 2, 100), 5);
      buffer.addEvent(MidiMessage(0x90, 0, 100), 0);
      buffer.addEvent(MidiMessage(0x90, 3, 100), 5);
      QCOMPARE(notes(buffer), (std::vector<int>{ 0, 1, 2, 3 }));
    }

    void storesMessageLength() {
      MidiBuffer buffer;
      buffer.addEvent(MidiMessage(0xd0, 50), 0);
      buffer.addEvent(MidiMessage(0xc0, 9, 99), 1);   // program change is 2 bytes
      buffer.addEvent(MidiMessage(0xe0, 0, 64), 2);
      std::vector<int> sizes;
      for (const MidiMessageMetadata metadata : buffer)
        sizes.push_back(metadata.numBytes);
      QCOMPARE(sizes, (std::vector<int>{ 2, 2, 3 }));
      QCOMPARE((*buffer.begin()).getMessage().getChannelPressureValue(), 50);
    }

    void ignoresNonStatusFirstByte() {
      MidiBuffer buffer;
      const unsigned char data[] = { 0x40, 1, 2 };
      buffer.addEvent(data, 3, 0);
      buffer.addEvent(nullptr, 3, 0);
      buffer.addEvent(data, 0, 0);
      QVERIFY(buffer.isEmpty());
    }

    void clearRange() {
      MidiBuffer buffer;
      for (int i = 0; i < 10; ++i)
        buffer.addEvent(MidiMessage(0x90, i, 100), i);
      buffer.clear(3, 4);   // removes 3, 4, 5, 6
      QCOMPARE(positions(buffer), (std::vector<int>{ 0, 1, 2, 7, 8, 9 }));
      buffer.clear(0, 0);
      QCOMPARE(buffer.getNumEvents(), 6);
      buffer.clear(-100, 101);   // removes 0
      QCOMPARE(buffer.getFirstEventTime(), 1);
      buffer.clear();
      QVERIFY(buffer.isEmpty());
    }

    // 0.15.1: ensureSize counts bytes, as JUCE's: what JUCE fits in that many bytes without
    // allocating (3-byte messages 9 bytes each, 1-byte ones 7) fits here too
    // 0.15.2: start + length past the largest int: the end is worked out in 64 bits
    void clearNearIntMax() {
      constexpr int kMax = std::numeric_limits<int>::max();
      MidiBuffer buffer;
      buffer.addEvent(MidiMessage(0x90, 1, 1), 10);
      buffer.addEvent(MidiMessage(0x90, 2, 1), kMax - 1);
      buffer.addEvent(MidiMessage(0x90, 3, 1), kMax);
      buffer.clear(kMax - 1, 100);
      QCOMPARE(buffer.getNumEvents(), 1);
      QCOMPARE(buffer.getLastEventTime(), 10);
      buffer.clear(std::numeric_limits<int>::min(), -5);   // nothing (an empty range)
      QCOMPARE(buffer.getNumEvents(), 1);
    }

    void ensureSizeAvoidsReallocation() {
      MidiBuffer buffer;
      buffer.ensureSize(64 * 9);
      buffer.addEvent(MidiMessage(0x90, 1, 1), 0);
      const unsigned char* first = (*buffer.begin()).data;
      for (int i = 0; i < 63; ++i)
        buffer.addEvent(MidiMessage(0x90, 1, 1), 100 + i);
      QCOMPARE((*buffer.begin()).data, first);

      MidiBuffer small;
      small.ensureSize(64 * 7);
      const unsigned char clock = 0xf8;
      small.addEvent(&clock, 1, 0);
      const unsigned char* small_first = (*small.begin()).data;
      for (int i = 0; i < 63; ++i)
        small.addEvent(&clock, 1, 1 + i);
      QCOMPARE(small.getNumEvents(), 64);
      QCOMPARE((*small.begin()).data, small_first);
    }

    // 0.15.1: the metadata starts empty (as JUCE's); getMessage() is a copy that outlives a change
    // of the buffer
    void metadataDefaultsAndCopy() {
      MidiMessageMetadata empty;
      QVERIFY(empty.data == nullptr);
      QCOMPARE(empty.numBytes, 0);
      QCOMPARE(empty.samplePosition, 0);

      MidiBuffer buffer;
      buffer.addEvent(MidiMessage(0x90, 60, 100), 5);
      MidiMessage copy = (*buffer.begin()).getMessage();
      for (int i = 0; i < 1000; ++i)
        buffer.addEvent(MidiMessage(0x80, 1, 1), 10 + i);   // moves the events
      buffer.clear();
      QCOMPARE(copy.getRawDataSize(), 3);
      QCOMPARE(static_cast<int>(copy.getRawData()[1]), 60);
    }
};

int runMidiBufferTest(int argc, char** argv) {
  MidiBufferTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "midi_buffer_test.moc"
