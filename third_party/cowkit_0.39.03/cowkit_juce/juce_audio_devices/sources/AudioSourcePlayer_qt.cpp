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

#include "cowkit_juce/juce_audio_devices/sources/AudioSourcePlayer_qt.h"

#include <cstring>

namespace cowkit::juce {

  AudioSourcePlayer::~AudioSourcePlayer() {
    setSource(nullptr);
  }

  void AudioSourcePlayer::setSource(AudioSource* new_source) {
    if (source_ == new_source)
      return;

    AudioSource* old_source = source_;
    if (new_source != nullptr && buffer_size_ > 0 && sample_rate_ > 0)
      new_source->prepareToPlay(buffer_size_, sample_rate_);
    {
      std::lock_guard<std::recursive_mutex> lock(read_lock_);
      source_ = new_source;
    }
    if (old_source != nullptr)
      old_source->releaseResources();
  }

  // (the device's thread: no Qt; nothing allocated unless more inputs than outputs need a bigger spare buffer)
  void AudioSourcePlayer::audioDeviceIOCallback(const float** input_channel_data, int total_num_input_channels,
                                                float** output_channel_data, int total_num_output_channels,
                                                int num_samples) {
    std::lock_guard<std::recursive_mutex> lock(read_lock_);
    size_t bytes = static_cast<size_t>(num_samples) * sizeof(float);

    if (source_ == nullptr) {
      for (int i = 0; i < total_num_output_channels; ++i) {
        if (output_channel_data[i] != nullptr)
          std::memset(output_channel_data[i], 0, bytes);
      }
      return;
    }

    constexpr int kMaxChannels = 128;
    int num_active = 0;
    int num_inputs = 0;
    int num_outputs = 0;
    for (int i = 0; i < total_num_input_channels; ++i) {
      if (input_channel_data[i] != nullptr) {
        input_channels_[num_inputs++] = input_channel_data[i];
        if (num_inputs >= kMaxChannels)
          break;
      }
    }
    for (int i = 0; i < total_num_output_channels; ++i) {
      if (output_channel_data[i] != nullptr) {
        output_channels_[num_outputs++] = output_channel_data[i];
        if (num_outputs >= kMaxChannels)
          break;
      }
    }

    if (num_inputs > num_outputs) {
      temp_buffer_.setSize(num_inputs - num_outputs, num_samples, false, false, true);
      for (int i = 0; i < num_outputs; ++i) {
        channels_[num_active] = output_channels_[i];
        std::memcpy(channels_[num_active], input_channels_[i], bytes);
        ++num_active;
      }
      for (int i = num_outputs; i < num_inputs; ++i) {
        channels_[num_active] = temp_buffer_.getWritePointer(i - num_outputs);
        std::memcpy(channels_[num_active], input_channels_[i], bytes);
        ++num_active;
      }
    }
    else {
      for (int i = 0; i < num_inputs; ++i) {
        channels_[num_active] = output_channels_[i];
        std::memcpy(channels_[num_active], input_channels_[i], bytes);
        ++num_active;
      }
      for (int i = num_inputs; i < num_outputs; ++i) {
        channels_[num_active] = output_channels_[i];
        std::memset(channels_[num_active], 0, bytes);
        ++num_active;
      }
    }

    AudioBuffer<float> buffer(channels_, num_active, num_samples);
    AudioSourceChannelInfo info(&buffer, 0, num_samples);
    source_->getNextAudioBlock(info);

    for (int i = info.buffer->getNumChannels(); --i >= 0;)
      buffer.applyGainRamp(i, info.startSample, info.numSamples, last_gain_, gain_);
    last_gain_ = gain_;
  }

  void AudioSourcePlayer::audioDeviceAboutToStart(AudioIODevice* device) {
    prepareToPlay(device->getCurrentSampleRate(), device->getCurrentBufferSizeSamples());
  }

  void AudioSourcePlayer::prepareToPlay(double sample_rate, int block_size) {
    sample_rate_ = sample_rate;
    buffer_size_ = block_size;
    for (float*& channel : channels_)
      channel = nullptr;
    if (source_ != nullptr)
      source_->prepareToPlay(buffer_size_, sample_rate_);
  }

  void AudioSourcePlayer::audioDeviceStopped() {
    if (source_ != nullptr)
      source_->releaseResources();
    sample_rate_ = 0.0;
    buffer_size_ = 0;
    temp_buffer_.setSize(2, 8);
  }

} // namespace cowkit::juce
