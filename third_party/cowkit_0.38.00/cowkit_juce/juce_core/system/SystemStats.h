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

#include <string>

namespace cowkit::juce {

  // 0.35.0 (the standalone's crash log): JUCE's SystemStats, the two functions used.
  class SystemStats {
    public:
      // JUCE's getStackBacktrace: the calling thread's stack, a line each ending "\r\n" -- Linux / macOS:
      // backtrace_symbols' lines; Windows: "<n>: <module>: <symbol> + 0x<offset in hex>" for the frames
      // DbgHelp can name (the module part only when it knows the module).
      static std::string getStackBacktrace();

      using CrashHandlerFunction = void (*)(void*);
      // JUCE's setApplicationCrashHandler: on a crash the handler is called, then the program ends -- Windows: an
      // unhandled exception (the handler gets its EXCEPTION_POINTERS, then the process ends); elsewhere: the
      // signals SIGFPE, SIGILL, SIGSEGV, SIGBUS, SIGABRT, SIGSYS (the handler gets the signal number, then the
      // process kills itself with SIGKILL); system calls are not restarted after them, as JUCE's siginterrupt.
      static void setApplicationCrashHandler(CrashHandlerFunction handler);
  };

} // namespace cowkit::juce
