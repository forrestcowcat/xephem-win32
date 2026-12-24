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

#include <algorithm>

namespace cowkit::juce {

  void MidiBuffer::addEvent(const MidiMessage& message, int sample_number) {
    addEvent(message.getRawData(), message.getRawDataSize(), sample_number);
  }

  void MidiBuffer::addEvent(const void* data, int max_bytes, int sample_number) {
    if (data == nullptr || max_bytes <= 0)
      return;

    const std::uint8_t* bytes = static_cast<const std::uint8_t*>(data);
    if (bytes[0] < 0x80)
      return;

    int num_bytes = std::min(max_bytes, MidiMessage::getMessageLengthFromFirstByte(bytes[0]));
    num_bytes = std::min(num_bytes, 3);

    Event event = {};
    event.sample_position = sample_number;
    event.num_bytes = static_cast<std::uint8_t>(num_bytes);
    for (int i = 0; i < num_bytes; ++i)
      event.data[i] = bytes[i];

    auto after = std::upper_bound(events_.begin(), events_.end(), sample_number,
                                  [](int position, const Event& e) { return position < e.sample_position; });
    events_.insert(after, event);
  }

  void MidiBuffer::clear(int start_sample, int num_samples) {
    // (0.15.2: the end in 64 bits, so that start + length cannot overflow an int; the same events
    // go as before whenever that sum fits)
    long long end_sample = static_cast<long long>(start_sample) + num_samples;
    events_.erase(std::remove_if(events_.begin(), events_.end(), [=](const Event& e) {
                    return e.sample_position >= start_sample && e.sample_position < end_sample;
                  }), events_.end());
  }

  int MidiBuffer::getFirstEventTime() const noexcept {
    return events_.empty() ? 0 : events_.front().sample_position;
  }

  int MidiBuffer::getLastEventTime() const noexcept {
    return events_.empty() ? 0 : events_.back().sample_position;
  }

  MidiBuffer::Iterator MidiBuffer::findNextSamplePosition(int sample_position) const noexcept {
    auto found = std::find_if(events_.cbegin(), events_.cend(),
                              [sample_position](const Event& e) { return e.sample_position >= sample_position; });
    return Iterator(found);
  }

} // namespace cowkit::juce
