/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * Win32RHI: CowKit's own graphics layer for Windows, with no Qt -- one small interface over the GPU APIs
 * (Direct3D 11 first; Direct3D 12, Vulkan, Direct3D 9 later), in the spirit of Qt's QRhi.  Its first
 * user: cowkit_x11's Win32 windows (tier 3a, MINE), which it presents: GDI draws the X picture, Win32RHI
 * shows it, and when it cannot, GDI shows it itself.  Written from scratch (Forrest Cowcat, 2026-12-18:
 * "那就自己写 开始").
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
// win32rhi.cpp -- [patched] CowKit 0.37.18 (tier 3a-R1), requested by Forrest Cowcat.
// The API names and the one device: start() hands over to the backend asked for (d3d11/rhi_d3d11.cpp;
// [patched] 0.37.19: d3d12/rhi_d3d12.cpp).
#include "backend.h"
#if defined(_WIN32)
#include "opengl/rhi_opengl.h"
#include "d3d9/rhi_d3d9.h"
#include "d3d11/rhi_d3d11.h"
#include "d3d12/rhi_d3d12.h"
#elif defined(__linux__) && !defined(__ANDROID__)
#include "opengl/rhi_opengl.h"
#endif
namespace win32rhi {
namespace {
struct Backend {
    Api id;
    const char* key;
    const char* label;
    bool (*start)(bool, std::string&);
    void (*stop)();
    const char* (*info)();
    Presenter* (*create)(void*, std::string&);
};
#define RHI(id, ns, label) {Api::id, #ns, label, ns::start, ns::stop, ns::info, ns::createPresenter}
const Backend entries[] = {
#if defined(_WIN32)
    RHI(D3D11,d3d11,"Direct3D 11"), RHI(D3D12,d3d12,"Direct3D 12"),
    RHI(OpenGL,opengl,"OpenGL"), RHI(D3D9,d3d9,"Direct3D 9"),
    RHI(Vulkan,vulkan,"Vulkan"), RHI(OpenGLES,gles,"OpenGL ES"),
#elif defined(__APPLE__)
    RHI(Metal,metal,"Metal"),
#elif defined(__linux__) && !defined(__ANDROID__)
    RHI(Vulkan,vulkan,"Vulkan"),   // [patched] CowKit 0.37.46, requested by Forrest Cowcat
    RHI(OpenGL,opengl,"OpenGL"),   // 0.38.11, requested by Forrest Cowcat: opengl/rhi_opengl_x11.cpp
#endif
    {Api::None, "", "none", nullptr, nullptr, nullptr, nullptr}
};
#undef RHI
const Backend* active = nullptr;
Look current;   // [patched] CowKit 0.37.38, requested by Forrest Cowcat
const Backend& lookup(Api id) {
    for (const auto& b : entries) if (b.id == id) return b;
    return entries[sizeof(entries)/sizeof(entries[0])-1];
}
}
const char* key(Api a) { return lookup(a).key; }
const char* displayName(Api a) { return lookup(a).label; }
Api apiOfKey(const std::string& name) {
    for (const auto& b : entries) if (name == b.key) return b.id;
    return Api::None;
}
bool start(Api api, bool software, std::string& why) {
    why.clear();
    if (active) { why = "already started"; return false; }
    const auto& b = lookup(api);
    if (!b.start) { why = "graphics API unavailable on this platform"; return false; }
    if (!b.start(software, why)) return false;
    active = &b;
    return true;
}
void stop() {
    if (active) active->stop();
    active = nullptr;
}
Api started() { return active ? active->id : Api::None; }
// [patched] CowKit 0.37.38, requested by Forrest Cowcat: the look of the last step (Direct3D 11 first)
bool compiledWith(Feature f) {
#if defined(_WIN32)
    return d3d11::compiledWith(f);
#else
    (void)f;
    return false;
#endif
}
bool supports(Feature f) {
#if defined(_WIN32)
    return active && active->id == Api::D3D11 && d3d11::supports(f);
#else
    (void)f;
    return false;
#endif
}
void setLook(const Look& l) { current = l; }
const Look& look() { return current; }
static bool waitForBlank = false;   // 0.37.35.55.06: setVsync (requested by Forrest Cowcat)
void setVsync(bool wait) { waitForBlank = wait; }
bool vsync() { return waitForBlank; }
const char* info() { return active ? active->info() : ""; }
Presenter* createPresenter(void* target, std::string& why) {
    why.clear();
    if (!active) { why = "no graphics API started"; return nullptr; }
    return active->create(target, why);
}
}
