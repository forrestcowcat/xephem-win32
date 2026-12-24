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
// rhi_d3d11.cpp -- [patched] CowKit 0.37.18 (tier 3a-R2), requested by Forrest Cowcat.
// Win32RHI's Direct3D 11 backend, presenting only (R2): one device; per window a flip-model swap chain;
// the CPU image in a texture of its own size (only the changed rectangles uploaded); each present draws
// the whole client area with one triangle -- the image stretched by nearest neighbour (Texture2D.Load
// of the texel under each pixel's centre: X pixels stay sharp at any scale, as StretchDIBits with
// COLORONCOLOR does), the area beyond it in the fill colour.
// Everything Windows-side is looked up at run time (d3d11.dll, D3DCompile from d3dcompiler_47.dll): the
// program imports nothing new and still starts where there is no Direct3D 11; start() then says why.
// The two shaders are compiled at start from the source below (d3dcompiler_47.dll is part of Windows
// since 8.1, so of every Windows 10): no shader binaries in the tree, no build tool.
//
// [patched] CowKit 0.37.38, requested by Forrest Cowcat (2026-12-22 20:51, Consed's Win32 GUI: "HDR、MSAA 4x、FXAA";
// the rule of 07:56 "win32的hdr完全就是 系统支持hdr就编进hdr 不支持就不编" and 08:01 "如果 win7要跑 win10 也要跑 那就得先编进去了"):
// the Look (win32rhi.h).  Both parts are the last step only -- the picture is drawn on the CPU as before.
//   FXAA: the pixel shader smooths edges (the short form of FXAA: four diagonal neighbours find an edge and its
//         direction, four taps along it), except at pixels marked MarkSharp and the eight around them.
//   HDR:  compiled in with COWKIT_WIN32RHI_HDR=1 (the default; 0: no line of it, for a build that is only for
//         Windows XP / Vista / 7).  One exe for Windows 7 and 10 works: IDXGIOutput6 and IDXGISwapChain3 come from
//         QueryInterface, CreateDXGIFactory1 and the DisplayConfig functions are looked up by name, so nothing new
//         is imported and an older Windows just answers "no".  With the Look's hdr and a display whose HDR is on,
//         the flip-model swap chain is resized to DXGI_FORMAT_R16G16B16A16_FLOAT with the colour space scRGB
//         (DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709; 1.0 = 80 nits) and the shader writes linear light: neutral
//         colours at the display's SDR white, saturated ones up to Look::boost times that, never above the
//         display's peak; MarkUi pixels at SDR white.  Refused anywhere on the way: back to B8G8R8A8, hdrState()
//         says why.  HDR off (the Look's, or the display's): the swap chain and every pixel as in 0.37.37.
//
// [patched] CowKit 0.37.39.00 (the XEphem line 0.37.35.20 and the trunk 0.37.38.00 put together): this file is the XEphem line's (setHdr 0.37.35.08, drawing shapes
// 0.37.35.10) with the trunk's Look worked in.  The two do not share a pixel shader: psMain and psHdr are the XEphem
// line's, untouched; psLook is the Look's (it was psMain's body in 0.37.38).  Who wins: a presenter whose caller
// switched setHdr() on shows that way and leaves the Look alone; presentDrawn() never applies the Look (a drawing's
// top bytes are setHdr's marks, not the Look's).  COWKIT_WIN32RHI_HDR=0 leaves out both ways to HDR.
#include "rhi_d3d11.h"
#include "../frame.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi1_2.h>
#ifndef COWKIT_WIN32RHI_HDR
#define COWKIT_WIN32RHI_HDR 1
#endif
#if COWKIT_WIN32RHI_HDR
#include <dxgi1_6.h>   // IDXGISwapChain3 (dxgi1_4.h, the XEphem line's), IDXGIOutput6
#endif

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <cstring>
#include <cwchar>
#include <iterator>
#include <map>
#include <vector>

namespace win32rhi {
namespace d3d11 {

namespace {

template <class T> void release(T*& p)
{
    if (p) {
        p->Release();
        p = nullptr;
    }
}

// COWKIT_X11_RHI_TRACE=1 ([patched] 0.37.45.00, requested by Forrest Cowcat: was std::getenv, MSVC's C4996)
bool traceOn()
{
    char value[4] = "";
    return GetEnvironmentVariableA("COWKIT_X11_RHI_TRACE", value, sizeof value) > 0 && value[0] == '1';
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

// the image: drawn at (0, 0) scaled to dst, the rest of the client area in `fill`
const char kShaders[] =
    "cbuffer P : register(b0) { float4 dstImg; float4 fill; float4 hdr; float4 opt; };\n"   // dstImg: dst w, h, image w, h; opt: the Look's (0.37.38)
    "Texture2D<float4> img : register(t0);\n"
    "float4 vsMain(uint id : SV_VertexID) : SV_Position {\n"
    "    float2 p = float2((id << 1) & 2, id & 2);\n"                  // one triangle over the whole target
    "    return float4(p * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);\n"
    "}\n"
    "float4 psMain(float4 pos : SV_Position) : SV_Target {\n"
    "    if (pos.x >= dstImg.x || pos.y >= dstImg.y) return fill;\n"
    "    int2 t = int2(floor(pos.xy * dstImg.zw / dstImg.xy));\n"       // the texel under the pixel's centre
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
    "}\n"
    // [patched] CowKit 0.37.38 (in 0.37.39.00 a shader of its own): the Look -- FXAA, and HDR by the Look's marks.
    // opt: fxaa, marks looked at, hdr on; hdr: SDR white, colour cap (scRGB units)
    "SamplerState smp : register(s0);\n"
    "float luma(float3 c) { return dot(c, float3(0.299, 0.587, 0.114)); }\n"
    "float3 at(float2 uv) { return img.SampleLevel(smp, uv, 0.0).rgb; }\n"
    "int markAt(int2 t) {\n"
    "    t = clamp(t, int2(0, 0), int2(dstImg.zw) - 1);\n"
    "    return int(img.Load(int3(t, 0)).a * 255.0 + 0.5);\n"
    "}\n"
    "float3 smoothed(int2 t, float3 m) {\n"
    "    float2 px = 1.0 / dstImg.zw;\n"
    "    float2 uv = (float2(t) + 0.5) * px;\n"
    "    float lM = luma(m);\n"
    "    float lNW = luma(at(uv + float2(-1.0, -1.0) * px));\n"
    "    float lNE = luma(at(uv + float2(1.0, -1.0) * px));\n"
    "    float lSW = luma(at(uv + float2(-1.0, 1.0) * px));\n"
    "    float lSE = luma(at(uv + float2(1.0, 1.0) * px));\n"
    "    float lo = min(lM, min(min(lNW, lNE), min(lSW, lSE)));\n"
    "    float hi = max(lM, max(max(lNW, lNE), max(lSW, lSE)));\n"
    "    if (hi - lo < max(0.0625, hi * 0.166)) return m;\n"          // no edge here
    "    float2 dir = float2(-((lNW + lNE) - (lSW + lSE)), (lNW + lSW) - (lNE + lSE));\n"
    "    float reduce = max((lNW + lNE + lSW + lSE) * 0.03125, 0.0078125);\n"
    "    dir = clamp(dir / (min(abs(dir.x), abs(dir.y)) + reduce), -4.0, 4.0) * px;\n"
    "    float3 a = 0.5 * (at(uv + dir * (1.0 / 3.0 - 0.5)) + at(uv + dir * (2.0 / 3.0 - 0.5)));\n"
    "    float3 b = a * 0.5 + 0.25 * (at(uv - dir * 0.5) + at(uv + dir * 0.5));\n"
    "    float lB = luma(b);\n"
    "    if (lB < lo || lB > hi) return a;\n"
    "    return b;\n"
    "}\n"
    "float3 toLinear(float3 c) {\n"                                     // sRGB's curve
    "    float3 low = c / 12.92;\n"
    "    float3 high = pow(abs((c + 0.055) / 1.055), 2.4);\n"
    "    return lerp(low, high, step(0.04045, c));\n"
    "}\n"
    "float4 psLook(float4 pos : SV_Position) : SV_Target {\n"
    "    float3 c = fill.rgb;\n"
    "    int mark = 0;\n"
    "    if (pos.x < dstImg.x && pos.y < dstImg.y) {\n"
    "        int2 t = int2(floor(pos.xy * dstImg.zw / dstImg.xy));\n"   // the texel under the pixel's centre
    "        t = min(t, int2(dstImg.zw) - 1);\n"
    "        float4 m = img.Load(int3(t, 0));\n"
    "        c = m.rgb;\n"
    "        if (opt.y > 0.5) mark = int(m.a * 255.0 + 0.5);\n"
    "        if (opt.x > 0.5) {\n"
    "            int around = mark | markAt(t + int2(-1, -1)) | markAt(t + int2(0, -1)) | markAt(t + int2(1, -1))\n"
    "                | markAt(t + int2(-1, 0)) | markAt(t + int2(1, 0))\n"
    "                | markAt(t + int2(-1, 1)) | markAt(t + int2(0, 1)) | markAt(t + int2(1, 1));\n"
    "            if ((around & 2) == 0) c = smoothed(t, c);\n"
    "        }\n"
    "    }\n"
    "    if (opt.z > 0.5) {\n"                                         // scRGB: linear light, 1.0 = 80 nits
    "        float hi = max(c.r, max(c.g, c.b));\n"
    "        float lo = min(c.r, min(c.g, c.b));\n"
    "        float sat = hi > 0.0 ? (hi - lo) / hi : 0.0;\n"
    "        float scale = (mark & 1) != 0 ? hdr.x : lerp(hdr.x, hdr.y, sat);\n"
    "        c = toLinear(c) * scale;\n"
    "    }\n"
    "    return float4(c, 1.0);\n"
    "}\n"
    // [patched] 0.37.35.10: shapes.  size: the target's; pixels outside a vertex's clip (whole pixels) are
    // dropped by the shaders, so the clips need no state of their own
    "cbuffer S : register(b1) { float4 size; };\n"
    "Texture2D<float4> pic : register(t0);\n"
    "Texture2D<float> atlas : register(t1);\n"
    "struct V { float4 pos : SV_Position; float2 uv : TEXCOORD0; nointerpolation float4 col : COLOR0; nointerpolation float4 clip : TEXCOORD1; };\n"
    "V vsShape(float2 p : POSITION, float2 uv : TEXCOORD0, float4 col : COLOR0, int4 clip : CLIP) {\n"
    "    V o;\n"
    "    o.pos = float4(p.x * 2.0 / size.x - 1.0, 1.0 - p.y * 2.0 / size.y, 0.0, 1.0);\n"
    "    o.uv = uv;\n"
    "    o.col = col;\n"
    "    o.clip = float4(clip);\n"
    "    return o;\n"
    "}\n"
    "void cut(V i) {\n"
    "    if (i.pos.x < i.clip.x || i.pos.y < i.clip.y || i.pos.x >= i.clip.z || i.pos.y >= i.clip.w) discard;\n"
    "}\n"
    "float4 psShape(V i) : SV_Target {\n"
    "    cut(i);\n"
    "    float a = i.uv.x < 0.0 ? 1.0 : atlas.Load(int3(int2(floor(i.uv)), 0));\n"
    "    return float4(i.col.rgb * a, a);\n"
    "}\n"
    "float4 psPicture(V i) : SV_Target { cut(i); return float4(pic.Load(int3(int2(floor(i.uv)), 0)).rgb, 1.0); }\n"
    "float4 psSprite(V i) : SV_Target { cut(i); return pic.Load(int3(int2(floor(i.uv)), 0)); }\n";

struct Params {
    float dstImg[4];
    float fill[4];
    float hdr[4];   // [patched] 0.37.35.08
    float opt[4];   // [patched] CowKit 0.37.38: the Look
};

HMODULE d3d11Dll = nullptr, compilerDll = nullptr;
ID3D11Device* dev = nullptr;
ID3D11DeviceContext* ctx = nullptr;
IDXGIFactory2* factory = nullptr;
ID3D11VertexShader* vs = nullptr;
ID3D11PixelShader* ps = nullptr;
ID3D11PixelShader* psHdr = nullptr;   // [patched] 0.37.35.08
ID3D11PixelShader* psLook = nullptr;        // [patched] CowKit 0.37.38: the Look (without it and its sampler: no Look)
ID3D11SamplerState* sampler = nullptr;      //   FXAA's taps between texels
ID3D11Buffer* cbuf = nullptr;
std::string infoLine;

// [patched] 0.37.35.10: what drawing shapes takes; `can` when all of it is there
struct Drawer {
    bool can = false;
    int samples = 1;                       // the most
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader *shape = nullptr, *picture = nullptr, *sprite = nullptr;
    ID3D11InputLayout* layout = nullptr;
    ID3D11Buffer *size = nullptr, *vertices = nullptr;
    UINT room = 0;                         // vertices
    ID3D11BlendState *over = nullptr, *invert = nullptr, *lay = nullptr;   // shapes; GXxor; sprites
    ID3D11RasterizerState* raster = nullptr;
    ID3D11Texture2D* atlas = nullptr;
    ID3D11ShaderResourceView* atlasView = nullptr;
    unsigned epoch = 0;
    int added = 0;
    struct Kept { ID3D11ShaderResourceView* view; unsigned used; };
    std::map<uint64_t, Kept> pictures;
    unsigned turn = 0;

    bool start(ID3DBlob* vsCode);
    void stop();
    HRESULT takeAtlas(const Atlas&);
    HRESULT takeVertices(const Vertex*, int n);
    ID3D11ShaderResourceView* take(const Picture&);
    void sweep();
    HRESULT setSize(int w, int h);
} drawer;

void releaseAll()
{
    drawer.stop();
    release(cbuf);
    release(ps);
    release(psHdr);
    release(psLook);
    release(sampler);
    release(vs);
    release(factory);
    if (ctx)
        ctx->ClearState();
    release(ctx);
    release(dev);
    // the DLLs stay loaded (a later start() would load them again anyway)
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
    HRESULT hr = fn(kShaders, sizeof kShaders - 1, "win32rhi_d3d11", nullptr, nullptr, entry, target,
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

bool Drawer::start(ID3DBlob* vsCode)
{
    const D3D11_INPUT_ELEMENT_DESC in[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex, x), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex, u), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, offsetof(Vertex, rgba), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "CLIP", 0, DXGI_FORMAT_R16G16B16A16_SINT, 0, offsetof(Vertex, clip), D3D11_INPUT_PER_VERTEX_DATA, 0 } };
    if (FAILED(dev->CreateVertexShader(vsCode->GetBufferPointer(), vsCode->GetBufferSize(), nullptr, &vs)) ||
        FAILED(dev->CreateInputLayout(in, 4, vsCode->GetBufferPointer(), vsCode->GetBufferSize(), &layout)))
        return false;
    D3D11_BUFFER_DESC b;
    std::memset(&b, 0, sizeof b);
    b.ByteWidth = 16;
    b.Usage = D3D11_USAGE_DYNAMIC;
    b.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    b.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(dev->CreateBuffer(&b, nullptr, &size)))
        return false;
    // colours are multiplied by their coverage; the target's alpha (HDR's mark) stays, but goes where a sprite is
    D3D11_BLEND_DESC d;
    std::memset(&d, 0, sizeof d);
    D3D11_RENDER_TARGET_BLEND_DESC& t = d.RenderTarget[0];
    t.BlendEnable = TRUE;
    t.SrcBlend = D3D11_BLEND_ONE;
    t.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    t.BlendOp = t.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    t.SrcBlendAlpha = D3D11_BLEND_ZERO;
    t.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    t.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    HRESULT hr = dev->CreateBlendState(&d, &lay);
    t.DestBlendAlpha = D3D11_BLEND_ONE;
    if (SUCCEEDED(hr))
        hr = dev->CreateBlendState(&d, &over);
    t.SrcBlend = D3D11_BLEND_INV_DEST_COLOR;
    t.DestBlend = D3D11_BLEND_INV_SRC_COLOR;
    if (SUCCEEDED(hr))
        hr = dev->CreateBlendState(&d, &invert);
    D3D11_RASTERIZER_DESC r;
    std::memset(&r, 0, sizeof r);
    r.FillMode = D3D11_FILL_SOLID;
    r.CullMode = D3D11_CULL_NONE;
    r.DepthClipEnable = TRUE;
    r.MultisampleEnable = TRUE;
    if (SUCCEEDED(hr))
        hr = dev->CreateRasterizerState(&r, &raster);
    if (FAILED(hr))
        return false;
    for (UINT n = 2; n <= 8; n *= 2) {
        UINT q = 0;
        if (SUCCEEDED(dev->CheckMultisampleQualityLevels(DXGI_FORMAT_B8G8R8A8_UNORM, n, &q)) && q > 0)
            samples = static_cast<int>(n);
    }
    return true;
}

void Drawer::stop()
{
    for (auto& p : pictures)
        release(p.second.view);
    pictures.clear();
    release(atlasView);
    release(atlas);
    release(raster);
    release(invert);
    release(over);
    release(lay);
    release(vertices);
    release(size);
    release(layout);
    release(sprite);
    release(picture);
    release(shape);
    release(vs);
    room = 0;
    epoch = 0;
    added = 0;
    samples = 1;
    can = false;
}

HRESULT Drawer::takeAtlas(const Atlas& a)
{
    if (!a.texels)
        return S_OK;
    if (!atlas) {
        D3D11_TEXTURE2D_DESC t;
        std::memset(&t, 0, sizeof t);
        t.Width = static_cast<UINT>(a.w);
        t.Height = static_cast<UINT>(a.h);
        t.MipLevels = t.ArraySize = 1;
        t.Format = DXGI_FORMAT_R8_UNORM;
        t.SampleDesc.Count = 1;
        t.Usage = D3D11_USAGE_DEFAULT;
        t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        HRESULT hr = dev->CreateTexture2D(&t, nullptr, &atlas);
        if (SUCCEEDED(hr))
            hr = dev->CreateShaderResourceView(atlas, nullptr, &atlasView);
        if (FAILED(hr))
            return hr;
        epoch = a.epoch + 1;               // nothing of it is there
    }
    if (epoch != a.epoch) {
        epoch = a.epoch;
        added = 0;
    }
    for (; added < a.nAdded; ++added) {
        const Rect& r = a.added[added];
        D3D11_BOX box = { static_cast<UINT>(r.x), static_cast<UINT>(r.y), 0, static_cast<UINT>(r.x + r.w), static_cast<UINT>(r.y + r.h), 1 };
        ctx->UpdateSubresource(atlas, 0, &box, a.texels + static_cast<size_t>(r.y) * static_cast<size_t>(a.w) + static_cast<size_t>(r.x),
                               static_cast<UINT>(a.w), 0);
    }
    return S_OK;
}

HRESULT Drawer::takeVertices(const Vertex* v, int n)
{
    const UINT need = static_cast<UINT>(n);
    if (need > room) {
        release(vertices);
        room = 0;
        const UINT want = std::max(need + need / 4, 16384u);
        D3D11_BUFFER_DESC b;
        std::memset(&b, 0, sizeof b);
        b.ByteWidth = want * static_cast<UINT>(sizeof(Vertex));
        b.Usage = D3D11_USAGE_DYNAMIC;
        b.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        b.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        HRESULT hr = dev->CreateBuffer(&b, nullptr, &vertices);
        if (FAILED(hr))
            return hr;
        room = want;
    }
    D3D11_MAPPED_SUBRESOURCE m;
    HRESULT hr = ctx->Map(vertices, 0, D3D11_MAP_WRITE_DISCARD, 0, &m);
    if (FAILED(hr))
        return hr;
    std::memcpy(m.pData, v, static_cast<size_t>(n) * sizeof(Vertex));
    ctx->Unmap(vertices, 0);
    const UINT stride = sizeof(Vertex), offset = 0;
    ctx->IASetVertexBuffers(0, 1, &vertices, &stride, &offset);
    return S_OK;
}

ID3D11ShaderResourceView* Drawer::take(const Picture& p)
{
    const auto i = pictures.find(p.id);
    if (i != pictures.end()) {
        i->second.used = turn;
        return i->second.view;
    }
    D3D11_TEXTURE2D_DESC t;
    std::memset(&t, 0, sizeof t);
    t.Width = static_cast<UINT>(p.w);
    t.Height = static_cast<UINT>(p.h);
    t.MipLevels = t.ArraySize = 1;
    t.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    t.SampleDesc.Count = 1;
    t.Usage = D3D11_USAGE_IMMUTABLE;
    t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA s;
    std::memset(&s, 0, sizeof s);
    s.pSysMem = p.pixels;
    s.SysMemPitch = static_cast<UINT>(p.w) * 4u;
    ID3D11Texture2D* x = nullptr;
    ID3D11ShaderResourceView* v = nullptr;
    if (SUCCEEDED(dev->CreateTexture2D(&t, &s, &x)))
        dev->CreateShaderResourceView(x, nullptr, &v);
    release(x);
    if (v)
        pictures[p.id] = Kept{ v, turn };
    return v;
}

// after a present: pictures not used for a while go
void Drawer::sweep()
{
    ++turn;
    for (auto i = pictures.begin(); i != pictures.end();)
        if (turn - i->second.used > 30) {
            release(i->second.view);
            i = pictures.erase(i);
        } else
            ++i;
}

HRESULT Drawer::setSize(int w, int h)
{
    D3D11_MAPPED_SUBRESOURCE m;
    HRESULT hr = ctx->Map(size, 0, D3D11_MAP_WRITE_DISCARD, 0, &m);
    if (FAILED(hr))
        return hr;
    const float s[4] = { static_cast<float>(w), static_cast<float>(h), 0.0f, 0.0f };
    std::memcpy(m.pData, s, sizeof s);
    ctx->Unmap(size, 0);
    D3D11_VIEWPORT vp = { 0.0f, 0.0f, s[0], s[1], 0.0f, 1.0f };
    ctx->RSSetViewports(1, &vp);
    return S_OK;
}

// ---- [patched] CowKit 0.37.38, requested by Forrest Cowcat: HDR ----
#if COWKIT_WIN32RHI_HDR
// Windows' display-configuration records (wingdi.h), written out with their own names: a build with _WIN32_WINNT
// below Windows 7 (an exe for Windows XP and up; cowkit_x11's libX11 files are built with 0x0501) does not get them
// from the header, and one exe for an old and a new Windows is the point.  Only the members read here have names.
struct DcLuid { DWORD low; LONG high; };
struct DcPathInfo {                 // DISPLAYCONFIG_PATH_INFO, 72 bytes
    DcLuid sourceAdapter;           //   sourceInfo.adapterId
    UINT32 sourceId;                //   sourceInfo.id
    UINT32 sourceRest[2];
    DcLuid targetAdapter;           //   targetInfo.adapterId
    UINT32 targetId;                //   targetInfo.id
    UINT32 targetRest[9];
    UINT32 flags;
};
struct DcModeInfo { UINT64 rest[8]; };   // DISPLAYCONFIG_MODE_INFO, 64 bytes (not read)
struct DcHeader {                   // DISPLAYCONFIG_DEVICE_INFO_HEADER, 20 bytes
    UINT32 type;
    UINT32 size;
    DcLuid adapter;
    UINT32 id;
};
struct DcSourceName {               // DISPLAYCONFIG_SOURCE_DEVICE_NAME (type 1)
    DcHeader header;
    WCHAR gdiName[32];
};
struct DcWhiteLevel {               // DISPLAYCONFIG_SDR_WHITE_LEVEL (type 11, Windows 10 1709)
    DcHeader header;
    ULONG level;                    //   1000 is 80 nits
};
static_assert(sizeof(DcPathInfo) == 72 && sizeof(DcModeInfo) == 64 && sizeof(DcHeader) == 20 && sizeof(DcSourceName) == 84 &&
              sizeof(DcWhiteLevel) == 24, "Windows' display-configuration records");

// The SDR white of the display `mon`, nits: Windows' "SDR content brightness".  0: Windows does not say.  The three
// functions are looked up by name (Windows 7 on).
float sdrWhiteOf(HMONITOR mon)
{
    HMODULE user = GetModuleHandleW(L"user32.dll");
    typedef LONG (WINAPI *SizesFn)(UINT32, UINT32*, UINT32*);
    typedef LONG (WINAPI *QueryFn)(UINT32, UINT32*, DcPathInfo*, UINT32*, DcModeInfo*, void*);
    typedef LONG (WINAPI *InfoFn)(DcHeader*);
    SizesFn getSizes = user ? reinterpret_cast<SizesFn>(reinterpret_cast<void*>(GetProcAddress(user, "GetDisplayConfigBufferSizes"))) : nullptr;
    QueryFn queryConfig = user ? reinterpret_cast<QueryFn>(reinterpret_cast<void*>(GetProcAddress(user, "QueryDisplayConfig"))) : nullptr;
    InfoFn getInfo = user ? reinterpret_cast<InfoFn>(reinterpret_cast<void*>(GetProcAddress(user, "DisplayConfigGetDeviceInfo"))) : nullptr;
    MONITORINFOEXW mi;
    std::memset(&mi, 0, sizeof mi);
    mi.cbSize = static_cast<DWORD>(sizeof mi);
    if (!getSizes || !queryConfig || !getInfo || !GetMonitorInfoW(mon, &mi))
        return 0.0f;
    const UINT32 onlyActivePaths = 2;   // QDC_ONLY_ACTIVE_PATHS
    UINT32 nPaths = 0, nModes = 0;
    if (getSizes(onlyActivePaths, &nPaths, &nModes) != ERROR_SUCCESS || nPaths == 0)
        return 0.0f;
    std::vector<DcPathInfo> paths(nPaths);
    std::vector<DcModeInfo> modes(nModes ? nModes : 1);
    if (queryConfig(onlyActivePaths, &nPaths, paths.data(), &nModes, modes.data(), nullptr) != ERROR_SUCCESS)
        return 0.0f;
    for (UINT32 i = 0; i < nPaths && i < paths.size(); ++i) {
        DcSourceName name;
        std::memset(&name, 0, sizeof name);
        name.header.type = 1;   // DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME
        name.header.size = static_cast<UINT32>(sizeof name);
        name.header.adapter = paths[i].sourceAdapter;
        name.header.id = paths[i].sourceId;
        if (getInfo(&name.header) != ERROR_SUCCESS || std::wcscmp(name.gdiName, mi.szDevice) != 0)
            continue;
        DcWhiteLevel white;
        std::memset(&white, 0, sizeof white);
        white.header.type = 11;   // DISPLAYCONFIG_DEVICE_INFO_GET_SDR_WHITE_LEVEL
        white.header.size = static_cast<UINT32>(sizeof white);
        white.header.adapter = paths[i].targetAdapter;
        white.header.id = paths[i].targetId;
        if (getInfo(&white.header) == ERROR_SUCCESS && white.level > 0)
            return static_cast<float>(white.level) * 80.0f / 1000.0f;
        return 0.0f;
    }
    return 0.0f;
}

// Has the display the window is on HDR on, and how bright is it?  A new DXGI factory each time: a factory keeps the
// outputs as they were when it was made.
void askDisplay(HWND hwnd, HdrState& st)
{
    st = HdrState();
    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    HMODULE dxgi = GetModuleHandleW(L"dxgi.dll");   // loaded: Direct3D 11 runs
    typedef HRESULT (WINAPI *CreateFn)(REFIID, void**);
    CreateFn create = dxgi ? reinterpret_cast<CreateFn>(reinterpret_cast<void*>(GetProcAddress(dxgi, "CreateDXGIFactory1"))) : nullptr;
    IDXGIFactory1* f = nullptr;
    if (!create || FAILED(create(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&f))) || !f) {
        st.why = "DXGI could not be asked about the display";
        return;
    }
    bool found = false, canSay = false;
    for (UINT a = 0; !found; ++a) {
        IDXGIAdapter1* adapter = nullptr;
        if (FAILED(f->EnumAdapters1(a, &adapter)) || !adapter)
            break;
        for (UINT o = 0; !found; ++o) {
            IDXGIOutput* out = nullptr;
            if (FAILED(adapter->EnumOutputs(o, &out)) || !out)
                break;
            DXGI_OUTPUT_DESC d;
            if (SUCCEEDED(out->GetDesc(&d)) && d.Monitor == mon) {
                found = true;
                IDXGIOutput6* out6 = nullptr;
                if (SUCCEEDED(out->QueryInterface(__uuidof(IDXGIOutput6), reinterpret_cast<void**>(&out6))) && out6) {
                    DXGI_OUTPUT_DESC1 d1;
                    if (SUCCEEDED(out6->GetDesc1(&d1))) {
                        canSay = true;
                        st.on = d1.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020;
                        st.peak = d1.MaxLuminance;
                    }
                    release(out6);
                }
            }
            release(out);
        }
        release(adapter);
    }
    release(f);
    if (!found)
        st.why = "the window's display is not among DXGI's outputs";
    else if (!canSay)
        st.why = "this Windows cannot say whether a display has HDR on (Windows 10 1803 or later can)";
    else if (!st.on)
        st.why = "the display's HDR is off (Windows: Settings > System > Display > Use HDR)";
    if (st.on) {
        st.white = sdrWhiteOf(mon);
        if (st.white <= 0.0f)
            st.white = 200.0f;   // Windows does not say: its usual value
        st.peak = std::max(st.peak, st.white);
    }
}
#endif   // COWKIT_WIN32RHI_HDR

// half float -> float (lastFrame of an scRGB target)
float fromHalf(uint16_t h)
{
    const uint32_t sign = (h & 0x8000u) << 16;
    uint32_t e = (h >> 10) & 0x1fu, m = h & 0x3ffu, bits;
    if (e == 0) {
        if (m == 0) {
            bits = sign;
        } else {
            int shift = 0;
            while (!(m & 0x400u)) {
                m <<= 1;
                ++shift;
            }
            bits = sign | (static_cast<uint32_t>(113 - shift) << 23) | ((m & 0x3ffu) << 13);
        }
    } else if (e == 31) {
        bits = sign | 0x7f800000u | (m << 13);
    } else {
        bits = sign | ((e + 112) << 23) | (m << 13);
    }
    float f;
    std::memcpy(&f, &bits, sizeof f);
    return f;
}

class PresenterD3D11 : public Presenter {
public:
    explicit PresenterD3D11(HWND h) : hwnd(h) {}
    ~PresenterD3D11() override
    {
        for (auto& c : cards)
            c.second.clear();
        release(texRtv);
        release(srv);
        release(tex);
        release(rtv);
        release(swap);
        if (ctx) ctx->Flush(); // retire deferred DXGI references before HWND reuse
    }
    bool init(std::string& why);
    Result present(const Image& img, int dstW, int dstH, const Rect* dirty, int n, uint32_t fill) override;
    bool setHdr(const Hdr& h) override;   // [patched] 0.37.35.08
    // [patched] 0.37.35.10
    bool canDraw() const override { return drawer.can; }
    int maxSamples() const override { return drawer.samples; }
    Result presentDrawn(const Image& img, int dstW, int dstH, const Rect* dirty, int n, uint32_t fill, const Drawn& d) override
    {
        return drawer.can ? show(img, dstW, dstH, dirty, n, fill, &d) : Result::Failed;
    }
    // [patched] CowKit 0.37.38, requested by Forrest Cowcat
    HdrState hdrState() const override { return state; }
    bool refreshHdr() override;
    bool lastFrame(std::vector<float>& rgba, int& w, int& h) const override
    {
        if (kept.empty())
            return false;
        rgba = kept;
        w = keptW;
        h = keptH;
        return true;
    }
private:
    Result show(const Image& img, int dstW, int dstH, const Rect* dirty, int n, uint32_t fill, const Drawn* drawn);
    HRESULT lay(const Drawn&);             // the drawings and sprites into tex
    // a drawing on the card: the samples it is drawn with, and the finished picture
    struct Card {
        int w = 0, h = 0, samples = 0;
        bool ready = false, bright = false, used = false;
        ID3D11Texture2D *many = nullptr, *one = nullptr;
        ID3D11RenderTargetView* target = nullptr;
        void clear()
        {
            release(target);
            release(many);
            release(one);
            w = h = samples = 0;
            ready = false;
        }
    };
    HRESULT draw(Card&, const Drawing&, int samples);
    std::map<const void*, Card> cards;
    ID3D11RenderTargetView* texRtv = nullptr;
    Hdr hdr;
    DXGI_FORMAT format = DXGI_FORMAT_B8G8R8A8_UNORM;
    // [patched] CowKit 0.37.38, requested by Forrest Cowcat: the Look's HDR
    bool flip = false;          // a flip-model swap chain (only that one can be scRGB)
    bool asked = false;         // the display was asked for the Look below
    bool refused = false;       // the swap chain did not take scRGB: not tried again until the Look changes
    Look askedFor;
    HdrState state;
    std::vector<float> kept;
    int keptW = 0, keptH = 0;
    void ask();
    bool setChainFormat(bool wantFloat, UINT cw, UINT ch, HRESULT& hr);
    void keep(ID3D11Texture2D* back);
    HWND hwnd;
    IDXGISwapChain1* swap = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11Texture2D* tex = nullptr;
    ID3D11ShaderResourceView* srv = nullptr;
    bool refresh = true;
    UINT bufW = 0, bufH = 0;
    int texW = 0, texH = 0;

    Result lostOr(HRESULT hr) const
    {
        if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET || hr == DXGI_ERROR_DEVICE_HUNG ||
            (dev && FAILED(dev->GetDeviceRemovedReason())))
            return Result::DeviceLost;
        return Result::Failed;
    }
    void upload(const Image& img, int x, int y, int w, int h)
    {
        if (!detail::clip(img, x, y, w, h))
            return;
        D3D11_BOX box = { static_cast<UINT>(x), static_cast<UINT>(y), 0, static_cast<UINT>(x + w), static_cast<UINT>(y + h), 1 };
        ctx->UpdateSubresource(tex, 0, &box, img.pixels + static_cast<size_t>(y) * static_cast<size_t>(img.stride) + static_cast<size_t>(x),
                               static_cast<UINT>(img.stride) * 4u, 0);
    }
};

bool PresenterD3D11::init(std::string& why)
{
    DXGI_SWAP_CHAIN_DESC1 d;
    std::memset(&d, 0, sizeof d);
    d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    d.SampleDesc.Count = 1;
    d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    d.BufferCount = 2;
    d.Scaling = DXGI_SCALING_STRETCH;
    d.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    // flip model (Windows 10: FLIP_DISCARD; 8 / 8.1: FLIP_SEQUENTIAL), else the old blit model
    const DXGI_SWAP_EFFECT effects[] = { DXGI_SWAP_EFFECT_FLIP_DISCARD, DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL, DXGI_SWAP_EFFECT_DISCARD };
    HRESULT hr = E_FAIL;
    for (DXGI_SWAP_EFFECT e : effects) {
        d.SwapEffect = e;
        d.BufferCount = e == DXGI_SWAP_EFFECT_DISCARD ? 1u : 2u;
        hr = factory->CreateSwapChainForHwnd(dev, hwnd, &d, nullptr, nullptr, &swap);
        if (SUCCEEDED(hr)) {
            flip = e != DXGI_SWAP_EFFECT_DISCARD;   // [patched] CowKit 0.37.38
            break;
        }
    }
    if (FAILED(hr)) {
        why = "CreateSwapChainForHwnd failed (" + hex(hr) + ")";
        return false;
    }
    factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
    DXGI_SWAP_CHAIN_DESC1 got;
    if (SUCCEEDED(swap->GetDesc1(&got))) {
        bufW = got.Width;
        bufH = got.Height;
    }
    return true;
}

// [patched] 0.37.35.08: the swap chain's buffers in half floats, linear, 1.0 = 80 nits; or as they were
bool PresenterD3D11::setHdr(const Hdr& h)
{
#if !COWKIT_WIN32RHI_HDR   // [patched] CowKit 0.37.39.00 (the XEphem line 0.37.35.20 and the trunk 0.37.38.00 put together): the build without HDR
    return !h.on;
#else
    if (h.on == hdr.on) {
        hdr = h;
        return true;
    }
    if (h.on && !psHdr)
        return false;
    IDXGISwapChain3* s3 = nullptr;
    if (FAILED(swap->QueryInterface(IID_PPV_ARGS(&s3))))
        return !h.on;
    const DXGI_FORMAT f = h.on ? DXGI_FORMAT_R16G16B16A16_FLOAT : DXGI_FORMAT_B8G8R8A8_UNORM;
    const DXGI_COLOR_SPACE_TYPE cs = h.on ? DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709 : DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709;
    ctx->OMSetRenderTargets(0, nullptr, nullptr);
    release(rtv);
    refresh = true;
    bool ok = SUCCEEDED(swap->ResizeBuffers(0, bufW, bufH, f, 0)) && SUCCEEDED(s3->SetColorSpace1(cs));
    if (ok) {
        hdr = h;
        format = f;
    } else
        swap->ResizeBuffers(0, bufW, bufH, format, 0);   // as before
    release(s3);
    return ok;
#endif
}

// [patched] 0.37.35.10: a drawing's triangles, then its samples to one a pixel
HRESULT PresenterD3D11::draw(Card& c, const Drawing& d, int samples)
{
    HRESULT hr = S_OK;
    if (c.w != d.w || c.h != d.h || c.samples != samples) {
        c.clear();
        D3D11_TEXTURE2D_DESC t;
        std::memset(&t, 0, sizeof t);
        t.Width = static_cast<UINT>(d.w);
        t.Height = static_cast<UINT>(d.h);
        t.MipLevels = t.ArraySize = 1;
        t.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        t.SampleDesc.Count = 1;
        t.Usage = D3D11_USAGE_DEFAULT;
        t.BindFlags = D3D11_BIND_RENDER_TARGET;
        hr = dev->CreateTexture2D(&t, nullptr, &c.one);
        t.SampleDesc.Count = static_cast<UINT>(samples);
        if (SUCCEEDED(hr) && samples > 1)
            hr = dev->CreateTexture2D(&t, nullptr, &c.many);
        if (SUCCEEDED(hr))
            hr = dev->CreateRenderTargetView(c.many ? c.many : c.one, nullptr, &c.target);
        if (FAILED(hr)) {
            c.clear();
            return hr;
        }
        c.w = d.w;
        c.h = d.h;
        c.samples = samples;
    }
    c.ready = false;
    const float black[4] = { 0.0f, 0.0f, 0.0f, d.bright ? 1.0f : 0.0f };
    ctx->OMSetRenderTargets(1, &c.target, nullptr);
    ctx->ClearRenderTargetView(c.target, black);
    if (d.nVertices > 0) {
        hr = drawer.setSize(d.w, d.h);
        if (SUCCEEDED(hr))
            hr = drawer.takeVertices(d.vertices, d.nVertices);
        if (FAILED(hr))
            return hr;
        for (int i = 0; i < d.nBatches; ++i) {
            const Batch& b = d.batches[i];
            ID3D11ShaderResourceView* v = nullptr;
            if (b.picture >= 0) {
                v = drawer.take(d.pictures[b.picture]);
                if (!v)
                    return E_OUTOFMEMORY;
                ctx->PSSetShaderResources(0, 1, &v);
            }
            ctx->PSSetShader(v ? drawer.picture : drawer.shape, nullptr, 0);
            ctx->OMSetBlendState(b.invert ? drawer.invert : drawer.over, nullptr, 0xffffffffu);
            ctx->Draw(static_cast<UINT>(b.count), static_cast<UINT>(b.first));
        }
    }
    if (c.many)
        ctx->ResolveSubresource(c.one, 0, c.many, 0, DXGI_FORMAT_B8G8R8A8_UNORM);
    c.ready = true;
    c.bright = d.bright;
    return S_OK;
}

HRESULT PresenterD3D11::lay(const Drawn& d)
{
    HRESULT hr = S_OK;
    if (!texRtv && FAILED(hr = dev->CreateRenderTargetView(tex, nullptr, &texRtv)))
        return hr;
    ID3D11ShaderResourceView* none[2] = { nullptr, nullptr };
    ctx->PSSetShaderResources(0, 2, none);
    if (FAILED(hr = drawer.takeAtlas(d.atlas)))
        return hr;
    ctx->IASetInputLayout(drawer.layout);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->VSSetShader(drawer.vs, nullptr, 0);
    ctx->VSSetConstantBuffers(1, 1, &drawer.size);
    ctx->RSSetState(drawer.raster);
    if (drawer.atlasView)
        ctx->PSSetShaderResources(1, 1, &drawer.atlasView);
    int samples = 1;
    while (samples * 2 <= std::min(d.samples, drawer.samples))
        samples *= 2;
    for (auto& c : cards)
        c.second.used = false;
    for (int i = 0; SUCCEEDED(hr) && i < d.nDrawings; ++i) {
        const Drawing& g = d.drawings[i];
        Card& c = cards[g.key];
        c.used = true;
        if (g.w <= 0 || g.h <= 0)
            continue;
        if (g.fresh || !c.ready || c.w != g.w || c.h != g.h || c.samples != samples || c.bright != g.bright)
            hr = draw(c, g, samples);
        if (FAILED(hr))
            break;
        ctx->OMSetRenderTargets(0, nullptr, nullptr);
        const int x0 = std::max(0, g.at.x), y0 = std::max(0, g.at.y);
        const int x1 = std::min(texW, g.at.x + std::min(g.at.w, g.w)), y1 = std::min(texH, g.at.y + std::min(g.at.h, g.h));
        if (x1 <= x0 || y1 <= y0)
            continue;
        D3D11_BOX box = { static_cast<UINT>(x0 - g.at.x), static_cast<UINT>(y0 - g.at.y), 0,
                          static_cast<UINT>(x1 - g.at.x), static_cast<UINT>(y1 - g.at.y), 1 };
        ctx->CopySubresourceRegion(tex, 0, static_cast<UINT>(x0), static_cast<UINT>(y0), 0, c.one, 0, &box);
    }
    for (auto i = cards.begin(); i != cards.end();)
        if (!i->second.used) {
            i->second.clear();
            i = cards.erase(i);
        } else
            ++i;
    if (SUCCEEDED(hr) && d.nSprites > 0) {
        std::vector<Vertex> v;
        for (int i = 0; i < d.nSprites; ++i) {
            const Sprite& s = d.sprites[i];
            static const int corner[6][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 0 }, { 1, 1 }, { 0, 1 } };
            for (const auto& c : corner) {
                Vertex k;
                std::memset(&k, 0, sizeof k);
                k.u = static_cast<float>(c[0] * s.picture.w);
                k.v = static_cast<float>(c[1] * s.picture.h);
                k.x = static_cast<float>(s.x) + k.u;
                k.y = static_cast<float>(s.y) + k.v;
                k.clip[0] = static_cast<int16_t>(s.clip.x);
                k.clip[1] = static_cast<int16_t>(s.clip.y);
                k.clip[2] = static_cast<int16_t>(s.clip.x + s.clip.w);
                k.clip[3] = static_cast<int16_t>(s.clip.y + s.clip.h);
                v.push_back(k);
            }
        }
        ctx->OMSetRenderTargets(1, &texRtv, nullptr);
        ctx->OMSetBlendState(drawer.lay, nullptr, 0xffffffffu);
        ctx->PSSetShader(drawer.sprite, nullptr, 0);
        hr = drawer.setSize(texW, texH);
        if (SUCCEEDED(hr))
            hr = drawer.takeVertices(v.data(), static_cast<int>(v.size()));
        for (int i = 0; SUCCEEDED(hr) && i < d.nSprites; ++i) {
            ID3D11ShaderResourceView* p = drawer.take(d.sprites[i].picture);
            if (!p)
                hr = E_OUTOFMEMORY;
            else {
                ctx->PSSetShaderResources(0, 1, &p);
                ctx->Draw(6, static_cast<UINT>(6 * i));
            }
        }
    }
    ctx->OMSetRenderTargets(0, nullptr, nullptr);
    ctx->OMSetBlendState(nullptr, nullptr, 0xffffffffu);
    ctx->RSSetState(nullptr);
    ctx->PSSetShaderResources(0, 2, none);
    drawer.sweep();
    return hr;
}

// ---- [patched] CowKit 0.37.38, requested by Forrest Cowcat: HDR ----
// what the Look and the window's display say now -> state (on: the picture is to go out as scRGB)
void PresenterD3D11::ask()
{
    const Look& l = look();
    asked = true;
    askedFor = l;
    state = HdrState();
    if (!l.hdr) {
        state.why = "HDR is not asked for";
        return;
    }
#if COWKIT_WIN32RHI_HDR
    if (!flip) {
        state.why = "HDR needs a flip-model swap chain (Windows 10)";
        return;
    }
    if (refused) {
        state.why = "the swap chain does not take scRGB";
        return;
    }
    if (!psLook) {
        state.why = "the Look's shader is not there";
        return;
    }
    if (l.testWhite > 0.0f) {
        state.on = true;
        state.white = l.testWhite;
        state.peak = std::max(l.testPeak, l.testWhite);
        return;
    }
    askDisplay(hwnd, state);
#else
    state.why = "HDR is not in this build";
#endif
}

bool PresenterD3D11::refreshHdr()
{
    const HdrState before = state;
    const bool was = asked;
    ask();
    return !was || before.on != state.on || before.white != state.white || before.peak != state.peak;
}

// the swap chain's buffers as scRGB floats, or back as B8G8R8A8 (rtv is gone afterwards)
bool PresenterD3D11::setChainFormat(bool wantFloat, UINT cw, UINT ch, HRESULT& hr)
{
    hr = S_OK;
#if COWKIT_WIN32RHI_HDR
    release(rtv);
    ctx->OMSetRenderTargets(0, nullptr, nullptr);
    ctx->Flush();
    hr = swap->ResizeBuffers(0, cw, ch, wantFloat ? DXGI_FORMAT_R16G16B16A16_FLOAT : DXGI_FORMAT_B8G8R8A8_UNORM, 0);
    if (FAILED(hr))
        return false;
    bufW = cw;
    bufH = ch;
    // with the Look's test values nobody looks at the screen: the float buffers are enough (Wine has them, but no
    // colour spaces), so a refused colour space does not stop the test
    const bool pretend = look().testWhite > 0.0f;
    IDXGISwapChain3* swap3 = nullptr;
    if (SUCCEEDED(swap->QueryInterface(__uuidof(IDXGISwapChain3), reinterpret_cast<void**>(&swap3))) && swap3) {
        const DXGI_COLOR_SPACE_TYPE space = wantFloat ? DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709 : DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709;
        UINT support = 0;
        HRESULT hrSpace = swap3->CheckColorSpaceSupport(space, &support);
        if (SUCCEEDED(hrSpace) && !(support & DXGI_SWAP_CHAIN_COLOR_SPACE_SUPPORT_FLAG_PRESENT))
            hrSpace = E_FAIL;
        if (SUCCEEDED(hrSpace))
            hrSpace = swap3->SetColorSpace1(space);
        release(swap3);
        if (FAILED(hrSpace) && wantFloat && !pretend) {
            hr = hrSpace;
            return false;
        }
    } else if (wantFloat && !pretend) {
        hr = E_NOINTERFACE;   // no IDXGISwapChain3: before Windows 10
        return false;
    }
    format = wantFloat ? DXGI_FORMAT_R16G16B16A16_FLOAT : DXGI_FORMAT_B8G8R8A8_UNORM;
    refresh = true;
    return true;
#else
    (void)wantFloat;
    (void)cw;
    (void)ch;
    return false;
#endif
}

// Look::keepFrame: what was drawn, before it is presented
void PresenterD3D11::keep(ID3D11Texture2D* back)
{
    kept.clear();
    D3D11_TEXTURE2D_DESC t;
    back->GetDesc(&t);
    t.Usage = D3D11_USAGE_STAGING;
    t.BindFlags = 0;
    t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    t.MiscFlags = 0;
    ID3D11Texture2D* copy = nullptr;
    if (FAILED(dev->CreateTexture2D(&t, nullptr, &copy)) || !copy)
        return;
    ctx->CopyResource(copy, back);
    D3D11_MAPPED_SUBRESOURCE m;
    if (SUCCEEDED(ctx->Map(copy, 0, D3D11_MAP_READ, 0, &m))) {
        keptW = static_cast<int>(t.Width);
        keptH = static_cast<int>(t.Height);
        kept.resize(static_cast<size_t>(keptW) * static_cast<size_t>(keptH) * 4u);
        for (int y = 0; y < keptH; ++y) {
            const unsigned char* row = static_cast<const unsigned char*>(m.pData) + static_cast<size_t>(y) * m.RowPitch;
            float* out = &kept[static_cast<size_t>(y) * static_cast<size_t>(keptW) * 4u];
            for (int x = 0; x < keptW; ++x, out += 4) {
                if (t.Format == DXGI_FORMAT_R16G16B16A16_FLOAT) {
                    uint16_t v[4];
                    std::memcpy(v, row + static_cast<size_t>(x) * 8u, sizeof v);
                    for (int k = 0; k < 4; ++k)
                        out[k] = fromHalf(v[k]);
                } else {   // B8G8R8A8
                    const unsigned char* p = row + static_cast<size_t>(x) * 4u;
                    out[0] = p[2] / 255.0f;
                    out[1] = p[1] / 255.0f;
                    out[2] = p[0] / 255.0f;
                    out[3] = p[3] / 255.0f;
                }
            }
        }
        ctx->Unmap(copy, 0);
    }
    release(copy);
}

Result PresenterD3D11::present(const Image& img, int dstW, int dstH, const Rect* dirty, int n, uint32_t fill)
{
    return show(img, dstW, dstH, dirty, n, fill, nullptr);
}

Result PresenterD3D11::show(const Image& img, int dstW, int dstH, const Rect* dirty, int n, uint32_t fill, const Drawn* drawn)
{
    RECT c;
    if (!GetClientRect(hwnd, &c))
        return Result::Failed;
    const UINT cw = static_cast<UINT>(std::max<LONG>(0, c.right - c.left)), ch = static_cast<UINT>(std::max<LONG>(0, c.bottom - c.top));
    if (cw == 0 || ch == 0 || (!img.pixels && !drawn) || img.width <= 0 || img.height <= 0) {
        refresh = true;
        return Result::Ok;
    }
    if (!detail::valid(img, dstW, dstH, dirty, n)) return Result::Failed;
    bool full = refresh || cw != bufW || ch != bufH;
    refresh = true; // only a completed frame establishes a new dirty-rect baseline
    HRESULT hr;
    // [patched] CowKit 0.37.38, requested by Forrest Cowcat: the Look.  The display is asked at the first present and
    // when the Look changed (later: refreshHdr()); the buffers follow what came out.
    // [patched] CowKit 0.37.39.00 (the XEphem line 0.37.35.20 and the trunk 0.37.38.00 put together): not while the caller's own setHdr() is on, and
    // not for presentDrawn().
    const Look l = look();
    if (!asked || l.hdr != askedFor.hdr || l.testWhite != askedFor.testWhite || l.testPeak != askedFor.testPeak) {
        if (l.hdr != askedFor.hdr)
            refused = false;
        ask();
    }
    const bool lookWanted = !hdr.on && !drawn && state.on;
    if (!hdr.on && lookWanted != (format == DXGI_FORMAT_R16G16B16A16_FLOAT)) {
        if (!setChainFormat(lookWanted, cw, ch, hr)) {
            if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET)
                return lostOr(hr);
            // scRGB refused: as before, and not tried again for this Look
            const std::string code = hex(hr);
            refused = true;
            HRESULT hrBack;
            if (!setChainFormat(false, cw, ch, hrBack) && FAILED(hrBack))
                return lostOr(hrBack);
            format = DXGI_FORMAT_B8G8R8A8_UNORM;
            state = HdrState();
            state.why = "the swap chain does not take scRGB (" + code + ")";
        }
        full = true;
    }
    const bool lookHdr = lookWanted && state.on && format == DXGI_FORMAT_R16G16B16A16_FLOAT;
    const bool lookOn = psLook && sampler && !hdr.on && !drawn && (l.fxaa || lookHdr);
    if (cw != bufW || ch != bufH || !rtv) {
        release(rtv);
        if (cw != bufW || ch != bufH) {
            ctx->OMSetRenderTargets(0, nullptr, nullptr);
            hr = swap->ResizeBuffers(0, cw, ch, DXGI_FORMAT_UNKNOWN, 0);
            if (FAILED(hr))
                return lostOr(hr);
            bufW = cw;
            bufH = ch;
        }
        ID3D11Texture2D* back = nullptr;
        hr = swap->GetBuffer(0, IID_PPV_ARGS(&back));
        if (FAILED(hr))
            return lostOr(hr);
        hr = dev->CreateRenderTargetView(back, nullptr, &rtv);
        release(back);
        if (FAILED(hr))
            return lostOr(hr);
    }
    bool all = full || n < 0;
    if (!tex || !srv || texW != img.width || texH != img.height) {
        release(texRtv);
        release(srv);
        release(tex);
        D3D11_TEXTURE2D_DESC t;
        std::memset(&t, 0, sizeof t);
        t.Width = static_cast<UINT>(img.width);
        t.Height = static_cast<UINT>(img.height);
        t.MipLevels = 1;
        t.ArraySize = 1;
        t.Format = DXGI_FORMAT_B8G8R8A8_UNORM;   // the DIB's bytes: B, G, R, x (x not used)
        t.SampleDesc.Count = 1;
        t.Usage = D3D11_USAGE_DEFAULT;
        t.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;   // [patched] 0.37.35.10: drawn on too
        hr = dev->CreateTexture2D(&t, nullptr, &tex);
        if (SUCCEEDED(hr))
            hr = dev->CreateShaderResourceView(tex, nullptr, &srv);
        if (FAILED(hr))
            return lostOr(hr);
        texW = img.width;
        texH = img.height;
        all = true;
    }
    if (!img.pixels) {
        ;   // [patched] 0.37.35.10: a drawing covers it
    } else if (all) {
        upload(img, 0, 0, img.width, img.height);
    } else {
        for (int i = 0; i < n; ++i)
            upload(img, dirty[i].x, dirty[i].y, dirty[i].w, dirty[i].h);
    }
    if (drawn) {   // [patched] 0.37.35.10
        hr = lay(*drawn);
        if (FAILED(hr))
            return lostOr(hr);
    }
    D3D11_MAPPED_SUBRESOURCE m;
    hr = ctx->Map(cbuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &m);
    if (FAILED(hr))
        return lostOr(hr);
    Params p;
    p.dstImg[0] = static_cast<float>(dstW);
    p.dstImg[1] = static_cast<float>(dstH);
    p.dstImg[2] = static_cast<float>(img.width);
    p.dstImg[3] = static_cast<float>(img.height);
    p.fill[0] = static_cast<float>((fill >> 16) & 0xffu) / 255.0f;
    p.fill[1] = static_cast<float>((fill >> 8) & 0xffu) / 255.0f;
    p.fill[2] = static_cast<float>(fill & 0xffu) / 255.0f;
    p.fill[3] = 1.0f;
    p.hdr[0] = hdr.sdrWhite;
    p.hdr[1] = std::max(hdr.peak, hdr.sdrWhite);
    p.hdr[2] = p.hdr[3] = 0.0f;
    // [patched] CowKit 0.37.38, requested by Forrest Cowcat: the Look (all zero: the picture as without it)
    p.opt[0] = p.opt[1] = p.opt[2] = p.opt[3] = 0.0f;
    if (lookOn) {
        if (lookHdr) {
            const float cap = std::min(state.peak, state.white * (l.boost > 1.0f ? l.boost : 1.0f));
            p.hdr[0] = state.white / 80.0f;
            p.hdr[1] = std::max(cap, state.white) / 80.0f;
        }
        p.opt[0] = l.fxaa ? 1.0f : 0.0f;
        p.opt[1] = 1.0f;
        p.opt[2] = lookHdr ? 1.0f : 0.0f;
    }
    std::memcpy(m.pData, &p, sizeof p);
    ctx->Unmap(cbuf, 0);

    D3D11_VIEWPORT vp = { 0.0f, 0.0f, static_cast<float>(cw), static_cast<float>(ch), 0.0f, 1.0f };
    ctx->OMSetRenderTargets(1, &rtv, nullptr);
    ctx->RSSetViewports(1, &vp);
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->VSSetShader(vs, nullptr, 0);
    ctx->PSSetShader(hdr.on ? psHdr : lookOn ? psLook : ps, nullptr, 0);
    ctx->PSSetConstantBuffers(0, 1, &cbuf);
    ctx->PSSetShaderResources(0, 1, &srv);
    if (lookOn)
        ctx->PSSetSamplers(0, 1, &sampler);
    ctx->Draw(3, 0);
    if (l.keepFrame) {   // [patched] CowKit 0.37.38: tests
        ID3D11Texture2D* back = nullptr;
        if (SUCCEEDED(swap->GetBuffer(0, IID_PPV_ARGS(&back))) && back) {
            keep(back);
            release(back);
        }
    } else if (!kept.empty()) {
        kept.clear();
    }
    // no wait for the screen's refresh: a window that changed is shown at the next one (DWM composes it)
    hr = swap->Present(vsync() ? 1u : 0u, 0);   // 0.37.35.55.06: setVsync (requested by Forrest Cowcat)
    // The shared immediate context must not keep a closed window alive.
    ID3D11ShaderResourceView* empty = nullptr;
    ctx->PSSetShaderResources(0, 1, &empty);
    ctx->OMSetRenderTargets(0, nullptr, nullptr);
    refresh = FAILED(hr);
    if (hr == DXGI_STATUS_OCCLUDED || SUCCEEDED(hr))
        return Result::Ok;
    return lostOr(hr);
}

}  // namespace

bool start(bool allowSoftware, std::string& why)
{
    if (!d3d11Dll)
        d3d11Dll = LoadLibraryW(L"d3d11.dll");
    PFN_D3D11_CREATE_DEVICE create = d3d11Dll
        ? reinterpret_cast<PFN_D3D11_CREATE_DEVICE>(reinterpret_cast<void*>(GetProcAddress(d3d11Dll, "D3D11CreateDevice")))
        : nullptr;
    if (!create) {
        why = "d3d11.dll not found";
        return false;
    }
    const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0 };
    D3D_FEATURE_LEVEL got = D3D_FEATURE_LEVEL_10_0;
    HRESULT hr = create(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels, 4,
                        D3D11_SDK_VERSION, &dev, &got, &ctx);
    if (hr == E_INVALIDARG)   // a Direct3D 11.0 runtime that does not know 11_1
        hr = create(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels + 1, 3,
                    D3D11_SDK_VERSION, &dev, &got, &ctx);
    if (FAILED(hr)) {
        why = "D3D11CreateDevice failed (" + hex(hr) + ")";
        releaseAll();
        return false;
    }
    IDXGIDevice* dxgiDev = nullptr;
    IDXGIAdapter* adapter = nullptr;
    hr = dev->QueryInterface(IID_PPV_ARGS(&dxgiDev));
    if (SUCCEEDED(hr))
        hr = dxgiDev->GetAdapter(&adapter);
    if (SUCCEEDED(hr))
        hr = adapter->GetParent(IID_PPV_ARGS(&factory));
    std::string adapterName = "an unknown adapter";
    bool software = false;
    if (SUCCEEDED(hr)) {
        IDXGIAdapter1* a1 = nullptr;
        if (SUCCEEDED(adapter->QueryInterface(IID_PPV_ARGS(&a1)))) {
            DXGI_ADAPTER_DESC1 desc;
            if (SUCCEEDED(a1->GetDesc1(&desc))) {
                adapterName = utf8(desc.Description);
                software = (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0 || (desc.VendorId == 0x1414 && desc.DeviceId == 0x8c);
            }
            release(a1);
        }
    }
    release(adapter);
    release(dxgiDev);
    if (FAILED(hr) || !factory) {
        why = "no DXGI 1.2 factory (" + hex(hr) + "): Windows 8 or later, or Windows 7 with its Platform Update, is needed";
        releaseAll();
        return false;
    }
    if (software && !allowSoftware) {
        why = "only a software adapter (" + adapterName + "): the CPU path is better (COWKIT_X11_RHI_SOFTWARE=1 to use it anyway)";
        releaseAll();
        return false;
    }
    ID3DBlob* vsCode = nullptr;
    ID3DBlob* psCode = nullptr;
    if (!compile("vsMain", "vs_4_0", &vsCode, why) || !compile("psMain", "ps_4_0", &psCode, why)) {
        release(vsCode);
        release(psCode);
        releaseAll();
        return false;
    }
    hr = dev->CreateVertexShader(vsCode->GetBufferPointer(), vsCode->GetBufferSize(), nullptr, &vs);
    if (SUCCEEDED(hr))
        hr = dev->CreatePixelShader(psCode->GetBufferPointer(), psCode->GetBufferSize(), nullptr, &ps);
    release(vsCode);
    release(psCode);
    if (SUCCEEDED(hr)) {   // [patched] 0.37.35.08: without it there is no HDR, all else works
        std::string no;
        if (compile("psHdr", "ps_4_0", &psCode, no))
            dev->CreatePixelShader(psCode->GetBufferPointer(), psCode->GetBufferSize(), nullptr, &psHdr);
        release(psCode);
    }
    if (SUCCEEDED(hr)) {   // [patched] CowKit 0.37.38: the Look; without the shader and its sampler there is none
        std::string no;
        if (compile("psLook", "ps_4_0", &psCode, no))
            dev->CreatePixelShader(psCode->GetBufferPointer(), psCode->GetBufferSize(), nullptr, &psLook);
        release(psCode);
        D3D11_SAMPLER_DESC sd;
        std::memset(&sd, 0, sizeof sd);
        sd.Filter = D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        if (!psLook || FAILED(dev->CreateSamplerState(&sd, &sampler))) {
            release(psLook);
            release(sampler);
            if (traceOn())
                std::fprintf(stderr, "win32rhi: Direct3D 11 has no Look here: %s\n", no.c_str());
        }
    }
    if (SUCCEEDED(hr)) {   // [patched] 0.37.35.10: without them it only presents
        std::string no;
        auto pixel = [&](const char* entry, ID3D11PixelShader** out) {
            const bool ok = compile(entry, "ps_4_0", &psCode, no) &&
                            SUCCEEDED(dev->CreatePixelShader(psCode->GetBufferPointer(), psCode->GetBufferSize(), nullptr, out));
            release(psCode);
            return ok;
        };
        drawer.can = compile("vsShape", "vs_4_0", &vsCode, no) && drawer.start(vsCode) && pixel("psShape", &drawer.shape) &&
                     pixel("psPicture", &drawer.picture) && pixel("psSprite", &drawer.sprite);
        release(vsCode);
        if (!drawer.can && traceOn())
            std::fprintf(stderr, "win32rhi: Direct3D 11 can not draw shapes here: %s\n", no.c_str());
    }
    if (SUCCEEDED(hr)) {
        D3D11_BUFFER_DESC b;
        std::memset(&b, 0, sizeof b);
        b.ByteWidth = sizeof(Params);
        b.Usage = D3D11_USAGE_DYNAMIC;
        b.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        b.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        hr = dev->CreateBuffer(&b, nullptr, &cbuf);
    }
    if (FAILED(hr)) {
        why = "shader or buffer creation failed (" + hex(hr) + ")";
        releaseAll();
        return false;
    }
    char fl[16];
    std::snprintf(fl, sizeof fl, "%d_%d", (static_cast<int>(got) >> 12) & 0xf, (static_cast<int>(got) >> 8) & 0xf);
    infoLine = "Direct3D 11 on " + adapterName + " (feature level " + fl + (software ? ", software" : "") + ")";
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
        why = "Direct3D 11 not started";
        return nullptr;
    }
    PresenterD3D11* p = new PresenterD3D11(static_cast<HWND>(hwnd));
    if (!p->init(why)) {
        delete p;
        return nullptr;
    }
    return p;
}

// [patched] CowKit 0.37.38, requested by Forrest Cowcat
bool compiledWith(Feature f)
{
#if COWKIT_WIN32RHI_HDR
    (void)f;
    return true;
#else
    return f == Feature::Fxaa;
#endif
}
bool supports(Feature f)
{
    return dev != nullptr && psLook != nullptr && sampler != nullptr && d3d11::compiledWith(f);
}
}  // namespace d3d11
}  // namespace win32rhi
