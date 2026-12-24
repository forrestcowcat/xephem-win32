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

#include "cowkit_juce/juce_core/time/Time.h"

#include <algorithm>
#include <cmath>

namespace cowkit::juce {

  namespace {
    // (JUCE's roundToInt for a double: the nearest, halves to even)
    int roundToNearest(double value) noexcept {
      return static_cast<int>(std::nearbyint(value));
    }

    int clampInto(int low, int high, int value) noexcept {
      return value < low ? low : (high < value ? high : value);
    }
  } // namespace

  void MidiMessageCollector::reset(double sample_rate) {
    std::lock_guard<std::mutex> lock(lock_);
    sample_rate_ = sample_rate;
    incoming_messages_.clear();
    last_callback_time_ = Time::getMillisecondCounterHiRes();
  }

  void MidiMessageCollector::addMessageToQueue(const MidiMessage& message) {
    std::lock_guard<std::mutex> lock(lock_);
    int sample_number = static_cast<int>((message.getTimeStamp() - 0.001 * last_callback_time_) * sample_rate_);
    incoming_messages_.addEvent(message, sample_number);

    if (sample_number > sample_rate_)
      incoming_messages_.clear(0, sample_number - static_cast<int>(sample_rate_));
  }

  void MidiMessageCollector::removeNextBlockOfMessages(MidiBuffer& dest_buffer, int num_samples) {
    std::lock_guard<std::mutex> lock(lock_);
    double time_now = Time::getMillisecondCounterHiRes();
    double ms_elapsed = time_now - last_callback_time_;
    last_callback_time_ = time_now;

    if (incoming_messages_.isEmpty())
      return;

    int num_source_samples = std::max(1, roundToNearest(ms_elapsed * 0.001 * sample_rate_));
    int start_sample = 0;

    if (num_source_samples > num_samples) {
      int max_block_length = num_samples << 5;
      MidiBuffer::Iterator position = incoming_messages_.cbegin();
      if (num_source_samples > max_block_length) {
        start_sample = num_source_samples - max_block_length;
        num_source_samples = max_block_length;
        position = incoming_messages_.findNextSamplePosition(start_sample);
      }

      int scale = (num_samples << 10) / num_source_samples;
      for (; position != incoming_messages_.cend(); ++position) {
        MidiMessageMetadata event = *position;
        int sample = ((event.samplePosition - start_sample) * scale) >> 10;
        dest_buffer.addEvent(event.data, event.numBytes, clampInto(0, num_samples - 1, sample));
      }
    }
    else {
      start_sample = num_samples - num_source_samples;
      for (MidiMessageMetadata event : incoming_messages_)
        dest_buffer.addEvent(event.data, event.numBytes, clampInto(0, num_samples - 1, event.samplePosition + start_sample));
    }

    incoming_messages_.clear();
  }

  void MidiMessageCollector::handleIncomingMidiMessage(MidiInput* source, const MidiMessage& message) {
    (void)source;
    addMessageToQueue(message);
  }

} // namespace cowkit::juce
