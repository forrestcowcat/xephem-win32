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
// rhi_d3d12.cpp -- [patched] CowKit 0.37.19 (tier 3a-R3), requested by Forrest Cowcat (14:48 "还能推进吗",
// 15:31 again).  Win32RHI's Direct3D 12 backend, presenting only, the same job as d3d11/rhi_d3d11.cpp: one
// device and one direct queue; per window a flip-model swap chain (Direct3D 12 has no other), the CPU
// image in a texture of its own size (only the changed rectangles copied, through an upload buffer of
// the texture's copy layout), one triangle over the client area (the same nearest-neighbour shader, the
// two numbers it needs as root constants), Present(0, 0) (Present(1, 0) with setVsync, 0.37.35.55.06).
// Direct3D 12 leaves the waiting to us: each present waits for the GPU to finish it (a fence) before it
// returns, so the next present may write the upload buffer and the command allocator again.  A window
// presents at most a few dozen times a second and the work is one copy and one triangle: the wait is
// short, and nothing is shared between frames in flight.
// Everything is looked up at run time (d3d12.dll, dxgi.dll, d3dcompiler_47.dll): the program imports
// nothing new; where there is no Direct3D 12 (Windows 7 / 8.1, or a GPU without a Direct3D 12 driver)
// start() says why.
#include "rhi_d3d12.h"
#include "../frame.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <dxgi1_4.h>

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstring>

namespace win32rhi {
namespace d3d12 {

namespace {

template <class T> void release(T*& p)
{
    if (p) {
        p->Release();
        p = nullptr;
    }
}

std::string hex(HRESULT hr)
{
    char b[32];
    std::snprintf(b, sizeof b, "0x%08lx", static_cast<unsigned long>(hr));
    return b;
}

std::string utf8(const wchar_t* w)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    if (n <= 1)
        return std::string();
    std::string s(static_cast<size_t>(n - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w, -1, &s[0], n, nullptr, nullptr);
    return s;
}

// the same shader as Direct3D 11's; P comes from 12 root constants
const char kShaders[] =
    "cbuffer P : register(b0) { float4 dstImg; float4 fill; float4 hdr; };\n"   // dstImg: dst w, h, image w, h
    "Texture2D<float4> img : register(t0);\n"
    "float4 vsMain(uint id : SV_VertexID) : SV_Position {\n"
    "    float2 p = float2((id << 1) & 2, id & 2);\n"
    "    return float4(p * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);\n"
    "}\n"
    "float4 psMain(float4 pos : SV_Position) : SV_Target {\n"
    "    if (pos.x >= dstImg.x || pos.y >= dstImg.y) return fill;\n"
    "    int2 t = int2(floor(pos.xy * dstImg.zw / dstImg.xy));\n"
    "    t = min(t, int2(dstImg.zw) - 1);\n"
    "    return float4(img.Load(int3(t, 0)).rgb, 1.0);\n"
    "}\n"
    // [patched] 0.37.35.08: HDR (scRGB: linear, 1.0 = 80 nits); hdr: SDR white, peak
    "float4 psHdr(float4 pos : SV_Position) : SV_Target {\n"
    "    float4 c = float4(fill.rgb, 0.0);\n"
    "    if (pos.x < dstImg.x && pos.y < dstImg.y) {\n"
    "        int2 t = min(int2(floor(pos.xy * dstImg.zw / dstImg.xy)), int2(dstImg.zw) - 1);\n"
    "        c = img.Load(int3(t, 0));\n"
    "    }\n"
    "    float hi = max(c.r, max(c.g, c.b)), lo = min(c.r, min(c.g, c.b));\n"
    "    float k = c.a > 0.5 && hi > 0.0 ? lerp(hdr.x, hdr.y, (hi - lo) / hi) : hdr.x;\n"
    "    float3 l = c.rgb <= 0.04045 ? c.rgb / 12.92 : pow(abs((c.rgb + 0.055) / 1.055), 2.4);\n"
    "    return float4(l * k, 1.0);\n"
    "}\n";

typedef HRESULT(WINAPI* CreateDeviceFn)(IUnknown*, D3D_FEATURE_LEVEL, REFIID, void**);
typedef HRESULT(WINAPI* SerializeRootSignatureFn)(const D3D12_ROOT_SIGNATURE_DESC*, D3D_ROOT_SIGNATURE_VERSION, ID3DBlob**, ID3DBlob**);
typedef HRESULT(WINAPI* CreateFactory1Fn)(REFIID, void**);

HMODULE d3d12Dll = nullptr, dxgiDll = nullptr, compilerDll = nullptr;
IDXGIFactory4* factory = nullptr;
ID3D12Device* dev = nullptr;
ID3D12CommandQueue* queue = nullptr;
ID3D12RootSignature* rootSig = nullptr;
ID3D12PipelineState* pso = nullptr;
ID3D12PipelineState* psoHdr = nullptr;   // [patched] 0.37.35.08
ID3D12Fence* fence = nullptr;
HANDLE fenceEvent = nullptr;
UINT64 fenceValue = 0;
std::string infoLine;

bool removed()
{
    return dev && FAILED(dev->GetDeviceRemovedReason());
}

// all work given to the queue so far is done (false: the device is gone, or waiting failed)
bool waitIdle()
{
    if (!queue || !fence)
        return true;
    if (!fenceEvent) return false;
    ++fenceValue;
    if (FAILED(queue->Signal(fence, fenceValue)))
        return false;
    if (fence->GetCompletedValue() < fenceValue) {
        if (FAILED(fence->SetEventOnCompletion(fenceValue, fenceEvent)))
            return false;
        // An earlier timed-out registration can signal this same event.
        // Only the completed fence value permits reusing the upload buffer.
        const DWORD begin = GetTickCount();
        while (fence->GetCompletedValue() < fenceValue) {
            const DWORD elapsed = GetTickCount() - begin;
            if (elapsed >= 5000 || WaitForSingleObject(fenceEvent, 5000 - elapsed) != WAIT_OBJECT_0)
                return false;
        }
    }
    return !removed();
}

void releaseAll()
{
    waitIdle();
    release(pso);
    release(psoHdr);
    release(rootSig);
    release(fence);
    if (fenceEvent) {
        CloseHandle(fenceEvent);
        fenceEvent = nullptr;
    }
    release(queue);
    release(dev);
    release(factory);
    fenceValue = 0;
}

bool compile(const char* entry, const char* target, ID3DBlob** out, std::string& why)
{
    if (!compilerDll)
        compilerDll = LoadLibraryW(L"d3dcompiler_47.dll");
    pD3DCompile fn = compilerDll ? reinterpret_cast<pD3DCompile>(reinterpret_cast<void*>(GetProcAddress(compilerDll, "D3DCompile"))) : nullptr;
    if (!fn) {
        why = "d3dcompiler_47.dll (D3DCompile) not found";
        return false;
    }
    ID3DBlob* errors = nullptr;
    HRESULT hr = fn(kShaders, sizeof kShaders - 1, "win32rhi_d3d12", nullptr, nullptr, entry, target,
                    D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, out, &errors);
    if (FAILED(hr)) {
        why = std::string("shader ") + entry + " did not compile (" + hex(hr) + ")";
        if (errors) {
            why += ": ";
            why.append(static_cast<const char*>(errors->GetBufferPointer()), errors->GetBufferSize());
        }
        release(errors);
        return false;
    }
    release(errors);
    return true;
}

D3D12_RESOURCE_BARRIER transition(ID3D12Resource* r, D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to)
{
    D3D12_RESOURCE_BARRIER b;
    std::memset(&b, 0, sizeof b);
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = r;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = from;
    b.Transition.StateAfter = to;
    return b;
}

class PresenterD3D12 : public Presenter {
public:
    explicit PresenterD3D12(HWND h) : hwnd(h) {}
    ~PresenterD3D12() override
    {
        waitIdle();
        if (upMapped && upload)
            upload->Unmap(0, nullptr);
        release(upload);
        release(tex);
        release(back[0]);
        release(back[1]);
        release(list);
        release(alloc);
        release(srvHeap);
        release(rtvHeap);
        release(swap);
    }
    bool init(std::string& why);
    Result present(const Image& img, int dstW, int dstH, const Rect* dirty, int n, uint32_t fill) override;
    bool setHdr(const Hdr& h) override;   // [patched] 0.37.35.08

private:
    Hdr hdr;
    HWND hwnd;
    IDXGISwapChain3* swap = nullptr;
    ID3D12DescriptorHeap* rtvHeap = nullptr;
    ID3D12DescriptorHeap* srvHeap = nullptr;
    ID3D12CommandAllocator* alloc = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    ID3D12Resource* back[2] = { nullptr, nullptr };
    ID3D12Resource* tex = nullptr;
    ID3D12Resource* upload = nullptr;   // the texture's copy layout, kept mapped
    unsigned char* upMapped = nullptr;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT foot;
    UINT rtvStep = 0;
    bool refresh = true;
    UINT bufW = 0, bufH = 0;
    int texW = 0, texH = 0;
    bool texIsShaderResource = false;
    bool pending = false;

    Result lostOr(HRESULT hr) const
    {
        if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET || hr == DXGI_ERROR_DEVICE_HUNG || removed())
            return Result::DeviceLost;
        return Result::Failed;
    }
    HRESULT makeTargets()
    {
        D3D12_CPU_DESCRIPTOR_HANDLE h = rtvHeap->GetCPUDescriptorHandleForHeapStart();
        for (UINT i = 0; i < 2; ++i) {
            HRESULT hr = swap->GetBuffer(i, IID_PPV_ARGS(&back[i]));
            if (FAILED(hr))
                return hr;
            dev->CreateRenderTargetView(back[i], nullptr, h);
            h.ptr += rtvStep;
        }
        return S_OK;
    }
    HRESULT makeTexture(int w, int h);
    void copyRect(const Image& img, int x, int y, int w, int h)
    {
        if (!detail::clip(img, x, y, w, h))
            return;
        const size_t pitch = foot.Footprint.RowPitch;
        for (int r = 0; r < h; ++r)
            std::memcpy(upMapped + foot.Offset + static_cast<size_t>(y + r) * pitch + static_cast<size_t>(x) * 4u,
                        img.pixels + static_cast<size_t>(y + r) * static_cast<size_t>(img.stride) + static_cast<size_t>(x),
                        static_cast<size_t>(w) * 4u);
        D3D12_TEXTURE_COPY_LOCATION dst, src;
        std::memset(&dst, 0, sizeof dst);
        std::memset(&src, 0, sizeof src);
        dst.pResource = tex;
        dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        dst.SubresourceIndex = 0;
        src.pResource = upload;
        src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        src.PlacedFootprint = foot;
        D3D12_BOX box = { static_cast<UINT>(x), static_cast<UINT>(y), 0, static_cast<UINT>(x + w), static_cast<UINT>(y + h), 1 };
        list->CopyTextureRegion(&dst, static_cast<UINT>(x), static_cast<UINT>(y), 0, &src, &box);
    }
};

bool PresenterD3D12::init(std::string& why)
{
    DXGI_SWAP_CHAIN_DESC1 d;
    std::memset(&d, 0, sizeof d);
    d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    d.SampleDesc.Count = 1;
    d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    d.BufferCount = 2;
    d.Scaling = DXGI_SCALING_STRETCH;
    d.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    IDXGISwapChain1* s1 = nullptr;
    HRESULT hr = factory->CreateSwapChainForHwnd(queue, hwnd, &d, nullptr, nullptr, &s1);
    if (FAILED(hr)) {
        d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        hr = factory->CreateSwapChainForHwnd(queue, hwnd, &d, nullptr, nullptr, &s1);
    }
    if (FAILED(hr)) {
        why = "CreateSwapChainForHwnd failed (" + hex(hr) + ")";
        return false;
    }
    hr = s1->QueryInterface(IID_PPV_ARGS(&swap));
    release(s1);
    if (FAILED(hr)) {
        why = "no IDXGISwapChain3 (" + hex(hr) + ")";
        return false;
    }
    factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
    D3D12_DESCRIPTOR_HEAP_DESC hd;
    std::memset(&hd, 0, sizeof hd);
    hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    hd.NumDescriptors = 2;
    hr = dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&rtvHeap));
    if (SUCCEEDED(hr)) {
        hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        hd.NumDescriptors = 1;
        hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        hr = dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&srvHeap));
    }
    if (SUCCEEDED(hr))
        hr = dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc));
    if (SUCCEEDED(hr))
        hr = dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, IID_PPV_ARGS(&list));
    if (SUCCEEDED(hr))
        hr = list->Close();
    if (FAILED(hr)) {
        why = "descriptor heaps / command list failed (" + hex(hr) + ")";
        return false;
    }
    rtvStep = dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    DXGI_SWAP_CHAIN_DESC1 got;
    if (SUCCEEDED(swap->GetDesc1(&got))) {
        bufW = got.Width;
        bufH = got.Height;
    }
    hr = makeTargets();
    if (FAILED(hr)) {
        why = "swap chain buffers failed (" + hex(hr) + ")";
        return false;
    }
    return true;
}

HRESULT PresenterD3D12::makeTexture(int w, int h)
{
    if (upMapped && upload)
        upload->Unmap(0, nullptr);
    upMapped = nullptr;
    release(upload);
    release(tex);
    texIsShaderResource = false;
    D3D12_RESOURCE_DESC t;
    std::memset(&t, 0, sizeof t);
    t.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    t.Width = static_cast<UINT64>(w);
    t.Height = static_cast<UINT>(h);
    t.DepthOrArraySize = 1;
    t.MipLevels = 1;
    t.Format = DXGI_FORMAT_B8G8R8A8_UNORM;   // the DIB's bytes: B, G, R, x (x not used)
    t.SampleDesc.Count = 1;
    t.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    D3D12_HEAP_PROPERTIES hp;
    std::memset(&hp, 0, sizeof hp);
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    HRESULT hr = dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &t, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&tex));
    if (FAILED(hr))
        return hr;
    UINT64 total = 0;
    dev->GetCopyableFootprints(&t, 0, 1, 0, &foot, nullptr, nullptr, &total);
    D3D12_RESOURCE_DESC b;
    std::memset(&b, 0, sizeof b);
    b.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    b.Width = total;
    b.Height = 1;
    b.DepthOrArraySize = 1;
    b.MipLevels = 1;
    b.SampleDesc.Count = 1;
    b.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    hp.Type = D3D12_HEAP_TYPE_UPLOAD;
    hr = dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &b, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&upload));
    if (FAILED(hr))
        return hr;
    D3D12_RANGE none = { 0, 0 };   // the CPU only writes it
    void* p = nullptr;
    hr = upload->Map(0, &none, &p);
    if (FAILED(hr))
        return hr;
    upMapped = static_cast<unsigned char*>(p);
    D3D12_SHADER_RESOURCE_VIEW_DESC sv;
    std::memset(&sv, 0, sizeof sv);
    sv.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    sv.Texture2D.MipLevels = 1;
    dev->CreateShaderResourceView(tex, &sv, srvHeap->GetCPUDescriptorHandleForHeapStart());
    texW = w;
    texH = h;
    return S_OK;
}

// [patched] 0.37.35.08: as rhi_d3d11.cpp's
bool PresenterD3D12::setHdr(const Hdr& h)
{
    if (h.on == hdr.on) {
        hdr = h;
        return true;
    }
    if ((h.on && !psoHdr) || !waitIdle())
        return false;
    pending = false;
    release(back[0]);
    release(back[1]);
    refresh = true;
    const DXGI_FORMAT f = h.on ? DXGI_FORMAT_R16G16B16A16_FLOAT : DXGI_FORMAT_B8G8R8A8_UNORM;
    const DXGI_COLOR_SPACE_TYPE cs = h.on ? DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709 : DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709;
    const bool ok = SUCCEEDED(swap->ResizeBuffers(2, bufW, bufH, f, 0)) && SUCCEEDED(swap->SetColorSpace1(cs));
    if (ok)
        hdr = h;
    else
        swap->ResizeBuffers(2, bufW, bufH, hdr.on ? DXGI_FORMAT_R16G16B16A16_FLOAT : DXGI_FORMAT_B8G8R8A8_UNORM, 0);
    return SUCCEEDED(makeTargets()) && ok;
}

Result PresenterD3D12::present(const Image& img, int dstW, int dstH, const Rect* dirty, int n, uint32_t fill)
{
    RECT c;
    if (!GetClientRect(hwnd, &c))
        return Result::Failed;
    const UINT cw = static_cast<UINT>(std::max<LONG>(0, c.right - c.left)), ch = static_cast<UINT>(std::max<LONG>(0, c.bottom - c.top));
    if (cw == 0 || ch == 0 || !img.pixels || img.width <= 0 || img.height <= 0) {
        refresh = true;
        return Result::Ok;
    }
    if (!detail::valid(img, dstW, dstH, dirty, n)) return Result::Failed;
    if (pending && !waitIdle()) return removed() ? Result::DeviceLost : Result::Failed;
    pending = false;
    const bool full = refresh || cw != bufW || ch != bufH;
    refresh = true; // only a completed frame establishes a new dirty-rect baseline
    HRESULT hr;
    if (cw != bufW || ch != bufH || !back[0] || !back[1]) {
        // the GPU is idle here (every present waits for itself), so the buffers can go
        release(back[0]);
        release(back[1]);
        hr = swap->ResizeBuffers(2, cw, ch, DXGI_FORMAT_UNKNOWN, 0);
        if (FAILED(hr))
            return lostOr(hr);
        bufW = cw;
        bufH = ch;
        hr = makeTargets();
        if (FAILED(hr))
            return lostOr(hr);
    }
    bool all = full || n < 0;
    if (!tex || !upMapped || texW != img.width || texH != img.height) {
        hr = makeTexture(img.width, img.height);
        if (FAILED(hr))
            return lostOr(hr);
        all = true;
    }
    hr = alloc->Reset();
    if (SUCCEEDED(hr))
        hr = list->Reset(alloc, hdr.on ? psoHdr : pso);
    if (FAILED(hr))
        return lostOr(hr);
    if (texIsShaderResource) {
        D3D12_RESOURCE_BARRIER b = transition(tex, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
        list->ResourceBarrier(1, &b);
    }
    if (all) {
        copyRect(img, 0, 0, img.width, img.height);
    } else {
        for (int i = 0; i < n; ++i)
            copyRect(img, dirty[i].x, dirty[i].y, dirty[i].w, dirty[i].h);
    }
    const UINT bi = swap->GetCurrentBackBufferIndex();
    D3D12_RESOURCE_BARRIER pre[2] = {
        transition(tex, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE),
        transition(back[bi], D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET),
    };
    list->ResourceBarrier(2, pre);

    float p[12];
    p[8] = hdr.sdrWhite;   // [patched] 0.37.35.08
    p[9] = std::max(hdr.peak, hdr.sdrWhite);
    p[10] = p[11] = 0.0f;
    p[0] = static_cast<float>(dstW);
    p[1] = static_cast<float>(dstH);
    p[2] = static_cast<float>(img.width);
    p[3] = static_cast<float>(img.height);
    p[4] = static_cast<float>((fill >> 16) & 0xffu) / 255.0f;
    p[5] = static_cast<float>((fill >> 8) & 0xffu) / 255.0f;
    p[6] = static_cast<float>(fill & 0xffu) / 255.0f;
    p[7] = 1.0f;
    D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvHeap->GetCPUDescriptorHandleForHeapStart();
    rtv.ptr += static_cast<SIZE_T>(bi) * rtvStep;
    D3D12_VIEWPORT vp = { 0.0f, 0.0f, static_cast<float>(cw), static_cast<float>(ch), 0.0f, 1.0f };
    D3D12_RECT sc = { 0, 0, static_cast<LONG>(cw), static_cast<LONG>(ch) };
    list->SetGraphicsRootSignature(rootSig);
    list->SetDescriptorHeaps(1, &srvHeap);
    list->SetGraphicsRoot32BitConstants(0, 12, p, 0);
    list->SetGraphicsRootDescriptorTable(1, srvHeap->GetGPUDescriptorHandleForHeapStart());
    list->RSSetViewports(1, &vp);
    list->RSSetScissorRects(1, &sc);
    list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    list->DrawInstanced(3, 1, 0, 0);
    D3D12_RESOURCE_BARRIER post = transition(back[bi], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    list->ResourceBarrier(1, &post);
    hr = list->Close();
    if (FAILED(hr))
        return lostOr(hr);
    ID3D12CommandList* lists[] = { list };
    queue->ExecuteCommandLists(1, lists);
    texIsShaderResource = true;
    pending = true;
    hr = swap->Present(vsync() ? 1u : 0u, 0);   // 0.37.35.55.06: setVsync (requested by Forrest Cowcat)
    // wait for this frame: the upload buffer and the allocator are used again by the next present
    if (!waitIdle())
        return removed() ? Result::DeviceLost : Result::Failed;
    pending = false;
    refresh = FAILED(hr);
    if (hr == DXGI_STATUS_OCCLUDED || SUCCEEDED(hr))
        return Result::Ok;
    return lostOr(hr);
}

}  // namespace

bool start(bool allowSoftware, std::string& why)
{
    if (!d3d12Dll)
        d3d12Dll = LoadLibraryW(L"d3d12.dll");
    if (!dxgiDll)
        dxgiDll = LoadLibraryW(L"dxgi.dll");
    CreateDeviceFn create = d3d12Dll ? reinterpret_cast<CreateDeviceFn>(reinterpret_cast<void*>(GetProcAddress(d3d12Dll, "D3D12CreateDevice"))) : nullptr;
    SerializeRootSignatureFn serialize = d3d12Dll
        ? reinterpret_cast<SerializeRootSignatureFn>(reinterpret_cast<void*>(GetProcAddress(d3d12Dll, "D3D12SerializeRootSignature")))
        : nullptr;
    CreateFactory1Fn makeFactory = dxgiDll ? reinterpret_cast<CreateFactory1Fn>(reinterpret_cast<void*>(GetProcAddress(dxgiDll, "CreateDXGIFactory1"))) : nullptr;
    if (!create || !serialize) {
        why = "d3d12.dll not found (Direct3D 12 needs Windows 10 or later)";
        return false;
    }
    if (!makeFactory) {
        why = "dxgi.dll (CreateDXGIFactory1) not found";
        return false;
    }
    HRESULT hr = makeFactory(IID_PPV_ARGS(&factory));
    if (FAILED(hr)) {
        why = "no DXGI 1.4 factory (" + hex(hr) + ")";
        releaseAll();
        return false;
    }
    // the first hardware adapter with a Direct3D 12 driver (the order DXGI gives: the system's choice first);
    // a software one (WARP) only when allowed
    std::string adapterName, softwareName, lastWhy = "no adapter";
    bool software = false;
    for (UINT i = 0; !dev; ++i) {
        IDXGIAdapter1* a = nullptr;
        if (factory->EnumAdapters1(i, &a) == DXGI_ERROR_NOT_FOUND)
            break;
        DXGI_ADAPTER_DESC1 desc;
        std::memset(&desc, 0, sizeof desc);
        a->GetDesc1(&desc);
        const bool sw = (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0 || (desc.VendorId == 0x1414 && desc.DeviceId == 0x8c);
        if (sw && !allowSoftware) {
            softwareName = utf8(desc.Description);
            release(a);
            continue;
        }
        hr = create(a, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev));
        if (SUCCEEDED(hr)) {
            adapterName = utf8(desc.Description);
            software = sw;
        } else {
            lastWhy = utf8(desc.Description) + ": D3D12CreateDevice failed (" + hex(hr) + ")";
        }
        release(a);
    }
    if (!dev) {
        why = !softwareName.empty() && lastWhy == "no adapter"
            ? "only a software adapter (" + softwareName + "): the CPU path is better (COWKIT_X11_RHI_SOFTWARE=1 to use it anyway)"
            : "no Direct3D 12 device (" + lastWhy + ")";
        releaseAll();
        return false;
    }
    D3D12_COMMAND_QUEUE_DESC qd;
    std::memset(&qd, 0, sizeof qd);
    qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    hr = dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&queue));
    if (SUCCEEDED(hr))
        hr = dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
    if (SUCCEEDED(hr)) {
        fenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!fenceEvent)
            hr = HRESULT_FROM_WIN32(GetLastError());
    }
    if (FAILED(hr)) {
        why = "command queue / fence failed (" + hex(hr) + ")";
        releaseAll();
        return false;
    }
    // root signature: 8 constants (b0) and one SRV table (t0), pixel shader only
    D3D12_DESCRIPTOR_RANGE range;
    std::memset(&range, 0, sizeof range);
    range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    range.NumDescriptors = 1;
    range.BaseShaderRegister = 0;
    range.OffsetInDescriptorsFromTableStart = 0;
    D3D12_ROOT_PARAMETER params[2];
    std::memset(params, 0, sizeof params);
    params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    params[0].Constants.ShaderRegister = 0;
    params[0].Constants.Num32BitValues = 12;
    params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    params[1].DescriptorTable.NumDescriptorRanges = 1;
    params[1].DescriptorTable.pDescriptorRanges = &range;
    params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_ROOT_SIGNATURE_DESC rs;
    std::memset(&rs, 0, sizeof rs);
    rs.NumParameters = 2;
    rs.pParameters = params;
    rs.Flags = D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS | D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS |
               D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS;
    ID3DBlob* rsBlob = nullptr;
    ID3DBlob* rsErr = nullptr;
    hr = serialize(&rs, D3D_ROOT_SIGNATURE_VERSION_1, &rsBlob, &rsErr);
    if (SUCCEEDED(hr))
        hr = dev->CreateRootSignature(0, rsBlob->GetBufferPointer(), rsBlob->GetBufferSize(), IID_PPV_ARGS(&rootSig));
    release(rsBlob);
    release(rsErr);
    if (FAILED(hr)) {
        why = "root signature failed (" + hex(hr) + ")";
        releaseAll();
        return false;
    }
    ID3DBlob* vsCode = nullptr;
    ID3DBlob* psCode = nullptr;
    if (!compile("vsMain", "vs_5_0", &vsCode, why) || !compile("psMain", "ps_5_0", &psCode, why)) {
        release(vsCode);
        release(psCode);
        releaseAll();
        return false;
    }
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd;
    std::memset(&pd, 0, sizeof pd);
    pd.pRootSignature = rootSig;
    pd.VS.pShaderBytecode = vsCode->GetBufferPointer();
    pd.VS.BytecodeLength = vsCode->GetBufferSize();
    pd.PS.pShaderBytecode = psCode->GetBufferPointer();
    pd.PS.BytecodeLength = psCode->GetBufferSize();
    pd.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pd.SampleMask = UINT_MAX;
    pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    pd.RasterizerState.DepthClipEnable = TRUE;
    pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pd.NumRenderTargets = 1;
    pd.RTVFormats[0] = DXGI_FORMAT_B8G8R8A8_UNORM;
    pd.SampleDesc.Count = 1;
    hr = dev->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso));
    if (SUCCEEDED(hr)) {   // [patched] 0.37.35.08: HDR's; without it all else works
        std::string no;
        ID3DBlob* hdrCode = nullptr;
        if (compile("psHdr", "ps_5_0", &hdrCode, no)) {
            pd.PS.pShaderBytecode = hdrCode->GetBufferPointer();
            pd.PS.BytecodeLength = hdrCode->GetBufferSize();
            pd.RTVFormats[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
            dev->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&psoHdr));
        }
        release(hdrCode);
    }
    release(vsCode);
    release(psCode);
    if (FAILED(hr)) {
        why = "pipeline state failed (" + hex(hr) + ")";
        releaseAll();
        return false;
    }
    infoLine = "Direct3D 12 on " + adapterName + (software ? " (software)" : "");
    return true;
}

void stop()
{
    releaseAll();
    infoLine.clear();
}

const char* info() { return infoLine.c_str(); }

Presenter* createPresenter(void* hwnd, std::string& why)
{
    if (!IsWindow(static_cast<HWND>(hwnd))) { why = "invalid HWND"; return nullptr; }
    if (!dev) {
        why = "Direct3D 12 not started";
        return nullptr;
    }
    PresenterD3D12* p = new PresenterD3D12(static_cast<HWND>(hwnd));
    if (!p->init(why)) {
        delete p;
        return nullptr;
    }
    return p;
}

}  // namespace d3d12
}  // namespace win32rhi
