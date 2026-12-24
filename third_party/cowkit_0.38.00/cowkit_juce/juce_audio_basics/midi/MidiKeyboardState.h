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

#pragma once

#include "cowkit_juce/juce_audio_basics/midi/MidiBuffer.h"
#include "cowkit_juce/juce_audio_basics/midi/MidiMessage.h"

#include <atomic>
#include <cstdint>
#include <mutex>

namespace cowkit::juce {

  // Which keys are down on each of the 16 MIDI channels, plus notes played from a user interface
  // (an on-screen keyboard, the computer keyboard) that are waiting to be put into the audio
  // stream. noteOn / noteOff are called from the user interface thread, processNextMidiBuffer
  // from the audio thread; both take the same lock.
  class MidiKeyboardState {
    public:
      MidiKeyboardState() noexcept;

      MidiKeyboardState(const MidiKeyboardState&) = delete;
      MidiKeyboardState& operator=(const MidiKeyboardState&) = delete;

      // Clears all key states and the waiting notes.
      void reset();

      // channel is 1..16, note is 0..127. Out-of-range notes are false.
      bool isNoteOn(int midi_channel, int midi_note_number) const noexcept;
      // channel_mask: bit 0 is channel 1, bit 15 is channel 16.
      bool isNoteOnForChannels(int midi_channel_mask, int midi_note_number) const noexcept;

      // Marks the key down and queues a note on for the next processNextMidiBuffer call.
      void noteOn(int midi_channel, int midi_note_number, float velocity);
      // If the key is down: marks it up and queues a note off (sent with velocity 0; the
      // velocity given here is not put into the message).
      void noteOff(int midi_channel, int midi_note_number, float velocity);
      // midi_channel 1..16, or 0 or less for all channels.
      void allNotesOff(int midi_channel);

      // Updates the key states from a note on, note off or all-notes-off message.
      void processNextMidiEvent(const MidiMessage& message);

      // Updates the key states from every message in the buffer. If inject_indirect_events is
      // true, the queued user interface notes are then added to the buffer, spread over
      // start_sample .. start_sample + num_samples - 1 in proportion to when they were played.
      // The queue is emptied either way.
      void processNextMidiBuffer(MidiBuffer& buffer, int start_sample, int num_samples,
                                 bool inject_indirect_events);

    private:
      void noteOnInternal(int midi_channel, int midi_note_number);
      void noteOffInternal(int midi_channel, int midi_note_number);
      void noteOffLocked(int midi_channel, int midi_note_number);
      void queueEvent(const MidiMessage& message);

      std::recursive_mutex lock_;
      std::atomic<std::uint16_t> note_states_[128];
      // Queued user interface notes; positions are milliseconds of a steady clock.
      MidiBuffer events_to_add_;
  };

} // namespace cowkit::juce
