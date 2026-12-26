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

#include "cowkit_juce/juce_audio_basics/midi/MidiMessage.h"

#include <QObject>
#include <QTest>

#include <cstdint>

using cowkit::juce::MidiMessage;

class MidiMessageTest : public QObject {
  Q_OBJECT

  private slots:
    // 0.35.0: the time stamp (0 when made, kept by copies) and isActiveSense
    void timeStampAndActiveSense() {
      MidiMessage note = MidiMessage::noteOn(1, 60, 0.5f);
      QCOMPARE(note.getTimeStamp(), 0.0);
      note.setTimeStamp(12.5);
      MidiMessage copy = note;
      QCOMPARE(copy.getTimeStamp(), 12.5);
      QVERIFY(!note.isActiveSense());
      std::uint8_t sense = 0xfe;
      QVERIFY(MidiMessage(&sense, 1).isActiveSense());
      QVERIFY(!MidiMessage(nullptr, 0).isActiveSense());
    }

    void noteOnBytes() {
      MidiMessage m = MidiMessage::noteOn(3, 60, static_cast<std::uint8_t>(100));
      QCOMPARE(m.getRawDataSize(), 3);
      QCOMPARE(int(m.getRawData()[0]), 0x92);
      QCOMPARE(m.getChannel(), 3);
      QCOMPARE(m.getNoteNumber(), 60);
      QCOMPARE(int(m.getVelocity()), 100);
      QVERIFY(m.isNoteOn());
      QVERIFY(!m.isNoteOff());
    }

    void noteOnVelocityZeroIsNoteOff() {
      MidiMessage m(0x90, 64, 0);
      QVERIFY(!m.isNoteOn());
      QVERIFY(m.isNoteOn(true));
      QVERIFY(m.isNoteOff());
      QVERIFY(!m.isNoteOff(false));
    }

    void noteOffMessages() {
      MidiMessage m = MidiMessage::noteOff(16, 127);
      QCOMPARE(int(m.getRawData()[0]), 0x8f);
      QCOMPARE(m.getChannel(), 16);
      QCOMPARE(int(m.getVelocity()), 0);
      QCOMPARE(int(MidiMessage::noteOff(1, 5, 0.5f).getVelocity()), 64);
      QCOMPARE(m.getNoteNumber(), 127);
      // note number is masked to 7 bits
      QCOMPARE(MidiMessage::noteOn(1, 128 + 7, 1.0f).getNoteNumber(), 7);
    }

    void floatVelocityRounding() {
      QCOMPARE(int(MidiMessage::floatValueToMidiByte(0.0f)), 0);
      QCOMPARE(int(MidiMessage::floatValueToMidiByte(1.0f)), 127);
      QCOMPARE(int(MidiMessage::floatValueToMidiByte(0.5f)), 64);   // 63.5: halfway, to even
      // 0.5 is the only float velocity whose v * 127 is exactly halfway (63.5), so halfway
      // rounding cannot be told apart from round-half-up through this function.
      QCOMPARE(int(MidiMessage::floatValueToMidiByte(0.25f)), 32);  // 31.75
      QCOMPARE(int(MidiMessage::floatValueToMidiByte(0.125f)), 16); // 15.875
      QCOMPARE(int(MidiMessage::floatValueToMidiByte(2.0f)), 127);  // clamped
      QCOMPARE(int(MidiMessage::floatValueToMidiByte(-1.0f)), 0);   // clamped
      // every byte value survives byte -> float -> byte
      for (int v = 0; v < 128; ++v) {
        MidiMessage m(0x90, 60, v);
        QCOMPARE(int(MidiMessage::floatValueToMidiByte(m.getFloatVelocity())), v);
      }
    }

    void velocityOnlyForNotes() {
      QCOMPARE(int(MidiMessage(0xb0, 7, 99).getVelocity()), 0);
      QCOMPARE(int(MidiMessage(0xa0, 60, 99).getVelocity()), 0);
      QCOMPARE(MidiMessage(0x90, 60, 127).getFloatVelocity(), 1.0f);
    }

    void channelOfSystemMessages() {
      QCOMPARE(MidiMessage(0xf8, 0, 0).getChannel(), 0);
      QCOMPARE(MidiMessage(0xb9, 1, 1).getChannel(), 10);
    }

    void controllerAndPedals() {
      MidiMessage cc(0xb1, 64, 64);
      QVERIFY(cc.isController());
      QVERIFY(cc.isControllerOfType(64));
      QCOMPARE(cc.getControllerNumber(), 64);
      QCOMPARE(cc.getControllerValue(), 64);
      QVERIFY(cc.isSustainPedalOn());
      QVERIFY(!MidiMessage(0xb1, 64, 63).isSustainPedalOn());
      QVERIFY(MidiMessage(0xb1, 66, 127).isSostenutoPedalOn());
      QVERIFY(!MidiMessage(0xb1, 66, 0).isSostenutoPedalOn());
      QVERIFY(!MidiMessage(0x91, 64, 127).isSustainPedalOn());
      QVERIFY(MidiMessage(0xb0, 123, 0).isAllNotesOff());
      QVERIFY(!MidiMessage(0xb0, 120, 0).isAllNotesOff());
    }

    void pressureAndPitchWheel() {
      QCOMPARE(MidiMessage(0xa0, 60, 33).getAfterTouchValue(), 33);
      MidiMessage pressure(0xd5, 77);
      QCOMPARE(pressure.getRawDataSize(), 2);
      QCOMPARE(pressure.getChannelPressureValue(), 77);
      QCOMPARE(pressure.getChannel(), 6);
      QCOMPARE(MidiMessage(0xe0, 0x00, 0x40).getPitchWheelValue(), 8192);
      QCOMPARE(MidiMessage(0xe0, 0x7f, 0x7f).getPitchWheelValue(), 16383);
      QCOMPARE(MidiMessage(0xe0, 0x01, 0x00).getPitchWheelValue(), 1);
    }

    void fromRawData() {
      const std::uint8_t bytes[] = { 0x93, 61, 70, 0x55 };
      MidiMessage m(bytes, 4);
      QCOMPARE(m.getRawDataSize(), 3);
      QCOMPARE(m.getChannel(), 4);
      QCOMPARE(m.getNoteNumber(), 61);
      QCOMPARE(int(m.getVelocity()), 70);
      MidiMessage short_message(bytes, 2);
      QCOMPARE(short_message.getRawDataSize(), 2);
      QCOMPARE(int(short_message.getRawData()[2]), 0);
    }

    // 0.15.2: a null data pointer is an empty message
    void fromNullData() {
      MidiMessage message(nullptr, 3);
      QCOMPARE(message.getRawDataSize(), 0);
    }

    // 0.15.2: values far outside 0..1 give 0 or 127 (lrint is never given more than a long holds)
    void floatVelocityFarOutside() {
      QCOMPARE(static_cast<int>(MidiMessage::floatValueToMidiByte(1.0e10f)), 127);
      QCOMPARE(static_cast<int>(MidiMessage::floatValueToMidiByte(3.0e38f)), 127);
      QCOMPARE(static_cast<int>(MidiMessage::floatValueToMidiByte(-1.0e10f)), 0);
      QCOMPARE(static_cast<int>(MidiMessage::floatValueToMidiByte(1.5f)), 127);
      QCOMPARE(static_cast<int>(MidiMessage::floatValueToMidiByte(-0.5f)), 0);
    }

    void messageLengths() {
      QCOMPARE(MidiMessage::getMessageLengthFromFirstByte(0x80), 3);
      QCOMPARE(MidiMessage::getMessageLengthFromFirstByte(0xbf), 3);
      QCOMPARE(MidiMessage::getMessageLengthFromFirstByte(0xc3), 2);
      QCOMPARE(MidiMessage::getMessageLengthFromFirstByte(0xd0), 2);
      QCOMPARE(MidiMessage::getMessageLengthFromFirstByte(0xe7), 3);
      QCOMPARE(MidiMessage::getMessageLengthFromFirstByte(0xf1), 2);
      QCOMPARE(MidiMessage::getMessageLengthFromFirstByte(0xf2), 3);
      QCOMPARE(MidiMessage::getMessageLengthFromFirstByte(0xf3), 2);
      QCOMPARE(MidiMessage::getMessageLengthFromFirstByte(0xf8), 1);
    }

    // 0.4.0
    void controllerPitchPressureAftertouch() {
      MidiMessage cc = MidiMessage::controllerEvent(2, 74, 100);
      QCOMPARE(cc.getRawDataSize(), 3);
      QCOMPARE(int(cc.getRawData()[0]), 0xb1);
      QVERIFY(cc.isController());
      QCOMPARE(cc.getControllerNumber(), 74);
      QCOMPARE(cc.getControllerValue(), 100);
      QCOMPARE(MidiMessage::controllerEvent(1, 130, 200).getControllerNumber(), 130 & 127);
      QCOMPARE(MidiMessage::controllerEvent(1, 130, 200).getControllerValue(), 200 & 127);

      MidiMessage bend = MidiMessage::pitchWheel(16, 0x3fff);
      QCOMPARE(int(bend.getRawData()[0]), 0xef);
      QCOMPARE(bend.getPitchWheelValue(), 0x3fff);
      QCOMPARE(MidiMessage::pitchWheel(1, 8192).getPitchWheelValue(), 8192);
      QCOMPARE(MidiMessage::pitchWheel(1, 0x4000 + 5).getPitchWheelValue(), 5);   // masked

      MidiMessage pressure = MidiMessage::channelPressureChange(3, 64);
      QCOMPARE(pressure.getRawDataSize(), 2);
      QCOMPARE(int(pressure.getRawData()[0]), 0xd2);
      QCOMPARE(pressure.getChannelPressureValue(), 64);

      MidiMessage poly = MidiMessage::aftertouchChange(4, 60, 99);
      QCOMPARE(int(poly.getRawData()[0]), 0xa3);
      QCOMPARE(poly.getNoteNumber(), 60);
      QCOMPARE(poly.getAfterTouchValue(), 99);
    }
    // a channel outside 1..16 is clamped (0.4.0; it used to wrap)
    void channelClamped() {
      QCOMPARE(MidiMessage::noteOn(0, 60, std::uint8_t(1)).getChannel(), 1);
      QCOMPARE(MidiMessage::noteOn(-5, 60, std::uint8_t(1)).getChannel(), 1);
      QCOMPARE(MidiMessage::noteOn(17, 60, std::uint8_t(1)).getChannel(), 16);
      QCOMPARE(MidiMessage::controllerEvent(40, 1, 1).getChannel(), 16);
    }
};

int runMidiMessageTest(int argc, char** argv) {
  MidiMessageTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "midi_message_test.moc"
