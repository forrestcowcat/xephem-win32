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

#include "cowkit_juce/juce_audio_plugin_client/VST3/VST3WrapperState.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace cowkit::juce {

namespace {
  constexpr const char* kJucePrivateDataIdentifier = "JUCEPrivateData";
  constexpr int64_t kVst2BankBlockSize = 160;   // a VST 2 fxBank up to its chunk

  // big-endian 32-bit values in the VST 2 blocks (JUCE: htonl, ByteOrder::bigEndianInt)
  void writeBigEndian(char* destination, uint32_t value) {
    destination[0] = static_cast<char>((value >> 24) & 0xff);
    destination[1] = static_cast<char>((value >> 16) & 0xff);
    destination[2] = static_cast<char>((value >> 8) & 0xff);
    destination[3] = static_cast<char>(value & 0xff);
  }

  uint32_t readBigEndian(const char* source) {
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(source);
    return (static_cast<uint32_t>(bytes[0]) << 24) | (static_cast<uint32_t>(bytes[1]) << 16) |
           (static_cast<uint32_t>(bytes[2]) << 8) | static_cast<uint32_t>(bytes[3]);
  }

  uint32_t readLittleEndian32(const char* source) {
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(source);
    return (static_cast<uint32_t>(bytes[3]) << 24) | (static_cast<uint32_t>(bytes[2]) << 16) |
           (static_cast<uint32_t>(bytes[1]) << 8) | static_cast<uint32_t>(bytes[0]);
  }

  uint64_t readLittleEndian64(const char* source) {
    return static_cast<uint64_t>(readLittleEndian32(source)) |
           (static_cast<uint64_t>(readLittleEndian32(source + 4)) << 32);
  }

  void appendLittleEndian64(std::vector<char>& destination, uint64_t value) {
    for (int i = 0; i < 8; ++i)
      destination.push_back(static_cast<char>((value >> (8 * i)) & 0xff));
  }

  // JUCE passes sizes as int: a size read from the data that does not fit is negative there, and
  // nothing is loaded. The sizes here are signed 64-bit, so that is so here too.
  void setState(const char* data, int64_t size, const StateSetter& set_state) {
    if (size >= 0)
      setStateWithoutJucePrivateData(data, static_cast<size_t>(size), set_state);
  }
} // namespace

int hashCode(std::u32string_view text) {
  uint32_t result = 0;
  for (char32_t c : text)
    result = 31u * result + static_cast<uint32_t>(c);
  return static_cast<int>(result);
}

int hashCode(std::string_view ascii_text) {
  uint32_t result = 0;
  for (char c : ascii_text)
    result = 31u * result + static_cast<uint32_t>(static_cast<unsigned char>(c));
  return static_cast<int>(result);
}

uint32_t generateVSTParamIDForParam(std::u32string_view parameter_id) {
  return static_cast<uint32_t>(hashCode(parameter_id)) & 0x7fffffffu;
}

uint32_t generateVSTParamIDForIndex(int parameter_index) {
  return static_cast<uint32_t>(hashCode(std::string_view(std::to_string(parameter_index)))) & 0x7fffffffu;
}

std::array<uint32_t, 4> getUUIDForVST2ID(bool for_controller, int32_t vst2_id, std::string_view plugin_name) {
  // the 16 bytes JUCE writes out as hex and reads back: 'V' 'S' 'T' (or 'E'), the VST 2 ID, then the
  // name's first nine characters in lower case (0 past its end)
  unsigned char bytes[16] = {};
  bytes[0] = 'V';
  bytes[1] = 'S';
  bytes[2] = for_controller ? 'E' : 'T';
  const uint32_t id = static_cast<uint32_t>(vst2_id);
  bytes[3] = static_cast<unsigned char>((id >> 24) & 0xff);
  bytes[4] = static_cast<unsigned char>((id >> 16) & 0xff);
  bytes[5] = static_cast<unsigned char>((id >> 8) & 0xff);
  bytes[6] = static_cast<unsigned char>(id & 0xff);
  for (size_t i = 0; i < 9; ++i) {
    unsigned char c = i < plugin_name.size() ? static_cast<unsigned char>(plugin_name[i]) : 0;
    if (c >= 'A' && c <= 'Z')
      c = static_cast<unsigned char>(c + ('a' - 'A'));
    bytes[7 + i] = c;
  }
  std::array<uint32_t, 4> words {};
  for (int w = 0; w < 4; ++w) {
    words[static_cast<size_t>(w)] = (static_cast<uint32_t>(bytes[4 * w]) << 24) |
                                    (static_cast<uint32_t>(bytes[4 * w + 1]) << 16) |
                                    (static_cast<uint32_t>(bytes[4 * w + 2]) << 8) |
                                    static_cast<uint32_t>(bytes[4 * w + 3]);
  }
  return words;
}

int createSafeChannel(int channel) {
  return std::min(16, std::max(1, channel + 1));
}

int createSafeNote(int note) {
  return std::min(127, std::max(0, note));
}

int denormaliseToMidiValue(float value) {
  // roundToInt (halfway away from zero: the value is never negative here) of value * 127, clamped
  return static_cast<int>(std::floor(std::min(127.0f, std::max(0.0f, value * 127.0f)) + 0.5f));
}

std::vector<char> createVST2CompatibleState(const char* plugin_state, size_t size, bool bypassed, int32_t vst2_id,
                                            int32_t version) {
  // (0.15.2: no state when the pointer is null, whatever the size)
  if (plugin_state == nullptr)
    size = 0;
  std::vector<char> chunk(plugin_state, plugin_state + size);
  // JUCE's private data after the plug-in's: nothing in it, its size (0) and the identifier
  appendLittleEndian64(chunk, 0);
  appendLittleEndian64(chunk, 0);
  chunk.insert(chunk.end(), kJucePrivateDataIdentifier, kJucePrivateDataIdentifier + std::strlen(kJucePrivateDataIdentifier));

  std::vector<char> state(16 + static_cast<size_t>(kVst2BankBlockSize), '\0');
  // the "VstW" header: size 8, version 1, bypassed
  writeBigEndian(state.data(), 0x56737457);   // 'VstW'
  writeBigEndian(state.data() + 4, 8);
  writeBigEndian(state.data() + 8, 1);
  writeBigEndian(state.data() + 12, bypassed ? 1 : 0);
  // the fxBank up to its chunk
  char* bank = state.data() + 16;
  writeBigEndian(bank, 0x43636e4b);   // 'CcnK'
  writeBigEndian(bank + 4, static_cast<uint32_t>(kVst2BankBlockSize - 8 + static_cast<int64_t>(chunk.size())));
  writeBigEndian(bank + 8, 0x46424368);   // 'FBCh'
  writeBigEndian(bank + 12, 2);
  writeBigEndian(bank + 16, static_cast<uint32_t>(vst2_id));
  writeBigEndian(bank + 20, static_cast<uint32_t>(version));
  writeBigEndian(bank + 156, static_cast<uint32_t>(chunk.size()));
  state.insert(state.end(), chunk.begin(), chunk.end());
  return state;
}

bool loadVST2CompatibleState(const char* data, size_t size, const StateSetter& set_state) {
  if (data == nullptr)   // (0.15.2)
    return false;
  if (size < 4)
    return false;
  uint32_t header = readBigEndian(data);
  if (header == 0x56737457)   // 'VstW'
    return loadVST2VstWBlock(data, size, set_state);
  if (header == 0x43636e4b)   // 'CcnK'
    return loadVST2CcnKBlock(data, size, set_state);
  if (std::memcmp(data, "VST3", 4) == 0)
    return loadVST3PresetFile(data, size, set_state);
  return false;
}

bool loadVST2VstWBlock(const char* data, size_t size, const StateSetter& set_state) {
  if (data == nullptr)   // (0.15.2)
    return false;
  if (size < 8)
    return false;
  const int64_t total = static_cast<int64_t>(size);
  int64_t header_length = static_cast<int64_t>(static_cast<int32_t>(readBigEndian(data + 4))) + 8;
  if (header_length < 8 || header_length > total)
    return false;
  return loadVST2CcnKBlock(data + header_length, static_cast<size_t>(total - header_length), set_state);
}

bool loadVST2CcnKBlock(const char* data, size_t size, const StateSetter& set_state) {
  if (data == nullptr)   // (0.15.2)
    return false;
  const int64_t total = static_cast<int64_t>(size);
  if (total < kVst2BankBlockSize)
    return false;
  int64_t chunk_size = static_cast<int32_t>(readBigEndian(data + 156));
  setState(data + kVst2BankBlockSize, std::min(total - kVst2BankBlockSize, chunk_size), set_state);
  return true;
}

bool loadVST3PresetFile(const char* data, size_t size, const StateSetter& set_state) {
  if (data == nullptr)   // (0.15.2)
    return false;
  const int64_t total = static_cast<int64_t>(size);
  if (total < 48)
    return false;

  // a .vstpreset: at 40 the offset of the chunk list; its "Comp" entries hold the component's state
  int64_t chunk_list_offset = static_cast<int32_t>(readLittleEndian32(data + 40));
  if (chunk_list_offset < 0 || chunk_list_offset + 8 > total)
    return false;
  int64_t entry_count = static_cast<int32_t>(readLittleEndian32(data + chunk_list_offset + 4));
  for (int64_t i = 0; i < entry_count; ++i) {
    int64_t entry_offset = chunk_list_offset + 8 + 20 * i;
    if (entry_offset + 20 > total)
      return false;

    if (std::memcmp(data + entry_offset, "Comp", 4) == 0) {
      uint64_t chunk_offset = readLittleEndian64(data + entry_offset + 4);
      uint64_t chunk_size = readLittleEndian64(data + entry_offset + 12);
      // 0.15.2: offset and size each checked against the file, so that their sum cannot wrap round
      // (an offset near 2^64 plus a small size passed the old check, and the chunk was read from
      // before the data -- JUCE 6.0.5's check has the same hole; found by Forrest Cowcat's review)
      if (chunk_offset > static_cast<uint64_t>(total) || chunk_size > static_cast<uint64_t>(total) - chunk_offset)
        return false;
      // (JUCE passes the size as int)
      int64_t passed = static_cast<int32_t>(static_cast<uint32_t>(chunk_size));
      if (passed >= 0)
        loadVST2VstWBlock(data + chunk_offset, static_cast<size_t>(passed), set_state);
    }
  }
  return true;
}

void setStateWithoutJucePrivateData(const char* data, size_t size_in, const StateSetter& set_state) {
  if (data == nullptr)   // (0.15.2)
    return;
  uint64_t size = size_in;
  const uint64_t identifier_size = std::strlen(kJucePrivateDataIdentifier);

  if (size >= identifier_size + sizeof(uint64_t) &&
      std::memcmp(data + size - identifier_size, kJucePrivateDataIdentifier, identifier_size) == 0) {
    uint64_t private_data_size = readLittleEndian64(data + size - identifier_size - sizeof(uint64_t));
    // 0.15.2: checked without adding to the size read from the data (a size near 2^64 wrapped the sum
    // round; what was then loaded still lay inside the data, but was not the plug-in's state)
    if (size < identifier_size + 2 * sizeof(uint64_t) ||
        private_data_size > size - identifier_size - 2 * sizeof(uint64_t))
      return;
    size -= private_data_size + identifier_size + sizeof(uint64_t);
    // (the private data: the bypass of a plug-in without a bypass parameter; skipped)
    size -= sizeof(uint64_t);
  }

  if (size > 0)
    set_state(data, static_cast<size_t>(size));
}

} // namespace cowkit::juce
