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
// OpenGL on an X window (CowKit 0.38.11, requested by Forrest Cowcat: "顺便 把opengl 支持也加上呗"): Linux, where there is
// no Vulkan, or by name.  EGL first, then GLX: whichever gives a graphics card.  libX11, libEGL and libGL are opened at run
// time, none of their headers is needed.  The picture is drawn with GLSL 120, which every OpenGL from 2.1 on has: the
// shaders of rhi_opengl.cpp's 2.1 way.  One context; a connection to the X server of its own, on which Xlib is at home
// (the program's is xcb's).
// CowKit 0.38.12, requested by Forrest Cowcat (WSLg: "Failed to attach to x11 shm" and black windows): where the X server takes
// no pictures from a graphics card (no DRI3), Mesa would send them itself, through memory that a server in another container
// cannot see.  There the picture is drawn into a texture, fetched, and goes the way of x11/x_picture.h.
// COWKIT_GL_SHOW=card|fetch: one of the two whatever the server says.
#include "rhi_opengl.h"
#include "../backend.h"
#include "../frame.h"
#include "../x11/x_picture.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <memory>
#include <vector>

namespace win32rhi {
namespace opengl {
namespace {
// ---- Xlib, EGL, GLX: the little that is used
struct Display;
struct XErrorEvent {
    int type;
    Display* display;
    unsigned long resource, serial;
    unsigned char error, request, minor;
};
using ErrorHandler = int (*)(Display*, XErrorEvent*);
using Drawable = unsigned long;
template<class T> bool take(T& out, void* address)
{
    static_assert(sizeof out == sizeof address, "");
    std::memcpy(&out, &address, sizeof out);
    return out != nullptr;
}
struct X {
    void* dll;
    Display* (*OpenDisplay)(const char*);
    int (*CloseDisplay)(Display*);
    int (*DefaultScreen)(Display*);
    Drawable (*RootWindow)(Display*, int);
    void* (*DefaultVisual)(Display*, int);
    unsigned long (*VisualIDFromVisual)(void*);
    Drawable (*CreateSimpleWindow)(Display*, Drawable, int, int, unsigned, unsigned, unsigned, unsigned long, unsigned long);
    int (*DestroyWindow)(Display*, Drawable);
    int (*GetGeometry)(Display*, Drawable, Drawable*, int*, int*, unsigned*, unsigned*, unsigned*, unsigned*);
    int (*Sync)(Display*, int);
    int (*Free)(void*);
    ErrorHandler (*SetErrorHandler)(ErrorHandler);
} x{};
Display* display = nullptr;
Drawable hidden = 0;
unsigned long visual = 0;
bool complained = false;
ErrorHandler before = nullptr;
int onError(Display* d, XErrorEvent* e) // a window may go while we draw in it: no reason to end the program
{
    if (d == display) {
        complained = true;
        return 0;
    }
    return before ? before(d, e) : 0;
}

using Handle = void*;
class Way { // EGL or GLX
public:
    virtual ~Way() {}
    virtual const char* name() const = 0;
    virtual bool open(std::string& why) = 0;           // a context, current on the hidden window
    virtual Handle surface(Drawable) = 0;
    virtual void close(Handle) = 0;
    virtual bool current(Handle) = 0;                  // nullptr: the hidden window
    virtual bool swap(Handle) = 0;
    virtual void interval(int) = 0;
    virtual void* proc(const char*) = 0;
    virtual void keep() = 0;                           // the context the program has current
    virtual void giveBack() = 0;
};

class Egl final : public Way {
    void* dll = nullptr;
    Handle screen = nullptr, config = nullptr, context = nullptr, home = nullptr, was[4]{};
    Handle (*GetDisplay)(void*) = nullptr;
    unsigned (*Initialize)(Handle, int*, int*) = nullptr;
    unsigned (*Terminate)(Handle) = nullptr;
    unsigned (*BindAPI)(unsigned) = nullptr;
    unsigned (*QueryAPI)() = nullptr;
    unsigned (*GetConfigs)(Handle, Handle*, int, int*) = nullptr;
    unsigned (*GetConfigAttrib)(Handle, Handle, int, int*) = nullptr;
    Handle (*CreateContext)(Handle, Handle, Handle, const int*) = nullptr;
    unsigned (*DestroyContext)(Handle, Handle) = nullptr;
    Handle (*CreateWindowSurface)(Handle, Handle, Drawable, const int*) = nullptr;
    unsigned (*DestroySurface)(Handle, Handle) = nullptr;
    unsigned (*MakeCurrent)(Handle, Handle, Handle, Handle) = nullptr;
    unsigned (*SwapBuffers)(Handle, Handle) = nullptr;
    unsigned (*SwapInterval)(Handle, int) = nullptr;
    void* (*GetProcAddress)(const char*) = nullptr;
    Handle (*GetCurrentContext)() = nullptr;
    Handle (*GetCurrentSurface)(int) = nullptr;
    Handle (*GetCurrentDisplay)() = nullptr;
    unsigned api = 0;
    enum { OpenGL = 0x30A2, Red = 0x3024, Green = 0x3023, Blue = 0x3022, SurfaceType = 0x3033, RenderableType = 0x3040, NativeVisual = 0x302E,
           WindowBit = 4, GlBit = 8, None = 0x3038, Draw = 0x3059, Read = 0x305A, PlatformX11 = 0x31D5 };
public:
    const char* name() const override { return "EGL"; }
    bool open(std::string& why) override
    {
        dll = dlopen("libEGL.so.1", RTLD_NOW | RTLD_LOCAL);
        if (!dll) { why = "no libEGL"; return false; }
#define LOAD(f) take(f, dlsym(dll, "egl" #f))
        if (!(LOAD(GetDisplay) && LOAD(Initialize) && LOAD(Terminate) && LOAD(BindAPI) && LOAD(QueryAPI) && LOAD(GetConfigs) && LOAD(GetConfigAttrib) &&
              LOAD(CreateContext) && LOAD(DestroyContext) && LOAD(CreateWindowSurface) && LOAD(DestroySurface) && LOAD(MakeCurrent) && LOAD(SwapBuffers) &&
              LOAD(SwapInterval) && LOAD(GetProcAddress) && LOAD(GetCurrentContext) && LOAD(GetCurrentSurface) && LOAD(GetCurrentDisplay))) {
            why = "incomplete libEGL";
            return false;
        }
#undef LOAD
        Handle (*platform)(unsigned, void*, const int*) = nullptr; // says which kind of display it is; else EGL guesses
        if (take(platform, GetProcAddress("eglGetPlatformDisplayEXT"))) screen = platform(PlatformX11, display, nullptr);
        if (!screen) screen = GetDisplay(display);
        keep();
        if (!screen || !Initialize(screen, nullptr, nullptr)) { screen = nullptr; why = "eglInitialize"; return false; }
        if (!BindAPI(OpenGL)) { why = "no desktop OpenGL"; return false; }
        int n = 0;
        GetConfigs(screen, nullptr, 0, &n);
        std::vector<Handle> all(static_cast<size_t>(std::max(0, n)));
        if (all.empty() || !GetConfigs(screen, all.data(), n, &n)) { why = "no configurations"; return false; }
        for (Handle c : all) {
            auto is = [&](int what) { int v = 0; GetConfigAttrib(screen, c, what, &v); return v; };
            if ((is(SurfaceType) & WindowBit) && (is(RenderableType) & GlBit) && static_cast<unsigned long>(is(NativeVisual)) == visual &&
                is(Red) >= 8 && is(Green) >= 8 && is(Blue) >= 8) {
                config = c;
                break;
            }
        }
        if (!config) { why = "no configuration for the window's visual"; return false; }
        const int nothing[] = {None};
        context = CreateContext(screen, config, nullptr, nothing);
        home = context ? surface(hidden) : nullptr;
        if (!home || !current(nullptr)) { why = "eglCreateContext"; return false; }
        return true;
    }
    ~Egl() override
    {
        if (screen) {
            MakeCurrent(screen, nullptr, nullptr, nullptr);
            if (home) DestroySurface(screen, home);
            if (context) DestroyContext(screen, context);
            Terminate(screen);
        }
        // the library stays: it has hooks in the X connection, which goes later
    }
    Handle surface(Drawable w) override { const int nothing[] = {None}; return CreateWindowSurface(screen, config, w, nothing); }
    void close(Handle s) override { DestroySurface(screen, s); }
    bool current(Handle s) override { BindAPI(OpenGL); return MakeCurrent(screen, s ? s : home, s ? s : home, context) != 0; }
    bool swap(Handle s) override { return SwapBuffers(screen, s) != 0; }
    void interval(int n) override { SwapInterval(screen, n); }
    void* proc(const char* s) override
    {
        void* p = GetProcAddress(s);
        return p ? p : dlsym(dll, s);
    }
    void keep() override
    {
        api = QueryAPI();
        was[0] = GetCurrentDisplay(); was[1] = GetCurrentSurface(Draw); was[2] = GetCurrentSurface(Read); was[3] = GetCurrentContext();
    }
    void giveBack() override
    {
        if (was[3] && was[3] != context) {
            BindAPI(api);
            MakeCurrent(was[0], was[1], was[2], was[3]);
        }
    }
};

class Glx final : public Way {
    void* dll = nullptr;
    Handle config = nullptr, context = nullptr, wasContext = nullptr;
    Drawable home = 0, wasDraw = 0;
    Display* wasDisplay = nullptr;
    Handle* (*GetFBConfigs)(Display*, int, int*) = nullptr;
    int (*GetFBConfigAttrib)(Display*, Handle, int, int*) = nullptr;
    Handle (*CreateNewContext)(Display*, Handle, int, Handle, int) = nullptr;
    void (*DestroyContext)(Display*, Handle) = nullptr;
    Drawable (*CreateWindow)(Display*, Handle, Drawable, const int*) = nullptr;
    void (*DestroyWindow)(Display*, Drawable) = nullptr;
    int (*MakeContextCurrent)(Display*, Drawable, Drawable, Handle) = nullptr;
    void (*SwapBuffers)(Display*, Drawable) = nullptr;
    void* (*GetProcAddressARB)(const unsigned char*) = nullptr;
    Handle (*GetCurrentContext)() = nullptr;
    Drawable (*GetCurrentDrawable)() = nullptr;
    Display* (*GetCurrentDisplay)() = nullptr;
    const char* (*QueryExtensionsString)(Display*, int) = nullptr;
    bool swapControl = false;
    enum { DrawableType = 0x8010, RenderType = 0x8011, VisualId = 0x800B, DoubleBuffer = 5, Red = 8, Green = 9, Blue = 10, WindowBit = 1, RgbaBit = 1, RgbaType = 0x8014 };
public:
    const char* name() const override { return "GLX"; }
    bool open(std::string& why) override
    {
        dll = dlopen("libGL.so.1", RTLD_NOW | RTLD_LOCAL);
        if (!dll) { why = "no libGL"; return false; }
#define LOAD(f) take(f, dlsym(dll, "glX" #f))
        if (!(LOAD(GetFBConfigs) && LOAD(GetFBConfigAttrib) && LOAD(CreateNewContext) && LOAD(DestroyContext) && LOAD(CreateWindow) && LOAD(DestroyWindow) &&
              LOAD(MakeContextCurrent) && LOAD(SwapBuffers) && LOAD(GetProcAddressARB) && LOAD(GetCurrentContext) && LOAD(GetCurrentDrawable) &&
              LOAD(GetCurrentDisplay) && LOAD(QueryExtensionsString))) {
            why = "incomplete libGL";
            return false;
        }
#undef LOAD
        keep();
        int n = 0;
        Handle* all = GetFBConfigs(display, x.DefaultScreen(display), &n);
        for (int i = 0; all && i < n && !config; ++i) {
            auto is = [&](int what) { int v = 0; GetFBConfigAttrib(display, all[i], what, &v); return v; };
            if ((is(DrawableType) & WindowBit) && (is(RenderType) & RgbaBit) && is(DoubleBuffer) && static_cast<unsigned long>(is(VisualId)) == visual &&
                is(Red) >= 8 && is(Green) >= 8 && is(Blue) >= 8)
                config = all[i];
        }
        if (all) x.Free(all);
        if (!config) { why = "no GLX configuration for the window's visual"; return false; }
        context = CreateNewContext(display, config, RgbaType, nullptr, 1);
        home = context ? CreateWindow(display, config, hidden, nullptr) : 0;
        if (!home || !current(nullptr)) { why = "glXCreateNewContext"; return false; }
        const char* ext = QueryExtensionsString(display, x.DefaultScreen(display));
        swapControl = ext && std::strstr(ext, "GLX_EXT_swap_control");
        return true;
    }
    ~Glx() override
    {
        if (context) {
            MakeContextCurrent(display, 0, 0, nullptr);
            if (home) DestroyWindow(display, home);
            DestroyContext(display, context);
        }
        // the library stays: it has hooks in the X connection, which goes later
    }
    Handle surface(Drawable w) override { return reinterpret_cast<Handle>(CreateWindow(display, config, w, nullptr)); }
    void close(Handle s) override { DestroyWindow(display, reinterpret_cast<Drawable>(s)); }
    bool current(Handle s) override
    {
        const Drawable d = s ? reinterpret_cast<Drawable>(s) : home;
        shown = d;
        return MakeContextCurrent(display, d, d, context) != 0;
    }
    bool swap(Handle s) override { SwapBuffers(display, reinterpret_cast<Drawable>(s)); return true; }
    void interval(int n) override
    {
        void (*set)(Display*, Drawable, int) = nullptr;
        if (swapControl && take(set, proc("glXSwapIntervalEXT"))) set(display, shown, n);
    }
    void* proc(const char* s) override { return GetProcAddressARB(reinterpret_cast<const unsigned char*>(s)); }
    void keep() override { wasContext = GetCurrentContext(); wasDraw = GetCurrentDrawable(); wasDisplay = GetCurrentDisplay(); }
    void giveBack() override
    {
        if (wasContext && wasContext != context) MakeContextCurrent(wasDisplay, wasDraw, wasDraw, wasContext);
    }
private:
    Drawable shown = 0;
};
Way* way = nullptr;
struct Binding { // the program may have a context of its own current
    Binding() { way->keep(); }
    ~Binding() { way->giveBack(); }
};

// ---- OpenGL 2.1
using GLenum = unsigned;
using GLuint = unsigned;
using GLint = int;
#define CK_GL(F) \
 F(const unsigned char*, GetString, GLenum) \
 F(void, GetIntegerv, GLenum, GLint*) \
 F(GLenum, GetError, void) \
 F(GLuint, CreateShader, GLenum) \
 F(void, ShaderSource, GLuint, int, const char* const*, const GLint*) \
 F(void, CompileShader, GLuint) \
 F(void, GetShaderiv, GLuint, GLenum, GLint*) \
 F(void, GetShaderInfoLog, GLuint, int, int*, char*) \
 F(void, DeleteShader, GLuint) \
 F(GLuint, CreateProgram, void) \
 F(void, AttachShader, GLuint, GLuint) \
 F(void, LinkProgram, GLuint) \
 F(void, GetProgramiv, GLuint, GLenum, GLint*) \
 F(void, GetProgramInfoLog, GLuint, int, int*, char*) \
 F(void, UseProgram, GLuint) \
 F(GLint, GetUniformLocation, GLuint, const char*) \
 F(void, Uniform1i, GLint, GLint) \
 F(void, Uniform2f, GLint, float, float) \
 F(void, Uniform3f, GLint, float, float, float) \
 F(void, GenTextures, int, GLuint*) \
 F(void, DeleteTextures, int, const GLuint*) \
 F(void, BindTexture, GLenum, GLuint) \
 F(void, TexParameteri, GLenum, GLenum, GLint) \
 F(void, PixelStorei, GLenum, GLint) \
 F(void, TexImage2D, GLenum, GLint, GLint, int, int, GLint, GLenum, GLenum, const void*) \
 F(void, TexSubImage2D, GLenum, GLint, GLint, GLint, int, int, GLenum, GLenum, const void*) \
 F(void, Viewport, GLint, GLint, int, int) \
 F(void, Disable, GLenum) \
 F(void, DrawArrays, GLenum, GLint, int) \
 F(void, ReadPixels, GLint, GLint, int, int, GLenum, GLenum, void*) \
 F(void, BindAttribLocation, GLuint, GLuint, const char*) \
 F(void, EnableVertexAttribArray, GLuint) \
 F(void, VertexAttribPointer, GLuint, GLint, GLenum, unsigned char, int, const void*)
struct GL {
#define DECLARE(ret, name, ...) ret (*name)(__VA_ARGS__);
    CK_GL(DECLARE)
#undef DECLARE
} gl{};
struct Aside { // OpenGL 3.0 or ARB_framebuffer_object; only where the picture is fetched
    void (*GenFramebuffers)(int, GLuint*);
    void (*DeleteFramebuffers)(int, const GLuint*);
    void (*BindFramebuffer)(GLenum, GLuint);
    void (*FramebufferTexture2D)(GLenum, GLenum, GLenum, GLuint, GLint);
    GLenum (*CheckFramebufferStatus)(GLenum);
} aside{};
bool fetched = false;
enum : GLenum { Framebuffer = 0x8D40, Color0 = 0x8CE0, Complete = 0x8CD5 };
enum : GLenum { Renderer = 0x1F01, Version = 0x1F02, MaxTexture = 0x0D33, Dither = 0x0BD0, Texture2D = 0x0DE1, MagFilter = 0x2800, MinFilter = 0x2801,
                Nearest = 0x2600, Rgba8 = 0x8058, Bgra = 0x80E1, UnsignedByte = 0x1401, Float = 0x1406, RowLength = 0x0CF2, Triangles = 4, ContextLost = 0x0507,
                Fragment = 0x8B30, Vertex = 0x8B31, Compiled = 0x8B81, Linked = 0x8B82 };
GLint boundsLoc = -1, fillLoc = -1, sizeLoc = -1, limit = 0;
std::string description;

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
    if (bounds.z > 0.0) p.y = bounds.z - 1.0 - p.y; // 0: the picture is fetched, first row first
    vec3 rgb = fillColor;
    if (p.x < bounds.x && p.y < bounds.y) {
        vec2 t = min(floor((p + 0.5) * (textureSize / bounds.xy)), textureSize - 1.0);
        rgb = texture2D(picture, (t + 0.5) / textureSize).rgb;
    }
    gl_FragColor = vec4(rgb, 1.0);
})";
constexpr float triangle[] = {-1.0f, -1.0f, 3.0f, -1.0f, -1.0f, 3.0f};

bool pipeline(std::string& why)
{
#define LOAD(ret, name, ...) if (!take(gl.name, way->proc("gl" #name))) { why = "missing gl" #name; return false; }
    CK_GL(LOAD)
#undef LOAD
    if (fetched && !(take(aside.GenFramebuffers, way->proc("glGenFramebuffers")) && take(aside.DeleteFramebuffers, way->proc("glDeleteFramebuffers")) &&
                     take(aside.BindFramebuffer, way->proc("glBindFramebuffer")) && take(aside.FramebufferTexture2D, way->proc("glFramebufferTexture2D")) &&
                     take(aside.CheckFramebufferStatus, way->proc("glCheckFramebufferStatus")))) {
        why = "no framebuffer objects";
        return false;
    }
    const char* version = reinterpret_cast<const char*>(gl.GetString(Version));
    char* rest = nullptr;
    const long major = version ? std::strtol(version, &rest, 10) : 0;
    const long minor = rest && *rest == '.' ? std::strtol(rest + 1, nullptr, 10) : 0;
    if (!version || major < 2 || (major == 2 && minor < 1)) {
        why = std::string("OpenGL ") + (version ? version : "?") + ", 2.1 needed";
        return false;
    }
    const GLuint p = gl.CreateProgram();
    char log[1024]{};
    GLint ok = 0;
    for (int i = 0; i < 2; ++i) {
        const GLuint shader = gl.CreateShader(i ? Fragment : Vertex);
        const char* source = i ? fs21 : vs21;
        gl.ShaderSource(shader, 1, &source, nullptr);
        gl.CompileShader(shader);
        gl.GetShaderiv(shader, Compiled, &ok);
        if (!ok) gl.GetShaderInfoLog(shader, 1024, nullptr, log);
        else gl.AttachShader(p, shader);
        gl.DeleteShader(shader);
        if (!ok) { why = std::string("GLSL 120 compile: ") + log; return false; }
    }
    gl.BindAttribLocation(p, 0, "position");
    gl.LinkProgram(p);
    gl.GetProgramiv(p, Linked, &ok);
    if (!ok) {
        gl.GetProgramInfoLog(p, 1024, nullptr, log);
        why = std::string("GLSL 120 link: ") + log;
        return false;
    }
    gl.UseProgram(p);
    boundsLoc = gl.GetUniformLocation(p, "bounds");
    fillLoc = gl.GetUniformLocation(p, "fillColor");
    sizeLoc = gl.GetUniformLocation(p, "textureSize");
    gl.Uniform1i(gl.GetUniformLocation(p, "picture"), 0);
    gl.EnableVertexAttribArray(0);
    gl.VertexAttribPointer(0, 2, Float, 0, 0, triangle);
    gl.Disable(Dither);
    gl.GetIntegerv(MaxTexture, &limit);
    if (boundsLoc < 0 || fillLoc < 0 || sizeLoc < 0 || limit <= 0 || gl.GetError()) { why = "OpenGL 2.1 initialization failed"; return false; }
    return true;
}
bool tryWay(Way* w, bool allowSoftware, std::string& why)
{
    way = w;
    bool ok = way->open(why) && pipeline(why);
    if (ok) {
        const auto text = [](GLenum what) { auto s = gl.GetString(what); return std::string(s ? reinterpret_cast<const char*>(s) : "?"); };
        const std::string name = text(Renderer);
        bool software = false;
        for (const char* s : {"llvmpipe", "softpipe", "Software Rasterizer", "swrast", "SwiftShader", "Microsoft Basic Render"})
            software = software || name.find(s) != std::string::npos;
        if (software && !allowSoftware) {
            why = "software OpenGL refused: " + name;
            ok = false;
        } else
            description = "OpenGL on " + name + " (" + way->name() + ", " + text(Version) + (fetched ? ", fetched)" : ")");
    }
    if (ok) {
        way->giveBack();
        return true;
    }
    way->giveBack();
    delete way;
    way = nullptr;
    gl = {};
    return false;
}

class View final : public Presenter {
public:
    View(Drawable w, Handle s) : window(w), surface(s) {}
    View(Drawable w, xcb_connection_t* c) : window(w), out(new x11::XPicture(c, xcb_window_t(w))) {}
    ~View() override
    {
        if (!way) return;
        Binding restore;
        if (way->current(nullptr)) {
            if (frame) aside.DeleteFramebuffers(1, &frame);
            if (canvas) gl.DeleteTextures(1, &canvas);
            if (texture) gl.DeleteTextures(1, &texture);
        }
        if (surface) way->close(surface);
        x.Sync(display, 0);
    }
    Result present(const Image& image, int w, int h, const Rect* dirty, int n, uint32_t fill) override
    {
        Drawable root = 0;
        int left = 0, top = 0;
        unsigned clientW = 0, clientH = 0, border = 0, depth = 0;
        if (!x.GetGeometry(display, window, &root, &left, &top, &clientW, &clientH, &border, &depth)) return Result::Failed;
        if (!clientW || !clientH || !image.pixels || image.width <= 0 || image.height <= 0) return Result::Ok;
        if (!detail::valid(image, w, h, dirty, n) || image.width > limit || image.height > limit) return Result::Failed;
        Binding restore;
        if (!way->current(surface)) return Result::DeviceLost;
        if (out && !beside(int(clientW), int(clientH))) return Result::Failed;
        if (!out && interval != (vsync() ? 1 : 0)) way->interval(interval = vsync() ? 1 : 0);
        if (!texture) gl.GenTextures(1, &texture);
        gl.BindTexture(Texture2D, texture);
        if (width != image.width || height != image.height) {
            width = image.width;
            height = image.height;
            gl.TexParameteri(Texture2D, MinFilter, Nearest);
            gl.TexParameteri(Texture2D, MagFilter, Nearest);
            gl.TexImage2D(Texture2D, 0, Rgba8, width, height, 0, Bgra, UnsignedByte, nullptr);
            n = -1;
        }
        const Rect all{0, 0, width, height};
        if (n < 0) { dirty = &all; n = 1; }
        gl.PixelStorei(RowLength, image.stride);
        for (int i = 0; i < n; ++i) {
            int a = dirty[i].x, b = dirty[i].y, c = dirty[i].w, d = dirty[i].h;
            if (detail::clip(image, a, b, c, d))
                gl.TexSubImage2D(Texture2D, 0, a, b, c, d, Bgra, UnsignedByte, image.pixels + size_t(b) * size_t(image.stride) + a);
        }
        gl.PixelStorei(RowLength, 0);
        gl.Viewport(0, 0, int(clientW), int(clientH));
        gl.Uniform3f(boundsLoc, float(w), float(h), out ? 0.0f : float(clientH));
        gl.Uniform2f(sizeLoc, float(width), float(height));
        auto channel = [](uint32_t v) { return float(v & 255u) / 255.0f; };
        gl.Uniform3f(fillLoc, channel(fill >> 16), channel(fill >> 8), channel(fill));
        gl.DrawArrays(Triangles, 0, 3);
        if (out) {
            gl.ReadPixels(0, 0, canvasW, canvasH, Bgra, UnsignedByte, back.data());
            aside.BindFramebuffer(Framebuffer, 0);
        }
        if (const GLenum error = gl.GetError()) {
            width = 0; // the next one sends all of it again
            return error == ContextLost ? Result::DeviceLost : Result::Failed;
        }
        if (out) {
            out->put(back.data(), canvasW, canvasH, int(depth), 0, 0, canvasW, canvasH);
            return Result::Ok;
        }
        complained = false;
        return way->swap(surface) && !complained ? Result::Ok : Result::Failed;
    }
private:
    bool beside(int w, int h) // the texture that is drawn into instead of the window
    {
        if (w > limit || h > limit) return false;
        if (!frame) {
            aside.GenFramebuffers(1, &frame);
            gl.GenTextures(1, &canvas);
        }
        aside.BindFramebuffer(Framebuffer, frame);
        if (w == canvasW && h == canvasH) return true;
        gl.BindTexture(Texture2D, canvas);
        gl.TexParameteri(Texture2D, MinFilter, Nearest);
        gl.TexParameteri(Texture2D, MagFilter, Nearest);
        gl.TexImage2D(Texture2D, 0, Rgba8, w, h, 0, Bgra, UnsignedByte, nullptr);
        aside.FramebufferTexture2D(Framebuffer, Color0, Texture2D, canvas, 0);
        if (aside.CheckFramebufferStatus(Framebuffer) != Complete) {
            aside.BindFramebuffer(Framebuffer, 0);
            canvasW = canvasH = 0;
            return false;
        }
        canvasW = w;
        canvasH = h;
        back.resize(size_t(w) * size_t(h));
        return true;
    }
    Drawable window;
    Handle surface = nullptr;
    std::unique_ptr<x11::XPicture> out; // set: the picture is fetched and put
    GLuint frame = 0, canvas = 0;
    int canvasW = 0, canvasH = 0;
    std::vector<uint32_t> back;
    GLuint texture = 0;
    int width = 0, height = 0, interval = -1;
};
} // namespace

void stop()
{
    delete way;
    way = nullptr;
    gl = {};
    description.clear();
    if (display) {
        if (hidden) x.DestroyWindow(display, hidden);
        x.CloseDisplay(display);
        x.SetErrorHandler(before);
    }
    display = nullptr;
    hidden = 0;
    before = nullptr;
    // libX11 stays: other libraries may have hooks in it
}

bool start(bool allowSoftware, std::string& why)
{
    if (!x.dll) {
        x.dll = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
        if (!x.dll) { why = "no libX11"; return false; }
#define LOAD(f) take(x.f, dlsym(x.dll, "X" #f))
        if (!(LOAD(OpenDisplay) && LOAD(CloseDisplay) && LOAD(DefaultScreen) && LOAD(RootWindow) && LOAD(DefaultVisual) && LOAD(VisualIDFromVisual) &&
              LOAD(CreateSimpleWindow) && LOAD(DestroyWindow) && LOAD(GetGeometry) && LOAD(Sync) && LOAD(Free) && LOAD(SetErrorHandler))) {
            why = "incomplete libX11";
            return false;
        }
#undef LOAD
    }
    const char* show = std::getenv("COWKIT_GL_SHOW");
    if (show && *show) fetched = std::strcmp(show, "fetch") == 0;
    else {
        xcb_connection_t* c = xcb_connect(nullptr, nullptr);
        fetched = !xcb_connection_has_error(c) && !x11::takesFromCard(c);
        xcb_disconnect(c);
    }
    display = x.OpenDisplay(nullptr);
    if (!display) { why = "no X display"; return false; }
    before = x.SetErrorHandler(onError);
    const int screen = x.DefaultScreen(display);
    visual = x.VisualIDFromVisual(x.DefaultVisual(display, screen));
    hidden = x.CreateSimpleWindow(display, x.RootWindow(display, screen), 0, 0, 1, 1, 0, 0, 0);
    x.Sync(display, 0);
    // both, unless one is named: a card behind either is better than the other's software
    const char* env = std::getenv("COWKIT_GL_ON");
    const std::string only = env ? env : "";
    std::string first, second;
    if (only != "glx" && tryWay(new Egl, false, first)) return true;
    if (only != "egl" && tryWay(new Glx, false, second)) return true;
    if (allowSoftware && ((only != "glx" && tryWay(new Egl, true, first)) || (only != "egl" && tryWay(new Glx, true, second)))) return true;
    why = (first.empty() ? "" : "EGL: " + first) + (first.empty() || second.empty() ? "" : "; ") + (second.empty() ? "" : "GLX: " + second);
    stop();
    return false;
}

const char* info() { return description.c_str(); }

Presenter* createPresenter(void* target, std::string& why)
{
    auto native = static_cast<const NativeXcb*>(target);
    if (!way || !native || !native->window || !native->connection) { why = "OpenGL needs a context and an X window"; return nullptr; }
    // the window was made on the program's own connection: it has to be at the server before ours asks for it
    if (auto c = static_cast<xcb_connection_t*>(native->connection))
        std::free(xcb_get_input_focus_reply(c, xcb_get_input_focus(c), nullptr));
    if (fetched) return new View(native->window, static_cast<xcb_connection_t*>(native->connection));
    complained = false;
    Handle s = way->surface(native->window);
    x.Sync(display, 0);
    if (!s || complained) { why = std::string("no ") + way->name() + " surface for the window"; return nullptr; }
    return new View(native->window, s);
}
} // namespace opengl
} // namespace win32rhi
