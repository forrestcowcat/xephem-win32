/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11/graphics (0.37.35.08): the graphics options of Forrest Cowcat's Qt port of Consed
 * (performance display, HDR switch, shadows, anti-aliasing, vertical sync) for windows shown by
 * cowkit_x11 or by cowkit_motif's XPresenter. His design; no Consed code is used. No Qt, no X.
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
// gfxload.cpp -- the GPU's load for the performance display.  CowKit 0.37.35.08, requested by Forrest
// Cowcat; as GpuLoadQt of cowkit_originals/rhi (rhiPerfOverlay_qt.cpp), without Qt.
//  - Windows 10 and later: the "GPU Engine" performance counters (Task Manager's GPU graphs): the 3D
//    engines' use by all processes, of the busiest GPU.  pdh.dll is found at run time;
//  - Linux: /sys/class/drm/card*/device/gpu_busy_percent (AMD's driver);
//  - otherwise not known.
// A thread of its own asks once a second; it ends with the process.
#include "gfxhud.h"

#include <algorithm>
#include <atomic>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <pdh.h>
#include <pdhmsg.h>

#include <map>
#include <string>
#include <vector>
#else
#include <chrono>
#include <cstdio>
#include <thread>
#endif

namespace cowkit::graphics {

namespace {

std::atomic<int> load{-1};

#ifdef _WIN32

template <class F> bool find(HMODULE m, const char* name, F& f)
{
    f = reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(m, name)));
    return f != nullptr;
}

DWORD WINAPI measure(void*)
{
    HMODULE dll = LoadLibraryW(L"pdh.dll");
    decltype(&PdhOpenQueryW) open;
    decltype(&PdhCollectQueryData) collect;
    decltype(&PdhGetFormattedCounterArrayW) get;
    PDH_STATUS(WINAPI * add)(PDH_HQUERY, LPCWSTR, DWORD_PTR, PDH_HCOUNTER*);   // (Windows Vista and later)
    PDH_HQUERY query = nullptr;
    PDH_HCOUNTER counter = nullptr;
    if (!dll || !find(dll, "PdhOpenQueryW", open) || !find(dll, "PdhCollectQueryData", collect) ||
        !find(dll, "PdhGetFormattedCounterArrayW", get) || !find(dll, "PdhAddEnglishCounterW", add) ||
        open(nullptr, 0, &query) != ERROR_SUCCESS ||
        add(query, L"\\GPU Engine(*engtype_3D)\\Utilization Percentage", 0, &counter) != ERROR_SUCCESS)
        return 0;
    collect(query);   // a rate: the first sample has no value
    for (;;) {
        Sleep(1000);
        int percent = -1;
        DWORD bytes = 0, count = 0;
        const DWORD format = PDH_FMT_DOUBLE | PDH_FMT_NOCAP100;
        if (collect(query) == ERROR_SUCCESS &&
            get(counter, format, &bytes, &count, nullptr) == static_cast<PDH_STATUS>(PDH_MORE_DATA) && bytes) {
            std::vector<PDH_FMT_COUNTERVALUE_ITEM_W> items(bytes / sizeof(PDH_FMT_COUNTERVALUE_ITEM_W) + 1);
            if (get(counter, format, &bytes, &count, items.data()) == ERROR_SUCCESS) {
                // an instance for each process and engine: pid_N_luid_0xA_0xB_phys_0_eng_N_engtype_3D
                std::map<std::wstring, double> gpus;
                for (DWORD i = 0; i < count; ++i) {
                    const DWORD s = items[i].FmtValue.CStatus;
                    if (s != PDH_CSTATUS_VALID_DATA && s != PDH_CSTATUS_NEW_DATA)
                        continue;
                    const std::wstring name = items[i].szName ? items[i].szName : L"";
                    const size_t a = name.find(L"luid_"), b = a == std::wstring::npos ? a : name.find(L"_phys", a);
                    gpus[a == std::wstring::npos ? std::wstring() : name.substr(a, b - a)] += items[i].FmtValue.doubleValue;
                }
                double most = 0.0;
                for (const auto& g : gpus)
                    most = std::max(most, g.second);
                if (count)
                    percent = std::min(100, static_cast<int>(most + 0.5));
            }
        }
        load = percent;
    }
}

void begin()
{
    HANDLE t = CreateThread(nullptr, 0, measure, nullptr, 0, nullptr);
    if (t)
        CloseHandle(t);
}

#else

void begin()
{
#ifdef __linux__
    std::thread([] {
        for (;;) {
            int most = -1;
            for (int card = 0; card < 16; ++card) {
                char name[80];
                std::snprintf(name, sizeof name, "/sys/class/drm/card%d/device/gpu_busy_percent", card);
                if (std::FILE* f = std::fopen(name, "r")) {
                    int v;
                    if (std::fscanf(f, "%d", &v) == 1)
                        most = std::max(most, v);
                    std::fclose(f);
                }
            }
            load = most;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }).detach();
#endif
}

#endif

}  // namespace

int gpuLoad()
{
    static bool once = false;
    if (!once) {
        once = true;
        begin();
    }
    return load;
}

}  // namespace cowkit::graphics
