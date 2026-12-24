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

#include <QObject>
#include <QTest>

#if !defined(_WIN32)
#  include <csignal>
#  include <sys/wait.h>
#  include <unistd.h>
#endif

using cowkit::juce::SystemStats;

#if !defined(_WIN32)
// (Linux / macOS only: write is POSIX's; the Windows build has no crash test to call it -- 0.36.1, MSVC C3861)
namespace {
  int crash_pipe = -1;
  void writeSignal(void* signal_number) {
    char code = static_cast<char>(reinterpret_cast<std::intptr_t>(signal_number));
    (void)!write(crash_pipe, &code, 1);
  }
}
#endif

// 0.35.0: SystemStats -- the backtrace's lines, and (Linux / macOS) the crash handler called with the signal and
// the process then killed.
class SystemStatsTest : public QObject {
  Q_OBJECT

  private slots:
    void backtraceLines() {
      std::string trace = SystemStats::getStackBacktrace();
      QVERIFY(!trace.empty());
      QVERIFY(trace.size() >= 2 && trace.compare(trace.size() - 2, 2, "\r\n") == 0);
    }

    void crashHandlerThenKilled() {
#if defined(_WIN32)
      QSKIP("an unhandled exception would end the test program");
#else
      int fds[2];
      QVERIFY(pipe(fds) == 0);
      pid_t child = fork();
      if (child == 0) {
        close(fds[0]);
        crash_pipe = fds[1];
        SystemStats::setApplicationCrashHandler(writeSignal);
        std::raise(SIGFPE);
        _exit(0);   // (not reached: killed after the handler)
      }
      close(fds[1]);
      char code = 0;
      QCOMPARE(static_cast<int>(read(fds[0], &code, 1)), 1);
      close(fds[0]);
      int status = 0;
      waitpid(child, &status, 0);
      QCOMPARE(static_cast<int>(code), SIGFPE);
      QVERIFY(WIFSIGNALED(status));
      QCOMPARE(WTERMSIG(status), SIGKILL);
#endif
    }
};

int runSystemStatsTest(int argc, char** argv) {
  SystemStatsTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "system_stats_test.moc"
