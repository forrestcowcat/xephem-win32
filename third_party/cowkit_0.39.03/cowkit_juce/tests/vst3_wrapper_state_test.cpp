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

// VST3WrapperStateTest (CowKit 0.8.0): JUCE's VST3 wrapper's IDs and saved state.

#include "cowkit_juce/juce_audio_plugin_client/VST3/VST3WrapperState.h"

#include <QObject>
#include <QTest>

#include <cstring>
#include <string>
#include <vector>

using namespace cowkit::juce;

namespace {
  std::vector<std::string> loaded;
  StateSetter recorder() {
    return [](const char* data, size_t size) { loaded.emplace_back(data, size); };
  }

  void appendLittleEndian(std::vector<char>& out, uint64_t value, int bytes) {
    for (int i = 0; i < bytes; ++i)
      out.push_back(static_cast<char>((value >> (8 * i)) & 0xff));
  }
}

class VST3WrapperStateTest : public QObject {
  Q_OBJECT

  private slots:
    void hashCodes() {
      // 31 * result + character: "" 0, "0" 48, "12" = 31 * 49 + 50, the same for UTF-32 and ASCII
      QCOMPARE(hashCode(std::string_view("")), 0);
      QCOMPARE(hashCode(std::string_view("0")), 48);
      QCOMPARE(hashCode(std::string_view("12")), 31 * 49 + 50);
      QCOMPARE(hashCode(std::u32string_view(U"12")), 31 * 49 + 50);
      // past 32 bits it wraps (JUCE's uint32, returned as int): "osc_1_level"
      uint32_t expected = 0;
      for (char c : std::string("osc_1_level"))
        expected = 31u * expected + static_cast<unsigned char>(c);
      QCOMPARE(hashCode(std::string_view("osc_1_level")), static_cast<int>(expected));
      QCOMPARE(hashCode(std::u32string_view(U"é")), 0xe9);
    }

    void parameterIds() {
      QCOMPARE(generateVSTParamIDForIndex(0), 48u);
      QCOMPARE(generateVSTParamIDForIndex(7), 55u);
      QCOMPARE(generateVSTParamIDForIndex(10), static_cast<uint32_t>(31 * 49 + 48));
      // the top bit is cleared
      for (int i = 0; i < 3000; ++i) {
        uint32_t id = generateVSTParamIDForIndex(i);
        QVERIFY(id < 0x80000000u);
        const std::string text = std::to_string(i);
        QCOMPARE(id, generateVSTParamIDForParam(std::u32string(text.begin(), text.end())));
      }
    }

    void parameterIdsTopBit() {
      // hashes that reach the top bit: a long ID, and a large index
      for (const std::string& text : { std::string("osc_1_level"), std::string("2147483647") }) {
        uint32_t hash = 0;
        for (char c : text)
          hash = 31u * hash + static_cast<unsigned char>(c);
        QVERIFY((hash & 0x80000000u) != 0);
        QCOMPARE(generateVSTParamIDForParam(std::u32string(text.begin(), text.end())), hash & 0x7fffffffu);
      }
      uint32_t hash = 0;
      for (char c : std::string("2147483647"))
        hash = 31u * hash + static_cast<unsigned char>(c);
      QCOMPARE(generateVSTParamIDForIndex(2147483647), hash & 0x7fffffffu);
    }

    void classIds() {
      // Vital: VST 2 ID 'Vial', name "Vial" -- the class ID of the JUCE build (Vital 1.0.6.06)
      auto component = getUUIDForVST2ID(false, 0x5669616C, "Vial");
      QCOMPARE(component[0], 0x56535456u);
      QCOMPARE(component[1], 0x69616C76u);
      QCOMPARE(component[2], 0x69616C00u);
      QCOMPARE(component[3], 0x00000000u);
      auto controller = getUUIDForVST2ID(true, 0x5669616C, "Vial");
      QCOMPARE(controller[0], 0x56534556u);
      QCOMPARE(controller[1], component[1]);
      // upper case to lower case, nine characters at most
      auto long_name = getUUIDForVST2ID(false, 0x41424344, "ABCDEFGHIJKL");
      QCOMPARE(long_name[1], 0x42434461u);   // 'B' 'C' 'D' then 'a'
      QCOMPARE(long_name[2], 0x62636465u);
      QCOMPARE(long_name[3], 0x66676869u);   // ... 'i', no 'j'
    }

    void midiHelpers() {
      QCOMPARE(createSafeChannel(-3), 1);
      QCOMPARE(createSafeChannel(0), 1);
      QCOMPARE(createSafeChannel(15), 16);
      QCOMPARE(createSafeChannel(40), 16);
      QCOMPARE(createSafeNote(-1), 0);
      QCOMPARE(createSafeNote(60), 60);
      QCOMPARE(createSafeNote(200), 127);
      QCOMPARE(denormaliseToMidiValue(0.0f), 0);
      QCOMPARE(denormaliseToMidiValue(1.0f), 127);
      QCOMPARE(denormaliseToMidiValue(0.5f), 64);    // 63.5 rounds up
      QCOMPARE(denormaliseToMidiValue(-2.0f), 0);
      QCOMPARE(denormaliseToMidiValue(9.0f), 127);
    }

    void stateLayout() {
      const std::string plugin = "{\"preset\":1}";
      std::vector<char> state = createVST2CompatibleState(plugin.data(), plugin.size(), true, 0x5669616C, 0x10006);
      QCOMPARE(state.size(), static_cast<size_t>(16 + 160) + plugin.size() + 16 + 15);
      QCOMPARE(std::memcmp(state.data(), "VstW", 4), 0);
      QCOMPARE(static_cast<int>(state[7]), 8);
      QCOMPARE(static_cast<int>(state[11]), 1);
      QCOMPARE(static_cast<int>(state[15]), 1);   // bypassed
      QCOMPARE(std::memcmp(state.data() + 16, "CcnK", 4), 0);
      QCOMPARE(std::memcmp(state.data() + 24, "FBCh", 4), 0);
      QCOMPARE(std::memcmp(state.data() + 32, "Vial", 4), 0);
      QCOMPARE(std::string(state.data() + 176, plugin.size()), plugin);
      QCOMPARE(std::string(state.data() + state.size() - 15, 15), std::string("JUCEPrivateData"));
      // the chunk's size at 156 and the bank's size at 4 (from after the size field)
      const unsigned char* bank = reinterpret_cast<const unsigned char*>(state.data() + 16);
      uint32_t chunk = (bank[156] << 24) | (bank[157] << 16) | (bank[158] << 8) | bank[159];
      QCOMPARE(chunk, static_cast<uint32_t>(plugin.size() + 31));
      uint32_t bank_size = (bank[4] << 24) | (bank[5] << 16) | (bank[6] << 8) | bank[7];
      QCOMPARE(bank_size, static_cast<uint32_t>(152 + plugin.size() + 31));
    }

    void roundTrip() {
      const std::string plugin = "Vital's own state, any bytes \x01\x02";
      for (bool bypassed : { false, true }) {
        std::vector<char> state = createVST2CompatibleState(plugin.data(), plugin.size(), bypassed, 1, 2);
        loaded.clear();
        QVERIFY(loadVST2CompatibleState(state.data(), state.size(), recorder()));
        QCOMPARE(loaded.size(), static_cast<size_t>(1));
        QCOMPARE(loaded[0], plugin);
      }
    }

    void privateData() {
      // the plug-in's state, then private data of 5 bytes, its size and the identifier
      std::vector<char> data = { 'a', 'b', 'c' };
      data.insert(data.end(), { 'x', 'x', 'x', 'x', 'x' });
      appendLittleEndian(data, 5, 8);
      data.insert(data.end(), { 'J', 'U', 'C', 'E', 'P', 'r', 'i', 'v', 'a', 't', 'e', 'D', 'a', 't', 'a' });
      loaded.clear();
      setStateWithoutJucePrivateData(data.data(), data.size(), recorder());
      // (the private data, the identifier and two sizes need 36 bytes; there are 31: nothing)
      QCOMPARE(loaded.size(), static_cast<size_t>(0));
      // with 20 bytes in front: the private data, its size, the identifier and 8 bytes more come off
      // (as JUCE 6.0.5's setStateInformation does), 12 are left
      std::vector<char> longer(20, 'p');
      longer.insert(longer.end(), data.begin() + 3, data.end());
      loaded.clear();
      setStateWithoutJucePrivateData(longer.data(), longer.size(), recorder());
      QCOMPARE(loaded.size(), static_cast<size_t>(1));
      QCOMPARE(loaded[0], std::string(12, 'p'));
      // a private data size that does not fit: nothing
      std::vector<char> wrong(10, 'p');
      appendLittleEndian(wrong, 1000, 8);
      wrong.insert(wrong.end(), { 'J', 'U', 'C', 'E', 'P', 'r', 'i', 'v', 'a', 't', 'e', 'D', 'a', 't', 'a' });
      loaded.clear();
      setStateWithoutJucePrivateData(wrong.data(), wrong.size(), recorder());
      QCOMPARE(loaded.size(), static_cast<size_t>(0));
      // no identifier: all of it
      loaded.clear();
      setStateWithoutJucePrivateData("plain", 5, recorder());
      QCOMPARE(loaded.size(), static_cast<size_t>(1));
      QCOMPARE(loaded[0], std::string("plain"));
    }

    void vstPresetFile() {
      const std::string plugin = "preset text";
      std::vector<char> component = createVST2CompatibleState(plugin.data(), plugin.size(), false, 1, 1);
      // header: "VST3", version, class ID (32 bytes), chunk list offset (at 40); then the data; then
      // the list: "List", count, entries ("Comp", offset, size)
      std::vector<char> file = { 'V', 'S', 'T', '3' };
      appendLittleEndian(file, 1, 4);
      file.insert(file.end(), 32, '0');
      const uint64_t data_offset = 48;
      const uint64_t list_offset = data_offset + component.size();
      appendLittleEndian(file, list_offset, 8);
      file.insert(file.end(), component.begin(), component.end());
      file.insert(file.end(), { 'L', 'i', 's', 't' });
      appendLittleEndian(file, 1, 4);
      file.insert(file.end(), { 'C', 'o', 'm', 'p' });
      appendLittleEndian(file, data_offset, 8);
      appendLittleEndian(file, component.size(), 8);
      loaded.clear();
      QVERIFY(loadVST2CompatibleState(file.data(), file.size(), recorder()));
      QCOMPARE(loaded.size(), static_cast<size_t>(1));
      QCOMPARE(loaded[0], plugin);
      // an entry past the end: false
      file.resize(file.size() - 4);
      loaded.clear();
      QVERIFY(!loadVST2CompatibleState(file.data(), file.size(), recorder()));
    }

    // 0.15.2: a .vstpreset entry whose offset is near 2^64: offset + size wraps round to a small
    // number; it was taken for inside the file and the chunk read from before the data
    void vstPresetFileOffsetWraps() {
      const std::string plugin = "preset text";
      std::vector<char> component = createVST2CompatibleState(plugin.data(), plugin.size(), false, 1, 1);
      std::vector<char> file = { 'V', 'S', 'T', '3' };
      appendLittleEndian(file, 1, 4);
      file.insert(file.end(), 32, '0');
      const uint64_t list_offset = 48 + component.size();
      appendLittleEndian(file, list_offset, 8);
      file.insert(file.end(), component.begin(), component.end());
      file.insert(file.end(), { 'L', 'i', 's', 't' });
      appendLittleEndian(file, 1, 4);
      file.insert(file.end(), { 'C', 'o', 'm', 'p' });
      appendLittleEndian(file, ~uint64_t(0) - 15, 8);   // -16
      appendLittleEndian(file, 24, 8);
      loaded.clear();
      QVERIFY(!loadVST2CompatibleState(file.data(), file.size(), recorder()));
      QCOMPARE(loaded.size(), static_cast<size_t>(0));
      // and a size near 2^64 with a good offset
      file.resize(file.size() - 16);
      appendLittleEndian(file, 48, 8);
      appendLittleEndian(file, ~uint64_t(0) - 40, 8);
      QVERIFY(!loadVST2CompatibleState(file.data(), file.size(), recorder()));
      QCOMPARE(loaded.size(), static_cast<size_t>(0));
    }

    // 0.15.2: a private data size near 2^64 is not taken off (nothing is loaded)
    void privateDataSizeWraps() {
      std::vector<char> data = { 's', 't', 'a', 't', 'e' };
      appendLittleEndian(data, 0, 8);
      appendLittleEndian(data, ~uint64_t(0) - 20, 8);
      data.insert(data.end(), { 'J', 'U', 'C', 'E', 'P', 'r', 'i', 'v', 'a', 't', 'e', 'D', 'a', 't', 'a' });
      loaded.clear();
      setStateWithoutJucePrivateData(data.data(), data.size(), recorder());
      QCOMPARE(loaded.size(), static_cast<size_t>(0));
    }

    // 0.15.2: a null pointer is no data
    void nullData() {
      loaded.clear();
      QVERIFY(!loadVST2CompatibleState(nullptr, 200, recorder()));
      QVERIFY(!loadVST2VstWBlock(nullptr, 200, recorder()));
      QVERIFY(!loadVST2CcnKBlock(nullptr, 200, recorder()));
      QVERIFY(!loadVST3PresetFile(nullptr, 200, recorder()));
      setStateWithoutJucePrivateData(nullptr, 200, recorder());
      QCOMPARE(loaded.size(), static_cast<size_t>(0));
      QVERIFY(createVST2CompatibleState(nullptr, 50, false, 1, 1) == createVST2CompatibleState("", 0, false, 1, 1));
    }

    void notVst2() {
      loaded.clear();
      QVERIFY(!loadVST2CompatibleState("{\"json\":1}", 10, recorder()));
      QVERIFY(!loadVST2CompatibleState("Vst", 3, recorder()));
      QCOMPARE(loaded.size(), static_cast<size_t>(0));
      // a bank too short, a VstW header longer than the data
      std::vector<char> bank = { 'C', 'c', 'n', 'K' };
      bank.resize(100, '\0');
      QVERIFY(!loadVST2CompatibleState(bank.data(), bank.size(), recorder()));
      std::vector<char> vstw = { 'V', 's', 't', 'W', 0, 0, 1, 0 };
      QVERIFY(!loadVST2CompatibleState(vstw.data(), vstw.size(), recorder()));
      QCOMPARE(loaded.size(), static_cast<size_t>(0));
    }
};

int runVST3WrapperStateTest(int argc, char** argv) {
  VST3WrapperStateTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "vst3_wrapper_state_test.moc"
