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

// See the header.

#include <vector>
#include <QThread>
#include "CpuScheduling.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <pthread.h>
#include <pthread/qos.h>
#endif

namespace cowkit::originals
{
	namespace CpuScheduling
	{
#ifdef _WIN32
		namespace
		{
			// The calls are looked up in kernel32 when they are needed, and their structures
			// written out here as Microsoft documents them: they are Windows 10 / 11 additions,
			// which not every SDK the port may be built with declares (MinGW's don't), and an
			// older Windows simply does without them.

			struct PowerThrottlingState // PROCESS_ / THREAD_POWER_THROTTLING_STATE
			{
				ULONG Version;
				ULONG ControlMask;
				ULONG StateMask;
			};

			enum
			{
				POWER_THROTTLING_VERSION         = 1,   // ..._POWER_THROTTLING_CURRENT_VERSION
				POWER_THROTTLING_EXECUTION_SPEED = 0x1, // ..._POWER_THROTTLING_EXECUTION_SPEED
				POWER_THROTTLING_IGNORE_TIMER    = 0x4, // PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION (Windows 11)
				PROCESS_POWER_THROTTLING_CLASS   = 4,   // ProcessPowerThrottling in PROCESS_INFORMATION_CLASS
				THREAD_POWER_THROTTLING_CLASS    = 3,   // ThreadPowerThrottling in THREAD_INFORMATION_CLASS
				CPU_SET_INFORMATION_TYPE         = 0    // CpuSetInformation
			};

			struct SystemCpuSetInformation // SYSTEM_CPU_SET_INFORMATION, 32 bytes; only the fields used here are read
			{
				DWORD Size;
				DWORD Type;
				DWORD Id;
				WORD Group;
				BYTE LogicalProcessorIndex;
				BYTE CoreIndex;
				BYTE LastLevelCacheIndex;
				BYTE NumaNodeIndex;
				BYTE EfficiencyClass;
				BYTE AllFlags;
				DWORD SchedulingClass;
				DWORD64 AllocationTag;
			};

			static_assert( sizeof(SystemCpuSetInformation) == 32, "SYSTEM_CPU_SET_INFORMATION" );

			typedef BOOL (WINAPI* SetInformationFn)(HANDLE,int,LPVOID,DWORD);
			typedef BOOL (WINAPI* GetCpuSetsFn)(void*,ULONG,PULONG,HANDLE,ULONG);
			typedef BOOL (WINAPI* SelectCpuSetsFn)(HANDLE,const ULONG*,ULONG);

			template<typename Fn>
			Fn Kernel32(const char* name)
			{
				if (HMODULE const module = ::GetModuleHandleW( L"kernel32.dll" ))
					return reinterpret_cast<Fn>(reinterpret_cast<void*>(::GetProcAddress( module, name )));

				return NULL;
			}

			// the CPU sets of this process: id and efficiency class of each logical processor
			struct CpuSet
			{
				ULONG id;
				BYTE efficiencyClass;
			};

			std::vector<CpuSet> ReadCpuSets()
			{
				std::vector<CpuSet> sets;

				GetCpuSetsFn const getCpuSets = Kernel32<GetCpuSetsFn>( "GetSystemCpuSetInformation" );

				if (!getCpuSets)
					return sets;

				ULONG length = 0;
				getCpuSets( NULL, 0, &length, ::GetCurrentProcess(), 0 );

				if (!length)
					return sets;

				std::vector<unsigned char> buffer( length );

				if (!getCpuSets( buffer.data(), length, &length, ::GetCurrentProcess(), 0 ))
					return sets;

				for (ULONG offset=0; offset + sizeof(DWORD) * 2 <= length; )
				{
					const SystemCpuSetInformation& info = *reinterpret_cast<const SystemCpuSetInformation*>(buffer.data() + offset);

					if (!info.Size)
						break;

					if (info.Type == CPU_SET_INFORMATION_TYPE && offset + sizeof(SystemCpuSetInformation) <= length)
					{
						const CpuSet set = { info.Id, info.EfficiencyClass };
						sets.push_back( set );
					}

					offset += info.Size;
				}

				return sets;
			}
		}
#endif

		Info GetInfo()
		{
			Info info;

			const int ideal = QThread::idealThreadCount();
			info.logical = unsigned(ideal > 0 ? ideal : 1);
			info.performance = info.logical;
			info.classes = 0;

#ifdef _WIN32
			const std::vector<CpuSet> sets( ReadCpuSets() );

			if (!sets.empty())
			{
				BYTE highest = 0;

				for (const CpuSet& set : sets)
					highest = set.efficiencyClass > highest ? set.efficiencyClass : highest;

				std::vector<bool> seen( 256, false );
				info.classes = 0;
				info.performance = 0;

				for (const CpuSet& set : sets)
				{
					if (!seen[set.efficiencyClass])
					{
						seen[set.efficiencyClass] = true;
						++info.classes;
					}

					// a higher efficiency class is a faster (bigger) core
					if (set.efficiencyClass == highest)
						++info.performance;
				}

				info.logical = unsigned(sets.size());
			}
#endif
			return info;
		}

		bool ApplyToProcess()
		{
#ifdef _WIN32
			SetInformationFn const setInformation = Kernel32<SetInformationFn>( "SetProcessInformation" );

			if (!setInformation)
				return false;

			PowerThrottlingState state;

			state.Version = POWER_THROTTLING_VERSION;
			state.ControlMask = POWER_THROTTLING_EXECUTION_SPEED | POWER_THROTTLING_IGNORE_TIMER;
			state.StateMask = 0; // both turned off: full speed, and timer resolution honoured

			if (setInformation( ::GetCurrentProcess(), PROCESS_POWER_THROTTLING_CLASS, &state, sizeof(state) ))
				return true;

			// before Windows 11 the timer-resolution flag is unknown: try the speed alone
			state.ControlMask = POWER_THROTTLING_EXECUTION_SPEED;
			return setInformation( ::GetCurrentProcess(), PROCESS_POWER_THROTTLING_CLASS, &state, sizeof(state) ) != FALSE;
#else
			return false;
#endif
		}

		bool PreferPerformanceCores()
		{
#ifdef _WIN32
			if (SetInformationFn const setInformation = Kernel32<SetInformationFn>( "SetThreadInformation" ))
			{
				PowerThrottlingState state;

				state.Version = POWER_THROTTLING_VERSION;
				state.ControlMask = POWER_THROTTLING_EXECUTION_SPEED;
				state.StateMask = 0;

				setInformation( ::GetCurrentThread(), THREAD_POWER_THROTTLING_CLASS, &state, sizeof(state) );
			}

			const std::vector<CpuSet> sets( ReadCpuSets() );

			BYTE lowest = 0xFF, highest = 0;

			for (const CpuSet& set : sets)
			{
				lowest = set.efficiencyClass < lowest ? set.efficiencyClass : lowest;
				highest = set.efficiencyClass > highest ? set.efficiencyClass : highest;
			}

			if (sets.empty() || lowest == highest)
				return false; // all cores the same: nothing to prefer

			std::vector<ULONG> fast;

			for (const CpuSet& set : sets)
			{
				if (set.efficiencyClass == highest)
					fast.push_back( set.id );
			}

			SelectCpuSetsFn const selectCpuSets = Kernel32<SelectCpuSetsFn>( "SetThreadSelectedCpuSets" );
			return selectCpuSets && selectCpuSets( ::GetCurrentThread(), fast.data(), ULONG(fast.size()) ) != FALSE;
#elif defined(__APPLE__)
			return pthread_set_qos_class_self_np( QOS_CLASS_USER_INTERACTIVE, 0 ) == 0;
#else
			return false;
#endif
		}
	}
}
