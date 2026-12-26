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

#include "cowkit_juce/juce_audio_basics/midi/MidiKeyboardState.h"

#include <QObject>
#include <QTest>

#include <chrono>
#include <thread>
#include <vector>

using cowkit::juce::MidiBuffer;
using cowkit::juce::MidiKeyboardState;
using cowkit::juce::MidiMessage;
using cowkit::juce::MidiMessageMetadata;

class MidiKeyboardStateTest : public QObject {
  Q_OBJECT

  private slots:
    void noteOnOffState() {
      MidiKeyboardState state;
      QVERIFY(!state.isNoteOn(1, 60));
      state.noteOn(1, 60, 0.8f);
      state.noteOn(16, 60, 0.8f);
      QVERIFY(state.isNoteOn(1, 60));
      QVERIFY(state.isNoteOn(16, 60));
      QVERIFY(!state.isNoteOn(2, 60));
      QVERIFY(state.isNoteOnForChannels(0x0001, 60));
      QVERIFY(state.isNoteOnForChannels(0x8000, 60));
      QVERIFY(!state.isNoteOnForChannels(0x7ffe, 60));
      QVERIFY(state.isNoteOnForChannels(0xffff, 60));
      state.noteOff(1, 60, 0.0f);
      QVERIFY(!state.isNoteOn(1, 60));
      QVERIFY(state.isNoteOn(16, 60));
    }

    void outOfRange() {
      MidiKeyboardState state;
      state.noteOn(1, 128, 1.0f);
      state.noteOn(1, -1, 1.0f);
      state.noteOn(0, 60, 1.0f);
      state.noteOn(17, 60, 1.0f);
      QVERIFY(!state.isNoteOn(1, 128));
      QVERIFY(!state.isNoteOnForChannels(0xffff, 60));
      QVERIFY(!state.isNoteOnForChannels(0xffff, 128));
      MidiBuffer buffer;
      state.processNextMidiBuffer(buffer, 0, 512, true);
      QVERIFY(buffer.isEmpty());
    }

    void injectsQueuedNotes() {
      MidiKeyboardState state;
      state.noteOn(2, 64, 0.5f);
      state.noteOff(2, 64, 0.9f);
      state.noteOff(2, 65, 0.9f);   // not down: nothing queued
      MidiBuffer buffer;
      state.processNextMidiBuffer(buffer, 100, 256, true);
      std::vector<MidiMessage> messages;
      for (const MidiMessageMetadata metadata : buffer) {
        QVERIFY(metadata.samplePosition >= 100 && metadata.samplePosition < 356);
        messages.push_back(metadata.getMessage());
      }
      QCOMPARE(int(messages.size()), 2);
      QVERIFY(messages[0].isNoteOn());
      QCOMPARE(messages[0].getChannel(), 2);
      QCOMPARE(int(messages[0].getVelocity()), 64);
      QVERIFY(messages[1].isNoteOff());
      QCOMPARE(int(messages[1].getVelocity()), 0);   // note off is queued without velocity
      // the queue was emptied
      MidiBuffer next;
      state.processNextMidiBuffer(next, 0, 256, true);
      QVERIFY(next.isEmpty());
    }

    void spreadsNotesOverBlock() {
      MidiKeyboardState state;
      state.noteOn(1, 60, 1.0f);
      std::this_thread::sleep_for(std::chrono::milliseconds(40));
      state.noteOn(1, 61, 1.0f);
      MidiBuffer buffer;
      state.processNextMidiBuffer(buffer, 0, 1000, true);
      std::vector<int> positions;
      for (const MidiMessageMetadata metadata : buffer)
        positions.push_back(metadata.samplePosition);
      QCOMPARE(int(positions.size()), 2);
      QCOMPARE(positions[0], 0);
      // second note: about 40 / 41 of the block later (sleep can overshoot)
      QVERIFY(positions[1] > 800 && positions[1] <= 999);
    }

    void noInjectStillClearsQueue() {
      MidiKeyboardState state;
      state.noteOn(1, 60, 1.0f);
      MidiBuffer buffer;
      state.processNextMidiBuffer(buffer, 0, 128, false);
      QVERIFY(buffer.isEmpty());
      state.processNextMidiBuffer(buffer, 0, 128, true);
      QVERIFY(buffer.isEmpty());
      QVERIFY(state.isNoteOn(1, 60));
    }

    void followsIncomingMessages() {
      MidiKeyboardState state;
      MidiBuffer buffer;
      buffer.addEvent(MidiMessage(0x93, 50, 90), 0);
      buffer.addEvent(MidiMessage(0x93, 51, 90), 1);
      buffer.addEvent(MidiMessage(0x93, 52, 90), 2);
      state.processNextMidiBuffer(buffer, 0, 64, true);
      QVERIFY(state.isNoteOn(4, 50) && state.isNoteOn(4, 51) && state.isNoteOn(4, 52));
      QCOMPARE(buffer.getNumEvents(), 3);   // incoming messages are left in the buffer

      MidiBuffer offs;
      offs.addEvent(MidiMessage(0x83, 50, 0), 0);     // note off
      offs.addEvent(MidiMessage(0x93, 51, 0), 0);     // note on with velocity 0
      state.processNextMidiBuffer(offs, 0, 64, true);
      QVERIFY(!state.isNoteOn(4, 50));
      QVERIFY(!state.isNoteOn(4, 51));
      QVERIFY(state.isNoteOn(4, 52));

      MidiBuffer all_off;
      all_off.addEvent(MidiMessage(0xb3, 123, 0), 0);
      state.processNextMidiBuffer(all_off, 0, 64, true);
      QVERIFY(!state.isNoteOn(4, 52));
    }

    void allNotesOffAndReset() {
      MidiKeyboardState state;
      state.noteOn(1, 10, 1.0f);
      state.noteOn(2, 10, 1.0f);
      state.noteOn(3, 11, 1.0f);
      state.allNotesOff(2);
      QVERIFY(state.isNoteOn(1, 10) && !state.isNoteOn(2, 10));
      state.allNotesOff(0);
      QVERIFY(!state.isNoteOnForChannels(0xffff, 10) && !state.isNoteOnForChannels(0xffff, 11));
      MidiBuffer buffer;
      state.processNextMidiBuffer(buffer, 0, 512, true);
      int ons = 0, offs = 0;
      for (const MidiMessageMetadata metadata : buffer) {
        MidiMessage m = metadata.getMessage();
        ons += m.isNoteOn();
        offs += m.isNoteOff();
      }
      QCOMPARE(ons, 3);
      QCOMPARE(offs, 3);

      state.noteOn(1, 1, 1.0f);
      state.reset();
      QVERIFY(!state.isNoteOn(1, 1));
      MidiBuffer after_reset;
      state.processNextMidiBuffer(after_reset, 0, 512, true);
      QVERIFY(after_reset.isEmpty());
    }

    void threads() {
      // user interface thread presses keys while the audio thread takes blocks
      MidiKeyboardState state;
      int injected = 0;
      std::thread ui([&state] {
        for (int i = 0; i < 2000; ++i) {
          state.noteOn(1 + i % 16, i % 128, 0.7f);
          state.noteOff(1 + i % 16, i % 128, 0.0f);
        }
      });
      for (int block = 0; block < 2000; ++block) {
        MidiBuffer buffer;
        state.processNextMidiBuffer(buffer, 0, 64, true);
        injected += buffer.getNumEvents();
      }
      ui.join();
      MidiBuffer rest;
      state.processNextMidiBuffer(rest, 0, 64, true);
      injected += rest.getNumEvents();
      QCOMPARE(injected, 4000);
      QVERIFY(!state.isNoteOnForChannels(0xffff, 0));
    }
};

int runMidiKeyboardStateTest(int argc, char** argv) {
  MidiKeyboardStateTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "midi_keyboard_state_test.moc"
