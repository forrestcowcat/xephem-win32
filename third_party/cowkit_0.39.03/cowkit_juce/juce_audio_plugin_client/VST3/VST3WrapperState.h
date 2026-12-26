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

// What JUCE's VST3 wrapper (juce_VST3_Wrapper.cpp, juce_VST3Common.h, juce_PluginUtilities.cpp,
// JUCE 6.0.5) did for a plug-in, for a plug-in written on the VST3 SDK directly that has to stay
// compatible with the JUCE build of itself: the same class IDs, parameter IDs and saved state, so that
// hosts' projects and presets made with the JUCE build open in it (CowKit 0.8.0; first used by
// Forrest Cowcat's Qt port of Vital, later Hush). Free functions with JUCE's names; no SDK types.

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace cowkit::juce {

// JUCE String::hashCode: result = 31 * result + character, over the characters (Unicode code points),
// in 32 bits, returned as int.
int hashCode(std::u32string_view text);
int hashCode(std::string_view ascii_text);

// JuceVST3EditController's parameter IDs (JUCE_FORCE_USE_LEGACY_PARAM_IDS off): the hash of the
// parameter's ID with the top bit cleared. A parameter that has no ID of its own (a legacy parameter,
// as all of Vital's) has its index, as text, for an ID.
uint32_t generateVSTParamIDForParam(std::u32string_view parameter_id);
uint32_t generateVSTParamIDForIndex(int parameter_index);

// getUUIDForVST2ID (JUCE_VST3_CAN_REPLACE_VST2): the class ID of the component (for_controller false)
// or the edit controller (true), made from "VST" (or "VSE"), the VST 2 ID and the first nine
// characters of the plug-in's name in lower case; as the four 32-bit words of Steinberg's FUID
// constructor (FUID(words[0], words[1], words[2], words[3])).
std::array<uint32_t, 4> getUUIDForVST2ID(bool for_controller, int32_t vst2_id, std::string_view plugin_name);

// MidiEventList's helpers (juce_VST3Common.h): a VST3 event's channel (0 based) as a MIDI channel
// 1-16, its pitch as a note 0-127, and a 0-1 value as 0-127 (JUCE's roundToInt).
int createSafeChannel(int channel);
int createSafeNote(int note);
int denormaliseToMidiValue(float value);

// The saved state, as JuceVST3Component::getState writes it when the plug-in can replace its VST 2
// version: the plug-in's own state, then JUCE's private data (empty: a plug-in that has a bypass
// parameter; its size, 0, and "JUCEPrivateData"), inside a VST 2 bank ("CcnK" ... "FBCh", the VST 2
// ID, the version) after a "VstW" header (size 8, version 1, bypassed).
std::vector<char> createVST2CompatibleState(const char* plugin_state, size_t size, bool bypassed, int32_t vst2_id,
                                            int32_t version);

// Reading it back, as JuceVST3Component::setState does: set_state is given the plug-in's own state
// (JUCE's private data taken off), once -- or once for each component chunk of a .vstpreset file.
using StateSetter = std::function<void(const char* data, size_t size)>;

// A "VstW" block, a VST 2 bank ("CcnK") or a .vstpreset file ("VST3"); false when the data is none of
// them (set_state is not called then).
// 0.15.2: sizes read from the data are checked so that nothing outside data .. data + size is read,
// even for a damaged or made-up file (JUCE 6.0.5 does not check a .vstpreset's chunk offset fully);
// a null data pointer is no data. A valid state loads exactly as before.
bool loadVST2CompatibleState(const char* data, size_t size, const StateSetter& set_state);
// The rest of JUCE's setStateInformation: the private data at the end (written by a JUCE that keeps
// one) taken off; set_state is not called when nothing is left or the private data's size is wrong.
void setStateWithoutJucePrivateData(const char* data, size_t size, const StateSetter& set_state);

// (the parts, for whoever needs them)
bool loadVST2VstWBlock(const char* data, size_t size, const StateSetter& set_state);
bool loadVST2CcnKBlock(const char* data, size_t size, const StateSetter& set_state);
bool loadVST3PresetFile(const char* data, size_t size, const StateSetter& set_state);

} // namespace cowkit::juce
