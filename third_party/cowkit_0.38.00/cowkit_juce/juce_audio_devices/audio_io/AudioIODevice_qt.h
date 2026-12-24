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

#include "cowkit_juce/juce_core/maths/BigInteger.h"

#include <QList>
#include <QString>
#include <QStringList>

namespace cowkit::juce {

  class AudioIODevice;

  // 0.35.0: JUCE's AudioIODeviceCallback. audioDeviceIOCallback comes on the device's audio thread with only
  // the active channels (num_input_channels / num_output_channels of them, in channel order); the output is to
  // be filled. audioDeviceAboutToStart comes before the first block, audioDeviceStopped after the last.
  class AudioIODeviceCallback {
    public:
      virtual ~AudioIODeviceCallback() = default;

      virtual void audioDeviceIOCallback(const float** input_channel_data, int num_input_channels,
                                         float** output_channel_data, int num_output_channels,
                                         int num_samples) = 0;
      virtual void audioDeviceAboutToStart(AudioIODevice* device) = 0;
      virtual void audioDeviceStopped() = 0;
      virtual void audioDeviceError(const QString& error_message) { (void)error_message; }
  };

  // 0.35.0: JUCE's AudioIODevice, the interface of one opened sound card (or a pair: an output and an input).
  // open gives an empty string or the error; start hands the callback over (aboutToStart first), stop takes it
  // back (audioDeviceStopped after the last block). As JUCE's.
  class AudioIODevice {
    public:
      AudioIODevice(QString device_name, QString type_name) :
          name_(std::move(device_name)), type_name_(std::move(type_name)) { }
      virtual ~AudioIODevice() = default;

      const QString& getName() const noexcept { return name_; }
      const QString& getTypeName() const noexcept { return type_name_; }

      virtual QStringList getOutputChannelNames() = 0;
      virtual QStringList getInputChannelNames() = 0;
      virtual QList<double> getAvailableSampleRates() = 0;
      virtual QList<int> getAvailableBufferSizes() = 0;
      virtual int getDefaultBufferSize() = 0;

      virtual QString open(const BigInteger& input_channels, const BigInteger& output_channels, double sample_rate,
                           int buffer_size_samples) = 0;
      virtual void close() = 0;
      virtual bool isOpen() = 0;
      virtual void start(AudioIODeviceCallback* callback) = 0;
      virtual void stop() = 0;
      virtual bool isPlaying() = 0;
      virtual QString getLastError() = 0;

      virtual int getCurrentBufferSizeSamples() = 0;
      virtual double getCurrentSampleRate() = 0;
      virtual int getCurrentBitDepth() = 0;
      virtual BigInteger getActiveOutputChannels() const = 0;
      virtual BigInteger getActiveInputChannels() const = 0;
      virtual int getOutputLatencyInSamples() = 0;
      virtual int getInputLatencyInSamples() = 0;

      // (JUCE's defaults)
      virtual bool hasControlPanel() const { return false; }
      virtual bool showControlPanel() { return false; }
      virtual int getXRunCount() const noexcept { return -1; }

      AudioIODevice(const AudioIODevice&) = delete;
      AudioIODevice& operator=(const AudioIODevice&) = delete;

    protected:
      QString name_;
      QString type_name_;
  };

} // namespace cowkit::juce
