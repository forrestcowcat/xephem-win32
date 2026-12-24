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

// CowKit 0.37.30.01 (requested by Forrest Cowcat): from Nestopia Qt 1.540.89 (NstQtCrashReport, 1.540.57), where it was
// the port's own code; no Qt in it. There: when the program crashes on Windows (an access
// violation and the like, nothing caught it), what it was doing is written down: the exception, and the
// calls that led there, with their functions and source lines (the build has the debug information since
// 1.540.57: /Z7 and /DEBUG, CMakeLists.txt; DbgHelp reads it from the .pdb next to the .exe). To stdout
// (the tests' log) and to a file. Elsewhere it does nothing. Used by NstMain.cpp (crash.txt next to
// nestopia.exe) and the tests (nst_cpptest.log), one way. Its text English only (the port's own).

#pragma once

namespace cowkit::originals
{
	class CrashReport
	{
	public:

		// file: where to write it too (UTF-16 path; NULL: stdout only)
		// heapCheckVariable (CowKit 0.37.30.01): the environment variable that turns HeapCheckpoint on (Nestopia: NST_HEAPCHECK)
		static void Install(const wchar_t* file,const wchar_t* heapCheckVariable = L"COWKIT_HEAPCHECK");

		// 1.540.60: a heap damaged by an overflow ends the program with 0xC0000374 at the next allocation, past any
		// handler (1.540.59 on Windows: in the export with the screen effects, no calls to show). With NST_HEAPCHECK
		// set (the tests set it), each checkpoint checks the whole heap and the first that finds it damaged says so,
		// with the last one that found it whole: the damage is between the two. Without it: nothing (one bool).
		// Windows only
		// 1.540.63 (requested by Forrest Cowcat): frame, the export's frame (-1: none); the report names the frames of
		// both checkpoints and which heap was damaged (the process's / the C runtime's, or another: a library's own)
		static void HeapCheckpoint(const char* where,long frame = -1);
	};
}
