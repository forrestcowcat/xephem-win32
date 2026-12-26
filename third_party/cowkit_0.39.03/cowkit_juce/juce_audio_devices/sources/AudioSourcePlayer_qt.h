/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types: Qt 6 Core. Its audio and MIDI callbacks use no Qt (they run on the
 * device threads).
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

#include "cowkit_juce/juce_audio_basics/sources/AudioSource.h"
#include "cowkit_juce/juce_audio_devices/audio_io/AudioIODevice_qt.h"

#include <mutex>

namespace cowkit::juce {

  // 0.35.0: JUCE's AudioSourcePlayer -- an audio device callback that plays an AudioSource. Each block: the
  // input channels copied into the output ones (spare ones for inputs beyond the outputs), the rest of the
  // outputs silent, the source asked to fill them, then the gain ramped from the last block's to the current
  // (JUCE's setGain). Up to 128 channels each way, as JUCE's. No source: silence. One lock guards the source.
  class AudioSourcePlayer : public AudioIODeviceCallback {
    public:
      AudioSourcePlayer() = default;
      ~AudioSourcePlayer() override;

      void setSource(AudioSource* new_source);
      AudioSource* getCurrentSource() const noexcept { return source_; }
      void setGain(float new_gain) noexcept { gain_ = new_gain; }
      float getGain() const noexcept { return gain_; }

      void audioDeviceIOCallback(const float** input_channel_data, int total_num_input_channels,
                                 float** output_channel_data, int total_num_output_channels, int num_samples) override;
      void audioDeviceAboutToStart(AudioIODevice* device) override;
      void audioDeviceStopped() override;

      void prepareToPlay(double sample_rate, int block_size);

    private:
      std::recursive_mutex read_lock_;
      AudioSource* source_ = nullptr;
      double sample_rate_ = 0.0;
      int buffer_size_ = 0;
      float* channels_[128] = {};
      float* output_channels_[128] = {};
      const float* input_channels_[128] = {};
      AudioBuffer<float> temp_buffer_ { 2, 8 };
      float last_gain_ = 1.0f;
      float gain_ = 1.0f;
  };

} // namespace cowkit::juce
