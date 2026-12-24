/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types: Qt 6 Core. Its audio callback uses no Qt (it runs on the device's
 * thread). Sound cards through RtAudio (Gary P. Scavone, MIT-style licence; third_party/rtaudio-6.0.1).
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

#include "cowkit_juce/juce_audio_devices/audio_io/AudioIODeviceType_qt.h"

#include "RtAudio.h"

#include <QCoreApplication>

#include <algorithm>
#include <atomic>
#include <mutex>

namespace cowkit::juce {

  // ---- AudioIODeviceType (JUCE's listeners: a ListenerList, the last added called first) ----

  void AudioIODeviceType::addListener(Listener* listener) {
    listeners_.add(listener);
  }

  void AudioIODeviceType::removeListener(Listener* listener) {
    listeners_.remove(listener);
  }

  void AudioIODeviceType::callDeviceChangeListeners() {
    listeners_.call([](Listener& listener) { listener.audioDeviceListChanged(); });
  }

  namespace {
    // (JUCE's ALSA device: 50 sizes from 16, by 16 up to 64, 32 up to 512, 64 up to 1024, 128 up to 2048,
    // then 256; 512 by default. RtAudio tells no range, and every RtAudio driver takes these sizes or picks the
    // nearest it can, which getCurrentBufferSizeSamples then tells)
    QList<int> juceBufferSizes() {
      QList<int> sizes;
      int n = 16;
      for (int i = 0; i < 50; ++i) {
        sizes.append(n);
        n += n < 64 ? 16 : (n < 512 ? 32 : (n < 1024 ? 64 : (n < 2048 ? 128 : 256)));
      }
      return sizes;
    }

    constexpr int kDefaultBufferSize = 512;

    // RtAudio prints its errors unless given a callback: they are kept for getLastError instead
    struct ErrorText {
      std::mutex lock;
      std::string text;
    };

    QString jackClientName() {
      QString name = QCoreApplication::applicationName();
      return name.isEmpty() ? QStringLiteral("CowKit") : name;
    }

    // One sound card (an output, an input, or both), through an RtAudio stream. As JUCE's ALSA device: the
    // stream starts when the device is opened and plays silence until a callback is handed over by start;
    // the callback gets only the active channels.
    class RtAudioIODevice : public AudioIODevice {
      public:
        RtAudioIODevice(const QString& name, const QString& type_name, RtAudio::Api api, int output_id,
                        int input_id) :
            AudioIODevice(name, type_name), api_(api), output_id_(output_id), input_id_(input_id) {
          RtAudio probe(api_, [](RtAudioErrorType, const std::string&) { });
          std::vector<unsigned int> output_rates;
          std::vector<unsigned int> input_rates;
          if (output_id_ >= 0) {
            RtAudio::DeviceInfo info = probe.getDeviceInfo(static_cast<unsigned int>(output_id_));
            max_output_channels_ = static_cast<int>(info.outputChannels);
            output_rates = info.sampleRates;
          }
          if (input_id_ >= 0) {
            RtAudio::DeviceInfo info = probe.getDeviceInfo(static_cast<unsigned int>(input_id_));
            max_input_channels_ = static_cast<int>(info.inputChannels);
            input_rates = info.sampleRates;
          }
          // (both: the rates both take; JUCE's ALSA device asks the pair the same way)
          std::vector<unsigned int> rates = output_id_ >= 0 ? output_rates : input_rates;
          if (output_id_ >= 0 && input_id_ >= 0) {
            rates.clear();
            for (unsigned int rate : output_rates) {
              if (std::find(input_rates.begin(), input_rates.end(), rate) != input_rates.end())
                rates.push_back(rate);
            }
          }
          std::sort(rates.begin(), rates.end());
          for (unsigned int rate : rates)
            sample_rates_.append(static_cast<double>(rate));
        }

        ~RtAudioIODevice() override { close(); }

        // (JUCE's ALSA names: "channel 1", "channel 2", ...)
        QStringList getOutputChannelNames() override { return channelNames(max_output_channels_); }
        QStringList getInputChannelNames() override { return channelNames(max_input_channels_); }
        QList<double> getAvailableSampleRates() override { return sample_rates_; }
        QList<int> getAvailableBufferSizes() override { return juceBufferSizes(); }
        int getDefaultBufferSize() override { return kDefaultBufferSize; }

        QString open(const BigInteger& input_channels, const BigInteger& output_channels, double sample_rate,
                     int buffer_size_samples) override {
          close();
          last_error_.clear();

          if (buffer_size_samples <= 0)
            buffer_size_samples = getDefaultBufferSize();
          // (JUCE's ALSA device: no rate asked for -> the first at 44100 or above)
          if (sample_rate <= 0) {
            for (double rate : sample_rates_) {
              if (rate >= 44100) {
                sample_rate = rate;
                break;
              }
            }
          }

          active_outputs_.clear();
          active_inputs_.clear();
          for (int c = 0; c < max_output_channels_; ++c) {
            if (output_channels[c])
              active_outputs_.setBit(c);
          }
          for (int c = 0; c < max_input_channels_; ++c) {
            if (input_channels[c])
              active_inputs_.setBit(c);
          }
          stream_outputs_ = active_outputs_.getHighestBit() + 1;
          stream_inputs_ = active_inputs_.getHighestBit() + 1;
          if (stream_outputs_ <= 0 && stream_inputs_ <= 0) {
            last_error_ = "No channels";
            return last_error_;
          }

          output_pointers_.assign(static_cast<size_t>(std::max(0, stream_outputs_)), nullptr);
          input_pointers_.assign(static_cast<size_t>(std::max(0, stream_inputs_)), nullptr);

          rt_ = std::make_unique<RtAudio>(api_, [this](RtAudioErrorType type, const std::string& text) {
            if (type == RTAUDIO_WARNING)
              return;
            std::lock_guard<std::mutex> lock(error_.lock);
            error_.text = text;
          });

          RtAudio::StreamParameters output_parameters;
          RtAudio::StreamParameters input_parameters;
          if (stream_outputs_ > 0) {
            output_parameters.deviceId = static_cast<unsigned int>(output_id_);
            output_parameters.nChannels = static_cast<unsigned int>(stream_outputs_);
          }
          if (stream_inputs_ > 0) {
            input_parameters.deviceId = static_cast<unsigned int>(input_id_);
            input_parameters.nChannels = static_cast<unsigned int>(stream_inputs_);
          }
          RtAudio::StreamOptions options;
          options.flags = RTAUDIO_NONINTERLEAVED;
          options.streamName = jackClientName().toStdString();

          unsigned int frames = static_cast<unsigned int>(buffer_size_samples);
          RtAudioErrorType result = rt_->openStream(stream_outputs_ > 0 ? &output_parameters : nullptr,
                                                    stream_inputs_ > 0 ? &input_parameters : nullptr,
                                                    RTAUDIO_FLOAT32, static_cast<unsigned int>(sample_rate), &frames,
                                                    &RtAudioIODevice::rtCallback, this, &options);
          if (result == RTAUDIO_NO_ERROR)
            result = rt_->startStream();
          if (result != RTAUDIO_NO_ERROR) {
            last_error_ = QString::fromStdString(rt_->getErrorText());
            if (last_error_.isEmpty())
              last_error_ = "Can't open the audio device";
            rt_.reset();
            return last_error_;
          }

          current_sample_rate_ = static_cast<double>(rt_->getStreamSampleRate());
          current_buffer_size_ = static_cast<int>(frames);
          latency_ = static_cast<int>(rt_->getStreamLatency());
          open_ = true;
          return {};
        }

        void close() override {
          stop();
          if (rt_ != nullptr) {
            if (rt_->isStreamRunning())
              rt_->stopStream();
            if (rt_->isStreamOpen())
              rt_->closeStream();
            rt_.reset();
          }
          open_ = false;
        }

        bool isOpen() override { return open_; }

        void start(AudioIODeviceCallback* callback) override {
          if (!open_)
            callback = nullptr;
          if (callback != nullptr)
            callback->audioDeviceAboutToStart(this);
          {
            std::lock_guard<std::mutex> lock(callback_lock_);
            callback_ = callback;
          }
          started_ = callback != nullptr;
        }

        void stop() override {
          AudioIODeviceCallback* old_callback = nullptr;
          {
            std::lock_guard<std::mutex> lock(callback_lock_);
            old_callback = callback_;
          }
          start(nullptr);
          if (old_callback != nullptr)
            old_callback->audioDeviceStopped();
        }

        bool isPlaying() override { return started_ && getLastError().isEmpty(); }

        QString getLastError() override {
          std::lock_guard<std::mutex> lock(error_.lock);
          if (!error_.text.empty())
            return QString::fromStdString(error_.text);
          return last_error_;
        }

        int getCurrentBufferSizeSamples() override { return current_buffer_size_; }
        double getCurrentSampleRate() override { return current_sample_rate_; }
        int getCurrentBitDepth() override { return 32; }
        BigInteger getActiveOutputChannels() const override { return active_outputs_; }
        BigInteger getActiveInputChannels() const override { return active_inputs_; }
        int getOutputLatencyInSamples() override { return latency_; }
        int getInputLatencyInSamples() override { return 0; }
        int getXRunCount() const noexcept override { return xruns_.load(); }

      private:
        static QStringList channelNames(int count) {
          QStringList names;
          for (int i = 0; i < count; ++i)
            names.append(QStringLiteral("channel %1").arg(i + 1));
          return names;
        }

        // (RtAudio's thread: no Qt, no allocation)
        static int rtCallback(void* output_buffer, void* input_buffer, unsigned int num_frames, double stream_time,
                              RtAudioStreamStatus status, void* user_data) {
          (void)stream_time;
          RtAudioIODevice* device = static_cast<RtAudioIODevice*>(user_data);
          if (status & (RTAUDIO_OUTPUT_UNDERFLOW | RTAUDIO_INPUT_OVERFLOW))
            device->xruns_.fetch_add(1);
          device->process(static_cast<float*>(output_buffer), static_cast<const float*>(input_buffer),
                          static_cast<int>(num_frames));
          return 0;
        }

        void process(float* output, const float* input, int num_frames) {
          // the whole stream silent first: channels below the highest active one that are not active stay so
          if (output != nullptr)
            std::fill(output, output + static_cast<size_t>(stream_outputs_) * static_cast<size_t>(num_frames), 0.0f);

          int num_outputs = 0;
          for (int c = 0; c < stream_outputs_; ++c) {
            if (active_outputs_[c])
              output_pointers_[static_cast<size_t>(num_outputs++)] = output + static_cast<size_t>(c) * static_cast<size_t>(num_frames);
          }
          int num_inputs = 0;
          for (int c = 0; c < stream_inputs_; ++c) {
            if (active_inputs_[c])
              input_pointers_[static_cast<size_t>(num_inputs++)] = input + static_cast<size_t>(c) * static_cast<size_t>(num_frames);
          }

          std::lock_guard<std::mutex> lock(callback_lock_);
          if (callback_ != nullptr) {
            callback_->audioDeviceIOCallback(input_pointers_.data(), num_inputs, output_pointers_.data(), num_outputs,
                                             num_frames);
          }
        }

        RtAudio::Api api_;
        int output_id_;
        int input_id_;
        int max_output_channels_ = 0;
        int max_input_channels_ = 0;
        QList<double> sample_rates_;

        std::unique_ptr<RtAudio> rt_;
        ErrorText error_;
        QString last_error_;
        bool open_ = false;
        bool started_ = false;
        double current_sample_rate_ = 0.0;
        int current_buffer_size_ = 0;
        int latency_ = 0;
        BigInteger active_outputs_;
        BigInteger active_inputs_;
        int stream_outputs_ = 0;
        int stream_inputs_ = 0;
        std::vector<float*> output_pointers_;
        std::vector<const float*> input_pointers_;
        std::mutex callback_lock_;
        AudioIODeviceCallback* callback_ = nullptr;
        std::atomic<int> xruns_ { 0 };
    };

    // One RtAudio driver as JUCE's device type: separate lists of outputs and inputs.
    class RtAudioIODeviceType : public AudioIODeviceType {
      public:
        RtAudioIODeviceType(const QString& type_name, RtAudio::Api api) : AudioIODeviceType(type_name), api_(api) { }

        void scanForDevices() override {
          output_names_.clear();
          input_names_.clear();
          output_ids_.clear();
          input_ids_.clear();
          default_output_ = -1;
          default_input_ = -1;

          RtAudio probe(api_, [](RtAudioErrorType, const std::string&) { });
          for (unsigned int id : probe.getDeviceIds()) {
            RtAudio::DeviceInfo info = probe.getDeviceInfo(id);
            QString name = QString::fromStdString(info.name);
            if (info.outputChannels > 0) {
              if (info.isDefaultOutput)
                default_output_ = static_cast<int>(output_names_.size());
              output_names_.append(name);
              output_ids_.push_back(static_cast<int>(id));
            }
            if (info.inputChannels > 0) {
              if (info.isDefaultInput)
                default_input_ = static_cast<int>(input_names_.size());
              input_names_.append(name);
              input_ids_.push_back(static_cast<int>(id));
            }
          }
          scanned_ = true;
        }

        QStringList getDeviceNames(bool want_input_names) const override {
          return want_input_names ? input_names_ : output_names_;
        }

        // (JUCE's ALSA: the default's index, or 0)
        int getDefaultDeviceIndex(bool for_input) const override {
          return std::max(0, for_input ? default_input_ : default_output_);
        }

        int getIndexOfDevice(AudioIODevice* device, bool as_input) const override {
          if (device == nullptr)
            return -1;
          return static_cast<int>((as_input ? input_names_ : output_names_).indexOf(device->getName()));
        }

        bool hasSeparateInputsAndOutputs() const override { return true; }

        // (JUCE's ALSA: either found makes a device, named after the output if there is one)
        AudioIODevice* createDevice(const QString& output_device_name, const QString& input_device_name) override {
          int output_index = static_cast<int>(output_names_.indexOf(output_device_name));
          int input_index = static_cast<int>(input_names_.indexOf(input_device_name));
          if (output_index < 0 && input_index < 0)
            return nullptr;
          QString name = output_index >= 0 ? output_device_name : input_device_name;
          return new RtAudioIODevice(name, getTypeName(), api_,
                                     output_index >= 0 ? output_ids_[static_cast<size_t>(output_index)] : -1,
                                     input_index >= 0 ? input_ids_[static_cast<size_t>(input_index)] : -1);
        }

      private:
        RtAudio::Api api_;
        bool scanned_ = false;
        QStringList output_names_;
        QStringList input_names_;
        std::vector<int> output_ids_;
        std::vector<int> input_ids_;
        int default_output_ = -1;
        int default_input_ = -1;
    };
  } // namespace

  std::vector<std::unique_ptr<AudioIODeviceType>> AudioIODeviceType::createRtAudioDeviceTypes() {
    std::vector<RtAudio::Api> compiled;
    RtAudio::getCompiledApi(compiled);
    auto has = [&compiled](RtAudio::Api api) {
      return std::find(compiled.begin(), compiled.end(), api) != compiled.end();
    };

    std::vector<std::unique_ptr<AudioIODeviceType>> types;
    // (JUCE's createAudioDeviceTypes order and names)
    const std::pair<RtAudio::Api, const char*> kinds[] = {
      { RtAudio::WINDOWS_WASAPI, "Windows Audio" },
      { RtAudio::WINDOWS_DS, "DirectSound" },
      { RtAudio::MACOSX_CORE, "CoreAudio" },
      { RtAudio::LINUX_ALSA, "ALSA" },
      { RtAudio::UNIX_JACK, "JACK" },
    };
    for (const auto& kind : kinds) {
      if (has(kind.first))
        types.push_back(std::make_unique<RtAudioIODeviceType>(QString::fromLatin1(kind.second), kind.first));
    }
    return types;
  }

} // namespace cowkit::juce
