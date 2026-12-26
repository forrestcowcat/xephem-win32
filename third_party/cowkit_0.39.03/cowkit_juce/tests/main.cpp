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

// Runs every CowKit test class; the exit code is the number of classes with failures.

int runMidiMessageTest(int argc, char** argv);
int runMidiBufferTest(int argc, char** argv);
int runMidiKeyboardStateTest(int argc, char** argv);
int runMidiRPNDetectorTest(int argc, char** argv);
int runMPEZoneLayoutTest(int argc, char** argv);
int runAudioBufferTest(int argc, char** argv);
int runNaturalStringCompareTest(int argc, char** argv);
int runVST3WrapperStateTest(int argc, char** argv);
int runMidiMessageCollectorTest(int argc, char** argv);
int runSystemStatsTest(int argc, char** argv);

int main(int argc, char** argv) {
  int failed = 0;
  failed += runMidiMessageTest(argc, argv) != 0;
  failed += runMidiBufferTest(argc, argv) != 0;
  failed += runMidiKeyboardStateTest(argc, argv) != 0;
  failed += runMidiRPNDetectorTest(argc, argv) != 0;
  failed += runMPEZoneLayoutTest(argc, argv) != 0;
  failed += runAudioBufferTest(argc, argv) != 0;
  failed += runNaturalStringCompareTest(argc, argv) != 0;
  failed += runVST3WrapperStateTest(argc, argv) != 0;
  failed += runMidiMessageCollectorTest(argc, argv) != 0;
  failed += runSystemStatsTest(argc, argv) != 0;
  return failed;
}
