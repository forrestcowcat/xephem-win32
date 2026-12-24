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

#include "cowkit_juce/juce_audio_basics/buffers/AudioBuffer.h"

#include <QObject>
#include <QTest>

using cowkit::juce::AudioBuffer;
using cowkit::juce::AudioSampleBuffer;

class AudioBufferTest : public QObject {
  Q_OBJECT

  private slots:
    void emptyBuffer() {
      AudioSampleBuffer buffer;
      QCOMPARE(buffer.getNumChannels(), 0);
      QCOMPARE(buffer.getNumSamples(), 0);
    }

    void ownedBufferIsZero() {
      AudioSampleBuffer buffer(2, 64);
      QCOMPARE(buffer.getNumChannels(), 2);
      QCOMPARE(buffer.getNumSamples(), 64);
      for (int c = 0; c < 2; ++c)
        for (int i = 0; i < 64; ++i)
          QCOMPARE(buffer.getReadPointer(c)[i], 0.0f);
    }

    void channelsAreSeparate() {
      AudioSampleBuffer buffer(3, 10);
      for (int c = 0; c < 3; ++c)
        for (int i = 0; i < 10; ++i)
          buffer.getWritePointer(c)[i] = static_cast<float>(c * 100 + i);
      QCOMPARE(buffer.getReadPointer(0, 9)[0], 9.0f);
      QCOMPARE(buffer.getReadPointer(1)[0], 100.0f);
      QCOMPARE(buffer.getReadPointer(2, 4)[0], 204.0f);
      QCOMPARE(buffer.getWritePointer(1, 3), buffer.getWritePointer(1) + 3);
    }

    void setSizeReplacesContent() {
      AudioSampleBuffer buffer(1, 4);
      buffer.getWritePointer(0)[0] = 5.0f;
      buffer.setSize(2, 100);
      QCOMPARE(buffer.getNumChannels(), 2);
      QCOMPARE(buffer.getNumSamples(), 100);
      QCOMPARE(buffer.getReadPointer(0)[0], 0.0f);
      QCOMPARE(buffer.getReadPointer(1)[99], 0.0f);
      buffer.setSize(-1, -5);
      QCOMPARE(buffer.getNumChannels(), 0);
      QCOMPARE(buffer.getNumSamples(), 0);
    }

    void refersToExternalData() {
      float left[8] = {};
      float right[8] = {};
      float* channels[2] = { left, right };
      AudioSampleBuffer buffer(channels, 2, 8);
      QCOMPARE(buffer.getWritePointer(0), left);
      QCOMPARE(buffer.getWritePointer(1, 2), right + 2);
      buffer.getWritePointer(1)[7] = 0.5f;
      QCOMPARE(right[7], 0.5f);
      left[3] = 2.0f;
      buffer.clear();
      QCOMPARE(left[3], 0.0f);
      QCOMPARE(right[7], 0.0f);
    }

    // 0.15.1: a null pointer array or negative counts give an empty buffer (requested by Forrest Cowcat)
    void referNullOrNegative() {
      float left[4] = {};
      float* channels[1] = { left };
      AudioSampleBuffer none(nullptr, 2, 8);
      QCOMPARE(none.getNumChannels(), 0);
      QCOMPARE(none.getNumSamples(), 8);
      AudioSampleBuffer negative(channels, -3, -1);
      QCOMPARE(negative.getNumChannels(), 0);
      QCOMPARE(negative.getNumSamples(), 0);
      negative.clear();
      none.clear();
    }

    // 0.15.1: more channels than the 32 kept inside the object
    void manyChannels() {
      constexpr int kChannels = AudioSampleBuffer::kPreallocatedChannels + 8;
      AudioSampleBuffer owned(kChannels, 5);
      for (int c = 0; c < kChannels; ++c)
        owned.getWritePointer(c)[4] = static_cast<float>(c);
      for (int c = 0; c < kChannels; ++c)
        QCOMPARE(owned.getReadPointer(c, 4)[0], static_cast<float>(c));
      std::vector<float*> pointers;
      for (int c = 0; c < kChannels; ++c)
        pointers.push_back(owned.getWritePointer(c));
      AudioSampleBuffer refers(pointers.data(), kChannels, 5);
      QCOMPARE(refers.getNumChannels(), kChannels);
      QCOMPARE(refers.getWritePointer(kChannels - 1), owned.getWritePointer(kChannels - 1));
      refers.clear();
      QCOMPARE(owned.getReadPointer(kChannels - 1)[4], 0.0f);
      // and back to few: setSize uses the pointers inside the object again
      owned.setSize(2, 3);
      owned.getWritePointer(1)[2] = 7.0f;
      QCOMPARE(owned.getReadPointer(1, 2)[0], 7.0f);
    }

    // 0.35.0: JUCE's applyGain / applyGainRamp on one channel's range
    void gainAndRampAsJuce() {
      AudioSampleBuffer buffer(2, 8);
      for (int c = 0; c < 2; ++c)
        for (int i = 0; i < 8; ++i)
          buffer.getWritePointer(c)[i] = 2.0f;
      buffer.applyGain(0, 2, 3, 0.5f);
      QCOMPARE(buffer.getReadPointer(0)[1], 2.0f);
      QCOMPARE(buffer.getReadPointer(0)[2], 1.0f);
      QCOMPARE(buffer.getReadPointer(0)[4], 1.0f);
      QCOMPARE(buffer.getReadPointer(0)[5], 2.0f);
      buffer.applyGain(0, 0, 1, 0.0f);
      QCOMPARE(buffer.getReadPointer(0)[0], 0.0f);
      buffer.applyGain(1, 0, 8, 1.0f);
      QCOMPARE(buffer.getReadPointer(1)[7], 2.0f);
      // 0 to 1 over 4: 0, 0.25, 0.5, 0.75 (the end gain is never reached, as JUCE's)
      buffer.applyGainRamp(1, 4, 4, 0.0f, 1.0f);
      QCOMPARE(buffer.getReadPointer(1)[3], 2.0f);
      QCOMPARE(buffer.getReadPointer(1)[4], 0.0f);
      QCOMPARE(buffer.getReadPointer(1)[5], 0.5f);
      QCOMPARE(buffer.getReadPointer(1)[7], 1.5f);
      // equal gains: applyGain
      buffer.applyGainRamp(1, 0, 2, 0.5f, 0.5f);
      QCOMPARE(buffer.getReadPointer(1)[0], 1.0f);
    }

    // 0.35.0: setSize with avoid_reallocating keeps the memory when the new size fits, and points the channels
    // into it; getArrayOfWritePointers gives them
    void setSizeAvoidingReallocation() {
      AudioSampleBuffer buffer(2, 16);
      const float* memory = buffer.getReadPointer(0);
      buffer.getWritePointer(0)[0] = 5.0f;
      buffer.setSize(4, 8, false, false, true);
      QCOMPARE(buffer.getNumChannels(), 4);
      QCOMPARE(buffer.getNumSamples(), 8);
      QCOMPARE(buffer.getReadPointer(0), memory);
      QCOMPARE(buffer.getReadPointer(3), memory + 24);
      QCOMPARE(buffer.getReadPointer(0)[0], 5.0f);   // not cleared
      QCOMPARE(buffer.getArrayOfWritePointers()[1], buffer.getWritePointer(1));
      buffer.setSize(4, 8, false, true, true);
      QCOMPARE(buffer.getReadPointer(0)[0], 0.0f);   // cleared when asked
      buffer.setSize(5, 8, false, false, true);       // 40 > 32: new memory, zeros
      QCOMPARE(buffer.getNumChannels(), 5);
      QCOMPARE(buffer.getReadPointer(4)[7], 0.0f);
      buffer.setSize(1, 2, false, false, false);      // not avoiding: as setSize
      QCOMPARE(buffer.getNumSamples(), 2);
    }

    void otherSampleType() {
      AudioBuffer<double> buffer(1, 3);
      buffer.getWritePointer(0)[2] = 1.25;
      QCOMPARE(buffer.getReadPointer(0)[2], 1.25);
    }
};

int runAudioBufferTest(int argc, char** argv) {
  AudioBufferTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "audio_buffer_test.moc"
