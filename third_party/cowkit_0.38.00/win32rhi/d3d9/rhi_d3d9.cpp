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
// rhi_d3d9.cpp -- 0.37.31.01, requested by Forrest Cowcat.
// Classic IDirect3D9 (including XP). All calls, including destruction and Reset,
// are made on the Win32 window thread. No D3DX or shader compiler required.
#include "rhi_d3d9.h"
#include "../frame.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <d3d9.h>
#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

namespace win32rhi {
namespace d3d9 {
namespace {
template<class T> void release(T*& p)
{
    if (p) {
        p->Release();
        p = nullptr;
    }
}

using Factory = IDirect3D9* (WINAPI*)(UINT);
HMODULE dll = nullptr;
HWND focus = nullptr;
IDirect3D9* api = nullptr;
IDirect3DDevice9* device = nullptr;
D3DCAPS9 caps{};
std::string description;

D3DPRESENT_PARAMETERS params(HWND hwnd, UINT w, UINT h)
{
    D3DPRESENT_PARAMETERS p{};
    p.Windowed = TRUE;
    p.hDeviceWindow = hwnd;
    p.SwapEffect = D3DSWAPEFFECT_DISCARD;
    p.BackBufferFormat = D3DFMT_UNKNOWN;
    p.BackBufferCount = 1;
    p.BackBufferWidth = w;
    p.BackBufferHeight = h;
    // 0.37.35.55.06: setVsync (requested by Forrest Cowcat); a change makes the window's chain again (View::present)
    p.PresentationInterval = vsync() ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE;
    return p;
}

Result classify(HRESULT hr)
{
    if (SUCCEEDED(hr)) return Result::Ok;
    if (hr == D3DERR_DEVICELOST || hr == D3DERR_DEVICENOTRESET ||
        hr == D3DERR_DRIVERINTERNALERROR)
        return Result::DeviceLost;
    return Result::Failed;
}

// The primary chain belongs to a private, hidden window. No application HWND
// has to outlive the others. Reset invalidates all additional chains together.
class View;
std::vector<View*> views;
class View final : public Presenter {
public:
    explicit View(HWND h) : window(h) { views.push_back(this); }
    ~View() override
    {
        views.erase(std::find(views.begin(), views.end(), this));
        dropChain();
        release(texture);
    }
    void dropChain() { release(chain); }
    Result present(const Image&, int, int, const Rect*, int, uint32_t) override;
private:
    HWND window;
    IDirect3DSwapChain9* chain = nullptr;
    IDirect3DTexture9* texture = nullptr;
    int clientW = 0, clientH = 0;
    int imageW = 0, imageH = 0;
    bool chainVsync = false;   // 0.37.35.55.06: what the chain was made with
    UINT texW = 0, texH = 0;
    HRESULT upload(const Image&, const Rect&);
    HRESULT draw(int, int, uint32_t);
};

HRESULT ready()
{
    HRESULT hr = device->TestCooperativeLevel();
    if (hr != D3DERR_DEVICENOTRESET) return hr;
    // Managed textures retain their system-memory copies. draw() restores
    // the implicit render target before returning, even on failed draws.
    for (View* v : views) v->dropChain();
    auto p = params(focus, 1, 1);
    return device->Reset(&p);
}

UINT extent(int size)
{
    const UINT wanted = static_cast<UINT>(size);
    if (!(caps.TextureCaps & D3DPTEXTURECAPS_POW2)) return wanted;
    UINT value = 1;
    while (value < wanted) value *= 2;
    return value;
}

HRESULT View::upload(const Image& image, const Rect& r)
{
    if (r.w <= 0 || r.h <= 0) return S_OK;
    RECT box{std::max(0, r.x), std::max(0, r.y),
             static_cast<LONG>(std::min<int64_t>(image.width, int64_t(r.x) + r.w)),
             static_cast<LONG>(std::min<int64_t>(image.height, int64_t(r.y) + r.h))};
    if (box.left >= box.right || box.top >= box.bottom) return S_OK;
    D3DLOCKED_RECT lock{};
    HRESULT hr = texture->LockRect(0, &lock, &box, 0);
    if (FAILED(hr)) return hr;
    const size_t bytes = static_cast<size_t>(box.right - box.left) * sizeof(uint32_t);
    for (LONG y = box.top; y < box.bottom; ++y) {
        const auto* src = image.pixels + static_cast<size_t>(y) * image.stride + box.left;
        auto* dst = static_cast<unsigned char*>(lock.pBits) + std::ptrdiff_t(y - box.top) * lock.Pitch;
        std::memcpy(dst, src, bytes);
    }
    return texture->UnlockRect(0);
}

// D3D9 transformed vertices use integer pixel centres. Shift the edges by
// half a pixel, including when the destination extends beyond the viewport.
HRESULT View::draw(int w, int h, uint32_t fill)
{
    struct Vertex { float x, y, z, rhw, u, v; };
    const float x = static_cast<float>(w) - 0.5f, y = static_cast<float>(h) - 0.5f;
    const float u = static_cast<float>(imageW) / static_cast<float>(texW);
    const float v = static_cast<float>(imageH) / static_cast<float>(texH);
    const Vertex quad[] = {
        {-0.5f, -0.5f, 0, 1, 0, 0}, {x, -0.5f, 0, 1, u, 0},
        {-0.5f, y, 0, 1, 0, v}, {x, y, 0, 1, u, v}
    };
    IDirect3DSurface9 *original = nullptr, *target = nullptr;
    HRESULT hr = device->GetRenderTarget(0, &original);
    if (FAILED(hr)) return hr;
    hr = chain->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &target);
    if (SUCCEEDED(hr)) hr = device->SetRenderTarget(0, target);
    release(target);
    if (SUCCEEDED(hr)) {
        // SetRenderTarget also sets a viewport matching the new back buffer.
        hr = device->Clear(0, nullptr, D3DCLEAR_TARGET, fill | 0xff000000u, 1.0f, 0);
        if (SUCCEEDED(hr)) hr = device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        if (SUCCEEDED(hr)) hr = device->SetRenderState(D3DRS_LIGHTING, FALSE);
        if (SUCCEEDED(hr)) hr = device->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
        if (SUCCEEDED(hr)) hr = device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
        if (SUCCEEDED(hr)) hr = device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
        if (SUCCEEDED(hr)) hr = device->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        if (SUCCEEDED(hr)) hr = device->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        if (SUCCEEDED(hr)) hr = device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        if (SUCCEEDED(hr)) hr = device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        if (SUCCEEDED(hr)) hr = device->SetTexture(0, texture);
        if (SUCCEEDED(hr)) hr = device->BeginScene();
        if (SUCCEEDED(hr)) {
            hr = device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, static_cast<UINT>(sizeof(Vertex)));
            const HRESULT end = device->EndScene();
            if (SUCCEEDED(hr)) hr = end;
        }
        const HRESULT unbind = device->SetTexture(0, nullptr);
        const HRESULT restore = device->SetRenderTarget(0, original);
        if (SUCCEEDED(hr)) hr = unbind;
        if (SUCCEEDED(hr)) hr = restore;
    }
    release(original);
    if (FAILED(hr)) return hr;
    return chain->Present(nullptr, nullptr, nullptr, nullptr, 0);
}

Result View::present(const Image& image, int w, int h, const Rect* dirty, int n, uint32_t fill)
{
    RECT area{};
    if (!GetClientRect(window, &area)) return Result::Failed;
    if (area.right <= 0 || area.bottom <= 0 || !image.pixels || image.width <= 0 || image.height <= 0) {
        dropChain(); // force a full upload when this window becomes visible again
        return Result::Ok;
    }
    if (!detail::valid(image, w, h, dirty, n)) return Result::Failed;
    HRESULT hr = ready();
    if (FAILED(hr)) { dropChain(); return classify(hr); }
    if (!chain || clientW != area.right || clientH != area.bottom || chainVsync != vsync()) {
        dropChain();
        auto p = params(window, static_cast<UINT>(area.right), static_cast<UINT>(area.bottom));
        hr = device->CreateAdditionalSwapChain(&p, &chain);
        if (FAILED(hr)) return classify(hr);
        chainVsync = vsync();
        clientW = area.right;
        clientH = area.bottom;
        n = -1; // also covers changes while minimized
    }
    if (!texture || imageW != image.width || imageH != image.height) {
        release(texture);
        texW = extent(image.width);
        texH = extent(image.height);
        if (caps.TextureCaps & D3DPTEXTURECAPS_SQUAREONLY) texW = texH = std::max(texW, texH);
        if (texW > caps.MaxTextureWidth || texH > caps.MaxTextureHeight) return Result::Failed;
        hr = device->CreateTexture(texW, texH, 1, 0, D3DFMT_X8R8G8B8,
                                   D3DPOOL_MANAGED, &texture, nullptr);
        if (FAILED(hr)) return classify(hr);
        imageW = image.width;
        imageH = image.height;
        n = -1;
    }
    // Lock only changed regions. The runtime manages GPU transfers and may
    // merge them. X8R8G8B8 deliberately ignores the fourth byte of each DIB pixel.
    if (n < 0) hr = upload(image, {0, 0, imageW, imageH});
    else for (int i = 0; i < n && SUCCEEDED(hr); ++i) hr = upload(image, dirty[i]);
    if (SUCCEEDED(hr)) hr = draw(w, h, fill);
    // An upload may have stopped halfway. Rebuild from the next complete image.
    if (FAILED(hr)) dropChain();
    return classify(hr);
}
} // namespace

void stop()
{
    release(device);
    release(api);
    if (focus) DestroyWindow(focus);
    focus = nullptr;
    if (dll) FreeLibrary(dll);
    dll = nullptr;
    description.clear();
}

bool start(bool allowSoftware, std::string& why)
{
    auto fail = [&](const char* reason) {
        why = reason;
        stop();
        return false;
    };
    // Use the system directory explicitly, including on XP.
    wchar_t path[MAX_PATH]{};
    constexpr wchar_t suffix[] = L"\\d3d9.dll";
    const UINT len = GetSystemDirectoryW(path, MAX_PATH);
    if (!len || len > MAX_PATH - sizeof(suffix) / sizeof(wchar_t))
        return fail("cannot locate system d3d9.dll");
    std::memcpy(path + len, suffix, sizeof suffix);
    dll = LoadLibraryW(path);
    if (!dll) return fail("d3d9.dll unavailable");
    const FARPROC proc = GetProcAddress(dll, "Direct3DCreate9");
    Factory factory = nullptr;
    static_assert(sizeof(factory) == sizeof(proc));
    std::memcpy(&factory, &proc, sizeof factory);
    if (!factory) return fail("Direct3DCreate9 unavailable");
    api = factory(D3D_SDK_VERSION);
    if (!api) return fail("Direct3DCreate9 failed");

    D3DADAPTER_IDENTIFIER9 id{};
    if (FAILED(api->GetAdapterIdentifier(D3DADAPTER_DEFAULT, 0, &id)))
        return fail("cannot identify Direct3D 9 adapter");
    const bool software = id.VendorId == 0x1414 && id.DeviceId == 0x8c;
    if (!allowSoftware && software) return fail("Microsoft software adapter refused");
    focus = CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"CowKit Direct3D 9",
                            WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!focus) return fail("cannot create Direct3D 9 focus window");
    auto p = params(focus, 1, 1);
    // Software vertex processing on a HAL device only transforms four vertices.
    // This does not request a software rasterizer or the reference device.
    const HRESULT hr = api->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, focus,
        D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &p, &device);
    if (FAILED(hr)) {
        char msg[80]{};
        std::snprintf(msg, sizeof msg, "Direct3D 9 HAL creation failed (0x%08lx)", static_cast<unsigned long>(hr));
        return fail(msg);
    }
    if (FAILED(device->GetDeviceCaps(&caps))) return fail("cannot read Direct3D 9 caps");
    description = std::string("Direct3D 9 on ") + id.Description + (software ? " (software)" : "");
    return true;
}

const char* info() { return description.c_str(); }

Presenter* createPresenter(void* hwnd, std::string& why)
{
    if (!device || !IsWindow(static_cast<HWND>(hwnd))) {
        why = "Direct3D 9 needs a device and a valid HWND";
        return nullptr;
    }
    return new View(static_cast<HWND>(hwnd));
}
} // namespace d3d9
} // namespace win32rhi
