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
#include "cowkit_juce/juce_audio_devices/midi_io/MidiInputCallback.h"

#include <mutex>

namespace cowkit::juce {

  // 0.35.0: JUCE's MidiMessageCollector -- messages from a MIDI device's thread, by their time stamps, handed to
  // the audio thread a block at a time:
  // - reset: the sample rate; the queue emptied; the time of the "last block" is now.
  // - addMessageToQueue: the message at (time stamp - last block's time) x sample rate samples; once that is more
  //   than a second of samples, the messages older than a second are dropped.
  // - removeNextBlockOfMessages: the time since the last block in samples (at least 1). More than the block: the
  //   messages squeezed into it (at most the last 32 blocks' worth kept), in fixed point as JUCE's (x 2^10 / ...);
  //   fewer: towards the block's end. Positions are clamped into the block; the queue is emptied.
  // One lock (JUCE's CriticalSection) guards all three. Not done: the MidiKeyboardState listener half
  // (handleNoteOn / handleNoteOff) -- Vital does not use it.
  class MidiMessageCollector : public MidiInputCallback {
    public:
      MidiMessageCollector() = default;

      void reset(double sample_rate);
      void addMessageToQueue(const MidiMessage& message);
      void removeNextBlockOfMessages(MidiBuffer& dest_buffer, int num_samples);
      void ensureStorageAllocated(std::size_t bytes) { incoming_messages_.ensureSize(bytes); }

      void handleIncomingMidiMessage(MidiInput* source, const MidiMessage& message) override;

      MidiMessageCollector(const MidiMessageCollector&) = delete;
      MidiMessageCollector& operator=(const MidiMessageCollector&) = delete;

    private:
      double last_callback_time_ = 0.0;
      std::mutex lock_;
      MidiBuffer incoming_messages_;
      double sample_rate_ = 44100.0;
  };

} // namespace cowkit::juce
