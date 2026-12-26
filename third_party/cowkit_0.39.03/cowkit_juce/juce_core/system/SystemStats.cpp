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

#include "cowkit_juce/juce_core/system/SystemStats.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#if defined(_WIN32)
#  define NOMINMAX
#  include <windows.h>
#  include <dbghelp.h>
#else
#  include <execinfo.h>
#  include <signal.h>
#  include <unistd.h>
#endif

namespace cowkit::juce {

  std::string SystemStats::getStackBacktrace() {
    std::string result;
#if defined(_WIN32)
    HANDLE process = GetCurrentProcess();
    SymInitialize(process, nullptr, TRUE);

    void* stack[128];
    int frames = static_cast<int>(CaptureStackBackTrace(0, 128, stack, nullptr));

    // (SYMBOL_INFO with room for a 255-character name, zeroed)
    alignas(SYMBOL_INFO) char symbol_memory[sizeof(SYMBOL_INFO) + 256] = {};
    SYMBOL_INFO* symbol = reinterpret_cast<SYMBOL_INFO*>(symbol_memory);
    symbol->MaxNameLen = 255;
    symbol->SizeOfStruct = sizeof(SYMBOL_INFO);

    for (int i = 0; i < frames; ++i) {
      DWORD64 displacement = 0;
      if (SymFromAddr(process, reinterpret_cast<DWORD64>(stack[i]), &displacement, symbol)) {
        result += std::to_string(i) + ": ";
        IMAGEHLP_MODULE64 module_info;
        std::memset(&module_info, 0, sizeof(module_info));
        module_info.SizeOfStruct = sizeof(module_info);
        if (SymGetModuleInfo64(process, symbol->ModBase, &module_info))
          result += std::string(module_info.ModuleName) + ": ";
        char hex[32];
        std::snprintf(hex, sizeof(hex), "%llx", static_cast<unsigned long long>(displacement));
        result += std::string(symbol->Name) + " + 0x" + hex + "\r\n";
      }
    }
#else
    void* stack[128];
    int frames = backtrace(stack, 128);
    char** frame_strings = backtrace_symbols(stack, frames);
    for (int i = 0; i < frames && frame_strings != nullptr; ++i)
      result += std::string(frame_strings[i]) + "\r\n";
    std::free(frame_strings);
#endif
    return result;
  }

  namespace {
    SystemStats::CrashHandlerFunction global_crash_handler = nullptr;

#if defined(_WIN32)
    LONG WINAPI handleCrash(LPEXCEPTION_POINTERS exception) {
      global_crash_handler(exception);
      return EXCEPTION_EXECUTE_HANDLER;
    }
#else
    void handleCrash(int signal_number) {
      global_crash_handler(reinterpret_cast<void*>(static_cast<std::intptr_t>(signal_number)));
      ::kill(getpid(), SIGKILL);
    }
#endif
  } // namespace

  void SystemStats::setApplicationCrashHandler(CrashHandlerFunction handler) {
    global_crash_handler = handler;
#if defined(_WIN32)
    SetUnhandledExceptionFilter(handleCrash);
#else
    const int signals[] = { SIGFPE, SIGILL, SIGSEGV, SIGBUS, SIGABRT, SIGSYS };
    for (int signal_number : signals) {
      // (signal + siginterrupt (signal, 1): the handler, and no restarting of interrupted calls)
      struct sigaction action;
      std::memset(&action, 0, sizeof(action));
      action.sa_handler = handleCrash;
      sigemptyset(&action.sa_mask);
      action.sa_flags = 0;
      sigaction(signal_number, &action, nullptr);
    }
#endif
  }

} // namespace cowkit::juce
