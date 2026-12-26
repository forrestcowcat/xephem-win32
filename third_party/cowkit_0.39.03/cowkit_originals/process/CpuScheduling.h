/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt port of
 * Nestopia (nestopia-qt), where it was the port's own code (Nestopia has nothing of it); no
 * Nestopia code is used.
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

// CowKit 0.37.35.02 (requested by Forrest Cowcat: "原版 win32 有 qt 没有的东西 你也要收进猫包"): from Nestopia Qt
// 1.540.93 (NstQtCpuScheduling, 1.540.19), where it was the port's own code: what the original's Win32 had and Qt has not. The notes
// below are that file's; "the original" is Nestopia 1.40.

// Port-only file (1.540.19, requested by Forrest Cowcat; the original has nothing like it).
// Keeps a program (Nestopia) on the fast cores of a CPU with big and small cores (Intel P/E cores, ARM
// big.LITTLE), and keeps its timing steady when the window is in the background.
//
//   Windows: the process asks not to be power-throttled (EcoQoS), which also makes Windows 11 keep
//            honouring timeBeginPeriod(1) for a minimised or covered window; the emulation thread
//            (the main thread, as in the original) says the same for itself and, on a CPU with
//            cores of different efficiency classes, prefers the fastest class through CPU Sets.
//            A preference, not a lock (no affinity mask): when those cores are busy, Windows may
//            still use the others.
//   macOS:   the thread's QoS class is user-interactive, which puts it on the performance cores.
//   Others:  nothing to do; the kernel's scheduler decides.
// On a CPU whose cores are all the same nothing is preferred.

#pragma once

namespace cowkit::originals
{
	namespace CpuScheduling
	{
		struct Info
		{
			unsigned int logical;      // logical processors
			unsigned int performance;  // of them in the fastest efficiency class (= logical when all are the same)
			unsigned int classes;      // efficiency classes (1 = all cores the same; 0 = not known on this system)
		};

		Info GetInfo();

		// for the process: no power throttling, timer resolution honoured in the background.
		// True when the system took it.
		bool ApplyToProcess();

		// for the calling thread: no power throttling, and the fast cores preferred on a hybrid
		// CPU. True when the fast cores were preferred.
		bool PreferPerformanceCores();
	}
}

