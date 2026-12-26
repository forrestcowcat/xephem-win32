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
// OpenGL 4.6 through 3.3 Core (GLSL 330); 0.37.35.01 (requested by Forrest Cowcat: "GL 2.1 补上"):
// then OpenGL 2.1 (GLSL 120) on the plain wglCreateContext context, for drivers without
// WGL_ARB_create_context or without 3.3 Core (Windows XP, old GPUs).
// One WGL context on the UI thread. A private child owns each irreversible
// pixel format, so the host HWND is still usable by GDI after fallback.
#include "rhi_opengl.h"
#include "../frame.h"
#include "core_versions.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <GL/gl.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace win32rhi {
namespace opengl {
namespace {
constexpr GLenum vertexShader = 0x8B31, fragmentShader = 0x8B30;
constexpr GLenum compiled = 0x8B81, linked = 0x8B82, bgra = 0x80E1;
constexpr GLenum contextLost = 0x0507, profileMask = 0x9126;
constexpr wchar_t className[] = L"CowKit.Win32RHI.GLCore.0.37.32.00";
HMODULE dll = nullptr;
ATOM windowClass = 0;
HGLRC context = nullptr;
int format = 0;
PIXELFORMATDESCRIPTOR pfd{};
std::string description;

template<class T> bool assignProc(T& out, PROC address)
{
    static_assert(sizeof out == sizeof address);
    std::memcpy(&out, &address, sizeof out);
    return out != nullptr;
}
struct Wgl {
    HGLRC (WINAPI *create)(HDC);
    BOOL (WINAPI *destroy)(HGLRC);
    BOOL (WINAPI *make)(HDC, HGLRC);
    HGLRC (WINAPI *current)();
    HDC (WINAPI *dc)();
    PROC (WINAPI *get)(LPCSTR);
    HGLRC (WINAPI *core)(HDC, HGLRC, const int*);
} wgl{};
template<class T> bool resolve(T& out, const char* name)
{
    PROC p = wgl.get(name);
    const auto v = reinterpret_cast<uintptr_t>(p);
    if (v <= 3 || v == UINTPTR_MAX) p = GetProcAddress(dll, name);
    return assignProc(out, p);
}

#define CK_GL_FUNCTIONS(F) \
 F(const GLubyte*, GetString, GLenum) \
 F(void, GetIntegerv, GLenum, GLint*) \
 F(GLenum, GetError, void) \
 F(GLuint, CreateShader, GLenum) \
 F(void, ShaderSource, GLuint, GLsizei, const char* const*, const GLint*) \
 F(void, CompileShader, GLuint) \
 F(void, GetShaderiv, GLuint, GLenum, GLint*) \
 F(void, GetShaderInfoLog, GLuint, GLsizei, GLsizei*, char*) \
 F(void, DeleteShader, GLuint) \
 F(GLuint, CreateProgram, void) \
 F(void, AttachShader, GLuint, GLuint) \
 F(void, LinkProgram, GLuint) \
 F(void, GetProgramiv, GLuint, GLenum, GLint*) \
 F(void, GetProgramInfoLog, GLuint, GLsizei, GLsizei*, char*) \
 F(void, UseProgram, GLuint) \
 F(GLint, GetUniformLocation, GLuint, const char*) \
 F(void, Uniform3i, GLint, GLint, GLint, GLint) \
 F(void, Uniform3f, GLint, GLfloat, GLfloat, GLfloat) \
 F(void, GenTextures, GLsizei, GLuint*) \
 F(void, DeleteTextures, GLsizei, const GLuint*) \
 F(void, BindTexture, GLenum, GLuint) \
 F(void, TexParameteri, GLenum, GLenum, GLint) \
 F(void, PixelStorei, GLenum, GLint) \
 F(void, TexImage2D, GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*) \
 F(void, TexSubImage2D, GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void*) \
 F(void, Viewport, GLint, GLint, GLsizei, GLsizei) \
 F(void, Disable, GLenum) \
 F(void, DrawBuffer, GLenum) \
 F(void, DrawArrays, GLenum, GLint, GLsizei) \
 F(void, Uniform2f, GLint, GLfloat, GLfloat) \
 F(void, Uniform1i, GLint, GLint)
// Core (3.0) only: the vertex array object the core profile needs.
#define CK_GL_CORE_FUNCTIONS(F) \
 F(void, GenVertexArrays, GLsizei, GLuint*) \
 F(void, BindVertexArray, GLuint)
// 2.1 only (0.37.35.01): the triangle comes from a client-side attribute array.
#define CK_GL_LEGACY_FUNCTIONS(F) \
 F(void, BindAttribLocation, GLuint, GLuint, const char*) \
 F(void, EnableVertexAttribArray, GLuint) \
 F(void, VertexAttribPointer, GLuint, GLint, GLenum, GLboolean, GLsizei, const void*)
struct GL {
#define DECLARE(ret, name, ...) ret (APIENTRY *name)(__VA_ARGS__);
    CK_GL_FUNCTIONS(DECLARE)
    CK_GL_CORE_FUNCTIONS(DECLARE)
    CK_GL_LEGACY_FUNCTIONS(DECLARE)
#undef DECLARE
} gl{};
GLint sizeLoc = -1, fillLoc = -1, texLoc = -1, limit = 0;
bool legacy = false; // 0.37.35.01: the context is OpenGL 2.1 (GLSL 120), not 3.3+ Core
struct Binding {
    HDC dc = wgl.dc();
    HGLRC rc = wgl.current();
    ~Binding() { wgl.make(dc, rc); }
};
LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    if (msg == WM_ERASEBKGND) return 1;
    return DefWindowProcW(h, msg, wp, lp);
}
struct Surface {
    HWND h = nullptr;
    HDC dc = nullptr;
    bool open(HWND parent)
    {
        const DWORD style = parent ? WS_CHILD | WS_DISABLED | WS_CLIPSIBLINGS : WS_POPUP;
        h = CreateWindowExW(WS_EX_NOACTIVATE, className, L"", style, 0, 0, 1, 1,
                            parent, nullptr, GetModuleHandleW(nullptr), nullptr);
        if (!h) return false;
        dc = GetDC(h);
        if (!dc) return false;
        if (!parent) {
            PIXELFORMATDESCRIPTOR want{};
            want.nSize = static_cast<WORD>(sizeof want);
            want.nVersion = 1;
            want.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
            want.iPixelType = PFD_TYPE_RGBA;
            want.cColorBits = 24;
            format = ChoosePixelFormat(dc, &want);
            if (!format || !DescribePixelFormat(dc, format, static_cast<UINT>(sizeof pfd), &pfd) ||
                (pfd.dwFlags & want.dwFlags) != want.dwFlags || pfd.iPixelType != PFD_TYPE_RGBA ||
                pfd.cRedBits < 8 || pfd.cGreenBits < 8 || pfd.cBlueBits < 8) return false;
        }
        return SetPixelFormat(dc, format, &pfd) != FALSE;
    }
    void close()
    {
        if (h && IsWindow(h)) {
            if (dc) ReleaseDC(h, dc);
            DestroyWindow(h);
        }
        dc = nullptr;
        h = nullptr;
    }
    ~Surface() { close(); }
} root;

// The DIB starts at the top left. Convert fragment centres to top-down
// integer texel coordinates, including when the client clips the image.
constexpr char vs[] = R"(#version 330 core
void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
})";
constexpr char fs[] = R"(#version 330 core
uniform sampler2D picture;
uniform ivec3 bounds;
uniform vec3 fillColor;
out vec4 color;
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    p.y = bounds.z - 1 - p.y;
    vec3 rgb = fillColor;
    if (all(lessThan(p, bounds.xy))) {
        ivec2 t = ((2 * p + 1) * textureSize(picture, 0)) / (2 * bounds.xy);
        rgb = texelFetch(picture, t, 0).rgb;
    }
    color = vec4(rgb, 1.0);
})";

// 0.37.35.01: the same picture in GLSL 120 (OpenGL 2.1). No gl_VertexID, texelFetch or
// integer arithmetic: the triangle is an attribute, and the texel is the floor of the
// centre's position times texture size over picture size, read at its centre.
constexpr char vs21[] = R"(#version 120
attribute vec2 position;
void main() {
    gl_Position = vec4(position, 0.0, 1.0);
})";
constexpr char fs21[] = R"(#version 120
uniform sampler2D picture;
uniform vec3 bounds;
uniform vec2 textureSize;
uniform vec3 fillColor;
void main() {
    vec2 p = floor(gl_FragCoord.xy);
    p.y = bounds.z - 1.0 - p.y;
    vec3 rgb = fillColor;
    if (p.x < bounds.x && p.y < bounds.y) {
        vec2 t = min(floor((p + 0.5) * (textureSize / bounds.xy)), textureSize - 1.0);
        rgb = texture2D(picture, (t + 0.5) / textureSize).rgb;
    }
    gl_FragColor = vec4(rgb, 1.0);
})";
constexpr GLfloat triangle[] = {-1.0f, -1.0f, 3.0f, -1.0f, -1.0f, 3.0f};

bool loadFunctions(bool core, std::string& why)
{
#define LOAD(ret, name, ...) if (!resolve(gl.name, "gl" #name)) { why = "missing gl" #name; return false; }
    CK_GL_FUNCTIONS(LOAD)
    if (core) { CK_GL_CORE_FUNCTIONS(LOAD) }
    else { CK_GL_LEGACY_FUNCTIONS(LOAD) }
#undef LOAD
    return true;
}

// 0.37.35.01: compile and link one program (both pipelines)
bool program(const char* vsSource, const char* fsSource, const char* name, bool attribute, GLuint& out, std::string& why)
{
    const GLuint p = gl.CreateProgram();
    GLint ok = 0;
    char log[1024]{};
    auto attach = [&](GLenum type, const char* source) {
        const GLuint shader = gl.CreateShader(type);
        gl.ShaderSource(shader, 1, &source, nullptr);
        gl.CompileShader(shader);
        gl.GetShaderiv(shader, compiled, &ok);
        if (!ok) gl.GetShaderInfoLog(shader, 1024, nullptr, log);
        else gl.AttachShader(p, shader);
        gl.DeleteShader(shader);
        return ok != 0;
    };
    if (!attach(vertexShader, vsSource) || !attach(fragmentShader, fsSource)) {
        why = std::string(name) + " compile: " + log;
        return false;
    }
    if (attribute) gl.BindAttribLocation(p, 0, "position");
    ok = 0;
    gl.LinkProgram(p);
    gl.GetProgramiv(p, linked, &ok);
    if (!ok) {
        gl.GetProgramInfoLog(p, 1024, nullptr, log);
        why = std::string(name) + " link: " + log;
        return false;
    }
    out = p;
    return true;
}

// 0.37.35.01: OpenGL 2.1 on the current (wglCreateContext) context
bool pipeline21(std::string& why)
{
    if (!loadFunctions(false, why)) return false;
    const char* version = reinterpret_cast<const char*>(gl.GetString(GL_VERSION));
    // [patched] 0.37.45.00, requested by Forrest Cowcat: strtol (was sscanf: MSVC's C4996)
    char* rest = nullptr;
    const long major = version ? std::strtol(version, &rest, 10) : 0;
    const long minor = rest && *rest == '.' ? std::strtol(rest + 1, nullptr, 10) : 0;
    if (!version || major < 2 || (major == 2 && minor < 1)) {
        why = std::string("driver has OpenGL ") + (version ? version : "?") + ", 2.1 needed";
        return false;
    }
    GLuint p = 0;
    if (!program(vs21, fs21, "GLSL 120", true, p, why)) return false;
    gl.UseProgram(p);
    sizeLoc = gl.GetUniformLocation(p, "bounds");
    fillLoc = gl.GetUniformLocation(p, "fillColor");
    texLoc = gl.GetUniformLocation(p, "textureSize");
    gl.Uniform1i(gl.GetUniformLocation(p, "picture"), 0);
    gl.EnableVertexAttribArray(0);
    gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, triangle);
    gl.Disable(GL_DITHER);
    gl.GetIntegerv(GL_MAX_TEXTURE_SIZE, &limit);
    if (sizeLoc < 0 || fillLoc < 0 || texLoc < 0 || gl.GetError() != GL_NO_ERROR) {
        why = "OpenGL 2.1 initialization failed";
        return false;
    }
    legacy = true;
    return true;
}

bool pipeline(CoreVersion requested, std::string& why)
{
    if (!loadFunctions(true, why)) return false;
    GLint major = 0, minor = 0, profile = 0;
    gl.GetIntegerv(0x821B, &major);
    gl.GetIntegerv(0x821C, &minor);
    gl.GetIntegerv(profileMask, &profile);
    if (!requested.accepts(major, minor) || !(profile & 1)) {
        why = "driver returned a lower version or a non-Core profile";
        return false;
    }
    GLuint p = 0;
    if (!program(vs, fs, "GLSL 330", false, p, why)) return false;
    gl.UseProgram(p);
    sizeLoc = gl.GetUniformLocation(p, "bounds");
    fillLoc = gl.GetUniformLocation(p, "fillColor");
    GLuint vao = 0;
    gl.GenVertexArrays(1, &vao);
    gl.BindVertexArray(vao);
    gl.Disable(GL_DITHER);
    gl.GetIntegerv(GL_MAX_TEXTURE_SIZE, &limit);
    if (sizeLoc < 0 || fillLoc < 0 || !vao || gl.GetError() != GL_NO_ERROR) {
        why = "OpenGL initialization failed";
        return false;
    }
    legacy = false;
    return true;
}

bool init(bool allowSoftware, std::string& why)
{
    WNDCLASSW wc{};
    wc.style = CS_OWNDC;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpfnWndProc = proc;
    wc.lpszClassName = className;
    windowClass = RegisterClassW(&wc);
    if (!windowClass || !root.open(nullptr)) {
        why = "no double-buffered WGL pixel format";
        return false;
    }
    Binding restore;
    context = wgl.create(root.dc);
    if (!context || !wgl.make(root.dc, context)) {
        why = "wglCreateContext failed";
        return false;
    }
    char choice[16]{};
    const DWORD length = GetEnvironmentVariableA("COWKIT_GL_VERSION", choice, 16);
    if (length >= 16) { why = "invalid COWKIT_GL_VERSION"; return false; }
    const std::string request = length ? choice : "auto";
    const HGLRC bootstrap = context;
    std::string selected;
    // 0.37.35.01: OpenGL 2.1 on the bootstrap context itself -- after every Core version
    // (auto), or alone (COWKIT_GL_VERSION=2.1)
    auto try21 = [&](std::string& error) {
        if (!wgl.make(root.dc, bootstrap)) { error = "cannot bind bootstrap context"; return false; }
        gl = {};
        if (!pipeline21(error)) return false;
        context = bootstrap;
        selected = "2.1";
        return true;
    };
    bool ready = false;
    if (request == "2.1") {
        ready = try21(why);
        if (!ready) why = "2.1: " + why;
    } else {
        const bool arb = resolve(wgl.core, "wglCreateContextAttribsARB");
        if (arb) ready = negotiate(request, [&](CoreVersion v, std::string& error) {
            // Rebind after every failed candidate, including failed wglMakeCurrent.
            if (!wgl.make(root.dc, bootstrap)) {
                error = "cannot bind bootstrap context";
                return false;
            }
            const int attrs[] = {0x2091, v.major, 0x2092, v.minor, 0x9126, 1, 0};
            HGLRC core = wgl.core(root.dc, nullptr, attrs);
            if (!core || !wgl.make(root.dc, core)) {
                error = "WGL error " + std::to_string(GetLastError());
                if (core) wgl.destroy(core);
                return false;
            }
            gl = {};
            if (!pipeline(v, error)) {
                wgl.make(nullptr, nullptr);
                wgl.destroy(core);
                return false;
            }
            context = core;
            selected = v.name;
            return true;
        }, why);
        else why = "WGL_ARB_create_context unavailable";
        if (!ready && request == "auto") {
            std::string error;
            ready = try21(error);
            if (!ready) why += ", 2.1: " + error;
        }
    }
    if (!ready) return false;
    if (context != bootstrap) wgl.destroy(bootstrap);
    const auto* renderer = gl.GetString(GL_RENDERER);
    const auto* version = gl.GetString(GL_VERSION);
    if (!renderer || !version) { why = "no GL renderer information"; return false; }
    const std::string name(reinterpret_cast<const char*>(renderer));
    const bool software = ((pfd.dwFlags & PFD_GENERIC_FORMAT) && !(pfd.dwFlags & PFD_GENERIC_ACCELERATED)) ||
        name.find("llvmpipe") != std::string::npos || name.find("softpipe") != std::string::npos ||
        name.find("SwiftShader") != std::string::npos || name.find("Microsoft Basic Render") != std::string::npos ||
        name.find("GDI Generic") != std::string::npos;
    if (software && !allowSoftware) { why = "software OpenGL refused: " + name; return false; }
    description = "OpenGL on " + name + " (requested " + selected + (legacy ? "" : " Core") + ", actual " + reinterpret_cast<const char*>(version) + ")";
    return true;
}

class View final : public Presenter {
public:
    explicit View(HWND parent) : host(parent) {}
    bool open() {
        if (!surface.open(host)) return false;
        // A parent DC without WS_CLIPCHILDREN can paint over the WGL child.
        const LONG_PTR style = GetWindowLongPtrW(host, GWL_STYLE);
        if (!(style & WS_CLIPCHILDREN)) {
            SetLastError(ERROR_SUCCESS);
            if (!SetWindowLongPtrW(host, GWL_STYLE, style | WS_CLIPCHILDREN) &&
                GetLastError() != ERROR_SUCCESS) return false;
            addedClipChildren = true;
        }
        Binding restore;
        return wgl.make(surface.dc, context) != FALSE;
    }
    ~View() override {
        if (texture && context) {
            Binding restore;
            if (wgl.make(root.dc, context)) gl.DeleteTextures(1, &texture);
        }
        surface.close();
        if (addedClipChildren && IsWindow(host)) {
            const LONG_PTR style = GetWindowLongPtrW(host, GWL_STYLE);
            SetWindowLongPtrW(host, GWL_STYLE, style & ~static_cast<LONG_PTR>(WS_CLIPCHILDREN));
            InvalidateRect(host, nullptr, TRUE);
        }
    }
    Result present(const Image&, int, int, const Rect*, int, uint32_t) override;
private:
    HWND host;
    bool addedClipChildren = false;
    Surface surface;
    GLuint texture = 0;
    int width = 0, height = 0, clientW = 0, clientH = 0;
    int interval = -1;   // 0.37.35.55.06: the swap interval set on this window's DC (-1: not yet)
};

Result View::present(const Image& image, int w, int h, const Rect* dirty, int n, uint32_t fill)
{
    RECT r{};
    if (!GetClientRect(host, &r) || !IsWindow(surface.h)) return Result::Failed;
    if (r.right <= 0 || r.bottom <= 0 || !image.pixels || image.width <= 0 || image.height <= 0) {
        clientW = 0;
        return Result::Ok;
    }
    // Bound both the CPU address arithmetic and the GLSL centre calculation.
    if (!detail::valid(image, w, h, dirty, n) || image.width > limit || image.height > limit ||
        int64_t(w) * 2 * image.width > INT32_MAX || int64_t(h) * 2 * image.height > INT32_MAX)
        return Result::Failed;
    if (clientW != r.right || clientH != r.bottom) {
        if (!SetWindowPos(surface.h, nullptr, 0, 0, r.right, r.bottom,
                          SWP_NOACTIVATE | SWP_NOZORDER | SWP_SHOWWINDOW)) return Result::Failed;
        clientW = r.right;
        clientH = r.bottom;
        n = -1;
    }
    Binding restore;
    if (!wgl.make(surface.dc, context)) { clientW = 0; return Result::DeviceLost; }
    // 0.37.35.55.06: setVsync (requested by Forrest Cowcat). WGL_EXT_swap_control; without it the driver's own
    // setting stays (nothing to do).
    if (interval != (vsync() ? 1 : 0)) {
        BOOL (WINAPI *swapInterval)(int) = nullptr;
        interval = vsync() ? 1 : 0;
        if (resolve(swapInterval, "wglSwapIntervalEXT")) swapInterval(interval);
    }
    if (!texture) gl.GenTextures(1, &texture);
    gl.BindTexture(GL_TEXTURE_2D, texture);
    if (width != image.width || height != image.height) {
        width = image.width;
        height = image.height;
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, bgra, GL_UNSIGNED_BYTE, nullptr);
        n = -1;
    }
    gl.PixelStorei(GL_UNPACK_ROW_LENGTH, image.stride);
    const Rect all{0, 0, width, height};
    if (n < 0) { dirty = &all; n = 1; }
    for (int i = 0; i < n; ++i) {
        const Rect& a = dirty[i];
        if (a.w <= 0 || a.h <= 0) continue;
        const int x = std::max(0, a.x), y = std::max(0, a.y);
        const int x2 = static_cast<int>(std::min<int64_t>(width, int64_t(a.x) + a.w));
        const int y2 = static_cast<int>(std::min<int64_t>(height, int64_t(a.y) + a.h));
        if (x >= x2 || y >= y2) continue;
        gl.TexSubImage2D(GL_TEXTURE_2D, 0, x, y, x2 - x, y2 - y, bgra, GL_UNSIGNED_BYTE,
                         image.pixels + static_cast<size_t>(y) * image.stride + x);
    }
    gl.PixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    gl.DrawBuffer(GL_BACK);
    gl.Viewport(0, 0, clientW, clientH);
    if (legacy) { // 0.37.35.01: GLSL 120 takes floats
        gl.Uniform3f(sizeLoc, static_cast<GLfloat>(w), static_cast<GLfloat>(h), static_cast<GLfloat>(clientH));
        gl.Uniform2f(texLoc, static_cast<GLfloat>(width), static_cast<GLfloat>(height));
    } else gl.Uniform3i(sizeLoc, w, h, clientH);
    auto channel = [](uint32_t x) { return static_cast<float>(x & 255u) / 255.0f; };
    gl.Uniform3f(fillLoc, channel(fill >> 16), channel(fill >> 8), channel(fill));
    gl.DrawArrays(GL_TRIANGLES, 0, 3);
    const GLenum error = gl.GetError();
    if (error != GL_NO_ERROR) {
        width = 0; // allocation or upload may have failed; retry storage and all pixels
        return error == contextLost ? Result::DeviceLost : Result::Failed;
    }
    if (!SwapBuffers(surface.dc)) { clientW = 0; return Result::DeviceLost; }
    return Result::Ok;
}
} // namespace

void stop()
{
    if (context) {
        if (wgl.current() == context) wgl.make(nullptr, nullptr);
        wgl.destroy(context); // releases program, VAO and any remaining textures
        context = nullptr;
    }
    root.close();
    if (windowClass) UnregisterClassW(className, GetModuleHandleW(nullptr));
    windowClass = 0;
    if (dll) FreeLibrary(dll);
    dll = nullptr;
    wgl = {};
    gl = {};
    legacy = false;
    sizeLoc = fillLoc = texLoc = -1;
    description.clear();
}

bool start(bool allowSoftware, std::string& why)
{
    wchar_t path[MAX_PATH]{};
    constexpr wchar_t suffix[] = L"\\opengl32.dll";
    const UINT len = GetSystemDirectoryW(path, MAX_PATH);
    if (!len || len > MAX_PATH - sizeof suffix / sizeof(wchar_t)) {
        why = "cannot locate system opengl32.dll";
        return false;
    }
    std::memcpy(path + len, suffix, sizeof suffix);
    dll = LoadLibraryW(path);
    if (!dll) { why = "opengl32.dll unavailable"; return false; }
    if (!assignProc(wgl.create, GetProcAddress(dll, "wglCreateContext")) ||
        !assignProc(wgl.destroy, GetProcAddress(dll, "wglDeleteContext")) ||
        !assignProc(wgl.make, GetProcAddress(dll, "wglMakeCurrent")) ||
        !assignProc(wgl.current, GetProcAddress(dll, "wglGetCurrentContext")) ||
        !assignProc(wgl.dc, GetProcAddress(dll, "wglGetCurrentDC")) ||
        !assignProc(wgl.get, GetProcAddress(dll, "wglGetProcAddress"))) {
        why = "incomplete WGL exports";
    } else if (init(allowSoftware, why)) return true;
    stop();
    return false;
}

const char* info() { return description.c_str(); }

Presenter* createPresenter(void* hwnd, std::string& why)
{
    HWND host = static_cast<HWND>(hwnd);
    if (!context || !IsWindow(host)) {
        why = "OpenGL needs a context and a valid HWND";
        return nullptr;
    }
    auto* view = new View(host);
    if (view->open()) return view;
    delete view;
    why = "cannot attach WGL surface";
    return nullptr;
}
} // namespace opengl
} // namespace win32rhi
