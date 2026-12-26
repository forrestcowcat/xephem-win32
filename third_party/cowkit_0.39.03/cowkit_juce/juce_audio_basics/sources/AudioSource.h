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

#include "cowkit_juce/juce_audio_basics/buffers/AudioBuffer.h"

namespace cowkit::juce {

  // 0.35.0: JUCE's AudioSourceChannelInfo -- the part of a buffer an audio source fills.
  struct AudioSourceChannelInfo {
    AudioSourceChannelInfo() = default;
    AudioSourceChannelInfo(AudioBuffer<float>* buffer_to_use, int start_sample_offset, int num_samples_to_use) noexcept :
        buffer(buffer_to_use), startSample(start_sample_offset), numSamples(num_samples_to_use) { }

    AudioBuffer<float>* buffer = nullptr;
    int startSample = 0;
    int numSamples = 0;

    void clearActiveBufferRegion() const noexcept {
      if (buffer != nullptr) {
        for (int c = 0; c < buffer->getNumChannels(); ++c) {
          float* data = buffer->getWritePointer(c, startSample);
          for (int i = 0; i < numSamples; ++i)
            data[i] = 0.0f;
        }
      }
    }
  };

  // 0.35.0: JUCE's AudioSource.
  class AudioSource {
    public:
      virtual ~AudioSource() = default;

      virtual void prepareToPlay(int samples_per_block_expected, double sample_rate) = 0;
      virtual void releaseResources() = 0;
      virtual void getNextAudioBlock(const AudioSourceChannelInfo& buffer_to_fill) = 0;
  };

} // namespace cowkit::juce
