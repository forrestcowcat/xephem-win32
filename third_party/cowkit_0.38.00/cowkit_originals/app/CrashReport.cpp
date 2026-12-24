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

// CowKit 0.37.30.01: see CrashReport.h.

#include "cowkit_originals/app/CrashReport.h"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dbghelp.h>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <malloc.h> // 1.540.63: _get_heap_handle

namespace cowkit::originals
{
	namespace
	{
		wchar_t crashFile[MAX_PATH] = {};
		wchar_t heapCheckVariable[64] = L"COWKIT_HEAPCHECK"; // CowKit 0.37.30.01: Install's second argument

		// both: stdout and the file (opened only now: nothing kept open while all is well)
		void Write(FILE* const file,const char* const text)
		{
			std::fputs( text, stdout );

			if (file)
				std::fputs( text, file );
		}

		const char* ExceptionName(const DWORD code)
		{
			switch (code)
			{
				case EXCEPTION_ACCESS_VIOLATION:      return "access violation";
				case EXCEPTION_STACK_OVERFLOW:        return "stack overflow";
				case EXCEPTION_ILLEGAL_INSTRUCTION:   return "illegal instruction";
				case EXCEPTION_INT_DIVIDE_BY_ZERO:    return "integer divide by zero";
				case EXCEPTION_ARRAY_BOUNDS_EXCEEDED: return "array bounds exceeded";
				case EXCEPTION_IN_PAGE_ERROR:         return "in-page error";
				case 0xC0000409:                      return "stack buffer overrun / fail fast";
				case 0xE06D7363:                      return "C++ exception nobody caught";
			}

			return "exception";
		}

		LONG WINAPI OnCrash(EXCEPTION_POINTERS* const info)
		{
			FILE* file = NULL;

			if (*crashFile && _wfopen_s( &file, crashFile, L"w" ) != 0)
				file = NULL;

			char line[1024];
			const EXCEPTION_RECORD& record = *info->ExceptionRecord;

			std::snprintf( line, sizeof(line), "\nCRASH: %s (0x%08lX) at %p", ExceptionName( record.ExceptionCode ), static_cast<unsigned long>(record.ExceptionCode), record.ExceptionAddress );
			Write( file, line );

			if (record.ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record.NumberParameters >= 2)
			{
				std::snprintf( line, sizeof(line), ", %s address %p", record.ExceptionInformation[0] == 1 ? "writing" : record.ExceptionInformation[0] == 8 ? "running" : "reading", reinterpret_cast<void*>(record.ExceptionInformation[1]) );
				Write( file, line );
			}

			Write( file, "\nthe calls that led there (innermost first):\n" );

			const HANDLE process = GetCurrentProcess();
			const HANDLE thread = GetCurrentThread();

			SymSetOptions( SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES );
			SymInitializeW( process, NULL, TRUE );

			CONTEXT context = *info->ContextRecord;
			STACKFRAME64 frame = {};
			frame.AddrPC.Offset    = context.Rip;
			frame.AddrPC.Mode      = AddrModeFlat;
			frame.AddrFrame.Offset = context.Rbp;
			frame.AddrFrame.Mode   = AddrModeFlat;
			frame.AddrStack.Offset = context.Rsp;
			frame.AddrStack.Mode   = AddrModeFlat;

			for (int n=0; n < 40; ++n)
			{
				if (!StackWalk64( IMAGE_FILE_MACHINE_AMD64, process, thread, &frame, &context, NULL, SymFunctionTableAccess64, SymGetModuleBase64, NULL ) || !frame.AddrPC.Offset)
					break;

				const DWORD64 address = frame.AddrPC.Offset;

				// the module
				char module[MAX_PATH] = "?";
				const DWORD64 base = SymGetModuleBase64( process, address );

				if (base)
				{
					char path[MAX_PATH];

					if (GetModuleFileNameA( reinterpret_cast<HMODULE>(base), path, MAX_PATH ))
					{
						const char* name = std::strrchr( path, '\\' );
						std::snprintf( module, sizeof(module), "%s", name ? name + 1 : path );
					}
				}

				// the function
				alignas(SYMBOL_INFO) char symbolSpace[sizeof(SYMBOL_INFO) + 512];
				SYMBOL_INFO* const symbol = reinterpret_cast<SYMBOL_INFO*>(symbolSpace);
				symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
				symbol->MaxNameLen = 511;
				DWORD64 displacement = 0;
				const bool named = SymFromAddr( process, address, &displacement, symbol ) != FALSE;

				// the source line
				IMAGEHLP_LINE64 source = {};
				source.SizeOfStruct = sizeof(source);
				DWORD column = 0;
				const bool lined = SymGetLineFromAddr64( process, address, &column, &source ) != FALSE;

				if (lined)
				{
					const char* name = std::strrchr( source.FileName, '\\' );
					std::snprintf( line, sizeof(line), "  #%-2d %s!%s  %s:%lu\n", n, module, named ? symbol->Name : "?", name ? name + 1 : source.FileName, static_cast<unsigned long>(source.LineNumber) );
				}
				else
				{
					std::snprintf( line, sizeof(line), "  #%-2d %s!%s +0x%llx\n", n, module, named ? symbol->Name : "?", static_cast<unsigned long long>(base ? address - base : address) );
				}

				Write( file, line );
			}

			SymCleanup( process );

			std::fflush( stdout );

			if (file)
				std::fclose( file );

			return EXCEPTION_CONTINUE_SEARCH; // (then Windows ends it, as without this)
		}
	}

	void CrashReport::HeapCheckpoint(const char* const where,const long frame)
	{
		static const bool on = GetEnvironmentVariableW( heapCheckVariable, NULL, 0 ) != 0; // (CowKit 0.37.30.01: was NST_HEAPCHECK)
		static const char* lastGood = "(the start)";
		static long lastGoodFrame = -1;
		static bool reported = false;

		if (!on || reported)
			return;

		// every heap of the process (the C runtime's is the process heap; others may have their own)
		HANDLE heaps[64];
		const DWORD count = GetProcessHeaps( 64, heaps );
		DWORD damaged = count; // 1.540.63: the first damaged one

		for (DWORD i=0; i < count && i < 64; ++i)
		{
			if (!HeapValidate( heaps[i], 0, NULL ))
			{
				damaged = i;
				break;
			}
		}

		if (damaged == count)
		{
			lastGood = where;
			lastGoodFrame = frame;
			return;
		}

		reported = true;

		// 1.540.63: which heap: the program's own allocations (new, malloc, Qt's) are in the C runtime's, which is
		// the process heap; another one belongs to a library that made its own (a driver, Media Foundation ...)
		const HANDLE heap = heaps[damaged];
		const char* const whose =
		(
			heap == reinterpret_cast<HANDLE>(_get_heap_handle()) ? "the C runtime's (new, malloc, Qt): the program's own" :
			heap == GetProcessHeap()                             ? "the process heap" :
			                                                       "another (a library's own: a driver, Media Foundation ...)"
		);

		std::printf
		(
			"\nHEAP DAMAGED: found at \"%s\" (frame %ld); whole at \"%s\" (frame %ld) (the damage is between the two);"
			" heap %lu of %lu, %p: %s\n",
			where, frame, lastGood, lastGoodFrame, static_cast<unsigned long>(damaged + 1), static_cast<unsigned long>(count), static_cast<void*>(heap), whose
		);
		std::fflush( stdout );
	}

	void CrashReport::Install(const wchar_t* const file,const wchar_t* const variable)
	{
		crashFile[0] = L'\0';

		if (variable)
			wcsncpy_s( heapCheckVariable, variable, _TRUNCATE );

		if (file)
			wcsncpy_s( crashFile, file, _TRUNCATE );

		SetUnhandledExceptionFilter( OnCrash );
	}
}

#else

namespace cowkit::originals
{
	void CrashReport::Install(const wchar_t*,const wchar_t*)
	{
	}

	void CrashReport::HeapCheckpoint(const char*,long)
	{
	}
}

#endif
