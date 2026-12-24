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

#include <algorithm>
#include <array>
#include <vector>

namespace cowkit::juce {

  // Audio samples for a number of channels. Either owns its memory (sized by the constructor or
  // setSize) or refers to channel pointers owned by someone else, such as a plug-in host.
  // 0.15.1: up to kPreallocatedChannels channel pointers are kept inside the object, as JUCE's
  // preallocatedChannelSpace, so a buffer made on the audio thread around the host's channels (the
  // VST3 process of each block) allocates nothing. More channels than that go in a vector.
  template <typename Type>
  class AudioBuffer {
    public:
      AudioBuffer() noexcept = default;

      // Owns num_channels x num_samples samples, all zero.
      AudioBuffer(int num_channels, int num_samples) { setSize(num_channels, num_samples); }

      // Refers to existing channel data; nothing is copied, and the data must outlive this buffer.
      // Negative counts are taken as 0, as in setSize; a null pointer array means no channels.
      // (requested by Forrest Cowcat)
      AudioBuffer(Type* const* data_to_refer_to, int num_channels, int num_samples) :
          num_channels_(data_to_refer_to != nullptr ? std::max(0, num_channels) : 0),
          num_samples_(std::max(0, num_samples)) {
        Type** channels = allocateChannels();
        // (a loop, not std::copy: GCC 13 warns of a null memmove for a null array even when no channel
        // is copied)
        for (int c = 0; c < num_channels_; ++c)
          channels[c] = data_to_refer_to[c];
      }

      AudioBuffer(const AudioBuffer&) = delete;
      AudioBuffer& operator=(const AudioBuffer&) = delete;

      int getNumChannels() const noexcept { return num_channels_; }
      int getNumSamples() const noexcept { return num_samples_; }

      // No range check, as JUCE's in a release build: these are called for every block on the audio
      // thread.
      const Type* getReadPointer(int channel) const noexcept { return channels_[channel]; }
      const Type* getReadPointer(int channel, int sample_index) const noexcept {
        return channels_[channel] + sample_index;
      }
      Type* getWritePointer(int channel) noexcept { return channels_[channel]; }
      Type* getWritePointer(int channel, int sample_index) noexcept {
        return channels_[channel] + sample_index;
      }
      // 0.35.0: JUCE's getArrayOfWritePointers, the channel pointers themselves.
      Type** getArrayOfWritePointers() noexcept { return channels_; }

      // Makes the buffer own new_num_channels x new_num_samples samples, all zero. Earlier content
      // is not kept.
      void setSize(int new_num_channels, int new_num_samples) {
        num_channels_ = std::max(0, new_num_channels);
        num_samples_ = std::max(0, new_num_samples);
        owned_.assign(static_cast<size_t>(num_channels_) * static_cast<size_t>(num_samples_), Type());
        Type** channels = allocateChannels();
        for (int c = 0; c < num_channels_; ++c)
          channels[c] = owned_.data() + static_cast<size_t>(c) * static_cast<size_t>(num_samples_);
      }

      // 0.35.0 (the standalone's audio device manager and source player): JUCE's setSize with avoid_reallocating
      // and no keeping -- when the new size fits in the memory already owned, the channels are pointed into it
      // and nothing is allocated (on the audio thread, for the device manager's spare buffer); the samples are
      // then whatever was there, cleared only if clear_extra_space (JUCE's clears only the part beyond the old
      // size; with keep_existing_content false nothing promises the rest). Otherwise as setSize above.
      // keep_existing_content is NOT PORTED YET (only false is used).
      void setSize(int new_num_channels, int new_num_samples, bool keep_existing_content, bool clear_extra_space,
                   bool avoid_reallocating) {
        (void)keep_existing_content;
        size_t needed = static_cast<size_t>(std::max(0, new_num_channels)) *
                        static_cast<size_t>(std::max(0, new_num_samples));
        if (!avoid_reallocating || needed > owned_.size()) {
          setSize(new_num_channels, new_num_samples);
          return;
        }
        num_channels_ = std::max(0, new_num_channels);
        num_samples_ = std::max(0, new_num_samples);
        Type** channels = allocateChannels();
        for (int c = 0; c < num_channels_; ++c)
          channels[c] = owned_.data() + static_cast<size_t>(c) * static_cast<size_t>(num_samples_);
        if (clear_extra_space)
          clear();
      }

      void clear() noexcept {
        for (int c = 0; c < num_channels_; ++c)
          std::fill(channels_[c], channels_[c] + num_samples_, Type());
      }

      // 0.35.0: JUCE's applyGain on one channel's range: a gain of 1 does nothing, 0 clears, else multiplies.
      void applyGain(int channel, int start_sample, int num_samples, Type gain) noexcept {
        if (gain == Type(1))
          return;
        Type* data = channels_[channel] + start_sample;
        if (gain == Type(0))
          std::fill(data, data + num_samples, Type());
        else {
          for (int i = 0; i < num_samples; ++i)
            data[i] *= gain;
        }
      }

      // 0.35.0: JUCE's applyGainRamp: equal gains are applyGain; else each sample times the gain, which then
      // moves by (end - start) / num_samples.
      void applyGainRamp(int channel, int start_sample, int num_samples, Type start_gain, Type end_gain) noexcept {
        if (start_gain == end_gain) {
          applyGain(channel, start_sample, num_samples, start_gain);
          return;
        }
        Type increment = (end_gain - start_gain) / static_cast<Type>(num_samples);
        Type* data = channels_[channel] + start_sample;
        for (int i = 0; i < num_samples; ++i) {
          data[i] *= start_gain;
          start_gain += increment;
        }
      }

      // (JUCE's: 32 channel pointers inside the object)
      static constexpr int kPreallocatedChannels = 32;

    private:
      // Where the channel pointers go for num_channels_: inside the object for up to
      // kPreallocatedChannels, else in more_channels_.
      Type** allocateChannels() {
        if (num_channels_ <= kPreallocatedChannels) {
          more_channels_.clear();
          channels_ = preallocated_channels_.data();
        }
        else {
          more_channels_.assign(static_cast<size_t>(num_channels_), nullptr);
          channels_ = more_channels_.data();
        }
        return channels_;
      }

      int num_channels_ = 0;
      int num_samples_ = 0;
      std::array<Type*, kPreallocatedChannels> preallocated_channels_ {};
      std::vector<Type*> more_channels_;
      Type** channels_ = preallocated_channels_.data();
      std::vector<Type> owned_;
  };

  using AudioSampleBuffer = AudioBuffer<float>;

} // namespace cowkit::juce
