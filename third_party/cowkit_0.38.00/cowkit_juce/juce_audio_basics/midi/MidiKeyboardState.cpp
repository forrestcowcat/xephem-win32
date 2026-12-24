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

#include <algorithm>
#include <chrono>
#include <cmath>

namespace cowkit::juce {

  namespace {
    constexpr int kNumNotes = 128;
    // Queued notes older than this are dropped when a new one is queued (no audio running).
    constexpr int kMaxQueueAgeMs = 500;

    bool isValidNote(int note) noexcept {
      return note >= 0 && note < kNumNotes;
    }

    bool isValidChannel(int channel) noexcept {
      return channel >= 1 && channel <= 16;
    }

    int millisecondCounter() noexcept {
      using namespace std::chrono;
      auto ms = duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
      return static_cast<int>(static_cast<std::uint32_t>(ms));
    }
  } // namespace

  MidiKeyboardState::MidiKeyboardState() noexcept {
    for (auto& state : note_states_)
      state.store(0, std::memory_order_relaxed);
  }

  void MidiKeyboardState::reset() {
    std::lock_guard<std::recursive_mutex> guard(lock_);
    for (auto& state : note_states_)
      state.store(0, std::memory_order_relaxed);
    events_to_add_.clear();
  }

  bool MidiKeyboardState::isNoteOn(int midi_channel, int midi_note_number) const noexcept {
    if (!isValidNote(midi_note_number) || !isValidChannel(midi_channel))
      return false;
    return (note_states_[midi_note_number].load(std::memory_order_relaxed) & (1 << (midi_channel - 1))) != 0;
  }

  bool MidiKeyboardState::isNoteOnForChannels(int midi_channel_mask, int midi_note_number) const noexcept {
    if (!isValidNote(midi_note_number))
      return false;
    return (note_states_[midi_note_number].load(std::memory_order_relaxed) & midi_channel_mask) != 0;
  }

  void MidiKeyboardState::queueEvent(const MidiMessage& message) {
    int now = millisecondCounter();
    events_to_add_.addEvent(message, now);
    // (0.15.2: now - 500 worked out as JUCE's 32-bit counter wraps round, without the signed overflow
    // when now is within 500 ms past the counter's turn to negative)
    int oldest = static_cast<int>(static_cast<std::uint32_t>(now) - static_cast<std::uint32_t>(kMaxQueueAgeMs));
    events_to_add_.clear(0, oldest);
  }

  void MidiKeyboardState::noteOn(int midi_channel, int midi_note_number, float velocity) {
    std::lock_guard<std::recursive_mutex> guard(lock_);
    if (!isValidNote(midi_note_number) || !isValidChannel(midi_channel))
      return;

    queueEvent(MidiMessage::noteOn(midi_channel, midi_note_number, velocity));
    noteOnInternal(midi_channel, midi_note_number);
  }

  void MidiKeyboardState::noteOff(int midi_channel, int midi_note_number, float /*velocity*/) {
    std::lock_guard<std::recursive_mutex> guard(lock_);
    noteOffLocked(midi_channel, midi_note_number);
  }

  void MidiKeyboardState::noteOffLocked(int midi_channel, int midi_note_number) {
    if (!isNoteOn(midi_channel, midi_note_number))
      return;

    queueEvent(MidiMessage::noteOff(midi_channel, midi_note_number));
    noteOffInternal(midi_channel, midi_note_number);
  }

  void MidiKeyboardState::allNotesOff(int midi_channel) {
    std::lock_guard<std::recursive_mutex> guard(lock_);
    int first = midi_channel <= 0 ? 1 : midi_channel;
    int last = midi_channel <= 0 ? 16 : midi_channel;
    for (int channel = first; channel <= last; ++channel) {
      for (int note = 0; note < kNumNotes; ++note)
        noteOffLocked(channel, note);
    }
  }

  void MidiKeyboardState::noteOnInternal(int midi_channel, int midi_note_number) {
    if (!isValidNote(midi_note_number) || !isValidChannel(midi_channel))
      return;
    note_states_[midi_note_number].fetch_or(static_cast<std::uint16_t>(1 << (midi_channel - 1)),
                                            std::memory_order_relaxed);
  }

  void MidiKeyboardState::noteOffInternal(int midi_channel, int midi_note_number) {
    if (!isNoteOn(midi_channel, midi_note_number))
      return;
    note_states_[midi_note_number].fetch_and(static_cast<std::uint16_t>(~(1 << (midi_channel - 1))),
                                             std::memory_order_relaxed);
  }

  void MidiKeyboardState::processNextMidiEvent(const MidiMessage& message) {
    if (message.isNoteOn()) {
      noteOnInternal(message.getChannel(), message.getNoteNumber());
    }
    else if (message.isNoteOff()) {
      noteOffInternal(message.getChannel(), message.getNoteNumber());
    }
    else if (message.isAllNotesOff()) {
      for (int note = 0; note < kNumNotes; ++note)
        noteOffInternal(message.getChannel(), note);
    }
  }

  void MidiKeyboardState::processNextMidiBuffer(MidiBuffer& buffer, int start_sample, int num_samples,
                                                bool inject_indirect_events) {
    std::lock_guard<std::recursive_mutex> guard(lock_);

    for (const MidiMessageMetadata metadata : buffer)
      processNextMidiEvent(metadata.getMessage());

    if (inject_indirect_events && !events_to_add_.isEmpty()) {
      int first_time = events_to_add_.getFirstEventTime();
      double time_span = events_to_add_.getLastEventTime() + 1.0 - first_time;
      double scale = num_samples / time_span;

      for (const MidiMessageMetadata metadata : events_to_add_) {
        long offset = std::lrint((metadata.samplePosition - first_time) * scale);
        int position = static_cast<int>(std::min<long>(num_samples - 1, std::max<long>(0, offset)));
        buffer.addEvent(metadata.data, metadata.numBytes, start_sample + position);
      }
    }

    events_to_add_.clear();
  }

} // namespace cowkit::juce
