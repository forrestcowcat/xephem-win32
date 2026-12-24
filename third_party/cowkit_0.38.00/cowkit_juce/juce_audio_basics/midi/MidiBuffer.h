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

#include "cowkit_juce/juce_audio_basics/midi/MidiMessage.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace cowkit::juce {

  // One event of a MidiBuffer, as seen while iterating it.
  // data points into the buffer itself: it is valid only until the buffer is changed (addEvent,
  // clear, ensureSize may move the events), as JUCE's. getMessage() copies the bytes into a
  // MidiMessage of its own (MidiMessage keeps its bytes inside it), which stays valid after that.
  // (0.15.1: the members start as JUCE's, null and 0; requested by Forrest Cowcat)
  struct MidiMessageMetadata {
    const std::uint8_t* data = nullptr;
    int numBytes = 0;
    int samplePosition = 0;

    MidiMessage getMessage() const noexcept { return MidiMessage(data, numBytes); }
  };

  // Short MIDI messages with their sample positions inside one audio block, kept in time order.
  // Events at the same position stay in the order they were added.
  class MidiBuffer {
    private:
      struct Event {
        int sample_position;
        std::uint8_t num_bytes;
        std::uint8_t data[3];
      };

    public:
      class Iterator {
        public:
          explicit Iterator(std::vector<Event>::const_iterator position) noexcept : position_(position) { }
          MidiMessageMetadata operator*() const noexcept {
            return { position_->data, position_->num_bytes, position_->sample_position };
          }
          Iterator& operator++() noexcept { ++position_; return *this; }
          bool operator==(const Iterator& other) const noexcept { return position_ == other.position_; }
          bool operator!=(const Iterator& other) const noexcept { return position_ != other.position_; }

        private:
          std::vector<Event>::const_iterator position_;
      };

      MidiBuffer() = default;

      // Adds the message after any events already at sample_number. A message whose first byte
      // is not a status byte (below 0x80) is not added.
      void addEvent(const MidiMessage& message, int sample_number);
      void addEvent(const void* data, int max_bytes, int sample_number);

      void clear() noexcept { events_.clear(); }
      // Removes the events with start_sample <= position < start_sample + num_samples.
      void clear(int start_sample, int num_samples);

      // JUCE's ensureSize: room for minimum_num_bytes bytes of events, so adding them later does not
      // allocate. (0.15.1, requested by Forrest Cowcat: counted in bytes as JUCE's -- up to 0.15.0 it
      // was a number of events.) JUCE keeps each event as 4 bytes of time, 2 of size and the message's
      // bytes, at least 7 for a 1-byte message; so room is made for minimum_num_bytes / 7 events
      // (rounded up): whatever fits in JUCE's buffer without allocating fits here too.
      void ensureSize(std::size_t minimum_num_bytes) {
        events_.reserve((minimum_num_bytes + kSmallestJuceEventBytes - 1) / kSmallestJuceEventBytes);
      }

      bool isEmpty() const noexcept { return events_.empty(); }
      int getNumEvents() const noexcept { return static_cast<int>(events_.size()); }
      // Both return 0 for an empty buffer.
      int getFirstEventTime() const noexcept;
      int getLastEventTime() const noexcept;

      Iterator begin() const noexcept { return Iterator(events_.cbegin()); }
      Iterator end() const noexcept { return Iterator(events_.cend()); }
      Iterator cbegin() const noexcept { return begin(); }
      Iterator cend() const noexcept { return end(); }
      // 0.35.0: JUCE's findNextSamplePosition, the first event at sample_position or after it (end() if none).
      Iterator findNextSamplePosition(int sample_position) const noexcept;

    private:
      // (JUCE: sizeof (int32) time + sizeof (uint16) size + 1 byte of message)
      static constexpr std::size_t kSmallestJuceEventBytes = 4 + 2 + 1;

      std::vector<Event> events_;
  };

} // namespace cowkit::juce
