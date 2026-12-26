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
// win32rhi.h -- [patched] CowKit 0.37.18 (tier 3a-R1), requested by Forrest Cowcat.
// Win32RHI's interface.  Plain C++ and <cstdint> only: no Windows, Qt or X headers here (a window is a
// void* HWND), so anything may include it.  R1 / R2 cover what tier 3a needs first: presenting a CPU
// image on a window -- one device for the program, one presenter per window, the image's changed
// parts uploaded, shown scaled by nearest neighbour.  Drawing on the GPU (tier 3d) comes later and adds
// to this interface; it does not change it.
#ifndef COWKIT_WIN32RHI_H
#define COWKIT_WIN32RHI_H

#include <cstdint>
#include <string>
#include <vector>

namespace win32rhi {

// the GPU APIs Win32RHI has (or will have); key() is the short name settings and environment variables use
enum class Api { None, D3D11, D3D12, D3D9, OpenGL, Vulkan, Metal, OpenGLES };
// Windows keys: d3d11, d3d12, d3d9, opengl, vulkan, gles. macOS: metal. Linux: vulkan.
// An unavailable backend has no key. Unknown keys resolve to None.
const char* key(Api);
const char* displayName(Api);
Api apiOfKey(const std::string& key);

// a CPU picture: 32 bits a pixel, 0x00RRGGBB in the low 24 bits (the top byte is not looked at -- but see Look), rows top
// to bottom, `stride` pixels from one row to the next -- the layout of a 32-bit top-down BI_RGB DIB
struct Image {
    const uint32_t* pixels = nullptr;
    int width = 0, height = 0, stride = 0;
};
struct Rect { int x, y, w, h; };   // image pixels

// ---- [patched] CowKit 0.37.38, requested by Forrest Cowcat (2026-12-22 20:51, Consed's Win32 GUI: "HDR、MSAA 4x、FXAA"):
// the look of the last step.  The picture is still drawn on the CPU (GDI, X); what a presenter does with it on the
// way to the screen.  Everything off (the default) is 0.37.37 exactly: no pixel differs, the top byte is not looked at.
//   hdr   on a display whose HDR is on (Windows: Settings > System > Display > "Use HDR"): the swap chain turns to
//         scRGB (16-bit float, 1.0 = 80 nits); neutral colours are shown at the display's SDR white -- as Windows
//         shows every other window --, saturated ones brighter, up to 1.5 times that, never above the display's
//         peak.  On a display whose HDR is off nothing changes (the presenter asks again when refreshHdr() is called).
//   fxaa  edges smoothed after the picture is drawn (traces, slanted lines); pixels marked MarkSharp, and their
//         neighbours, stay as drawn (text gets grainy otherwise).
// supports(): this build has it and the started API can do it (0.37.38: Direct3D 11; the others say no).
struct Look {
    bool hdr = false;
    bool fxaa = false;
    // tests, and a display nobody can ask: testWhite > 0 -- the display is taken to have HDR on, with this SDR
    // white and this peak (nits); the system is not asked
    float testWhite = 0.0f, testPeak = 0.0f;
    float boost = 1.5f;       // hdr: saturated colours go up to boost x SDR white (and never above the peak)
    bool keepFrame = false;   // tests: each present keeps what it drew (Presenter::lastFrame)
};
// marks in a pixel's top byte; looked at only while the Look has hdr or fxaa (the caller sets them then)
const uint32_t MarkUi = 0x01000000u;      // hdr: this pixel stays at SDR white whatever its colour (a legend, an overlay)
const uint32_t MarkSharp = 0x02000000u;   // fxaa: this pixel is left as drawn, and so are the eight around it
enum class Feature { Hdr, Fxaa };
bool compiledWith(Feature);     // in this build at all (COWKIT_WIN32RHI_HDR=0 leaves HDR out)
bool supports(Feature);         // and the started API has it
void setLook(const Look&);      // for every presenter, from its next present
const Look& look();

// what a presenter found about HDR on its window's display
struct HdrState {
    bool on = false;            // the picture goes out as HDR now
    float white = 0.0f;         // the display's SDR white, nits
    float peak = 0.0f;          // its peak, nits
    std::string why;            // when not on: the reason, one line
};

// The program's one device.  start(): make it for `api`; false: not possible here (the reason in
// `why`), nothing is left behind.  allowSoftware: also a software adapter (Microsoft Basic Render
// Driver / WARP) -- normally refused, the CPU path is better than an emulated GPU.
// started(): what is running (None: nothing).  info(): one line, "Direct3D 11 on <adapter>".
bool start(Api api, bool allowSoftware, std::string& why);
void stop();                       // every Presenter must be gone first
Api started();
const char* info();

// 0.37.35.55.06 (requested by Forrest Cowcat: Nestopia's Qt + Win32RHI build felt a little laggy, "有一丝卡顿"):
// wait for the screen's vertical blank when a Presenter shows a picture, so each frame is shown whole and the
// frames come out evenly.  false (the default, as before): show it at once (a tear is possible).  Read at every
// present: D3D11 / D3D12 Present(1, 0); D3D9 the window's swap chain is made again with D3DPRESENT_INTERVAL_ONE;
// OpenGL and OpenGL ES swap interval 1.  Vulkan always waits (FIFO), whatever this says; Metal is the system's.
void setVsync(bool wait);
bool vsync();

// how a present went
enum class Result {
    Ok,
    DeviceLost,   // the GPU went away (driver update, TDR, adapter removed): stop(), start() again, new presenters
    Failed        // something else; the caller shows the picture another way
};

// [patched] 0.37.35.08, requested by Forrest Cowcat (HDR, as his Qt port of Consed's): how bright a
// presenter's window is.  In units of 80 nits, as Windows' scRGB: sdrWhite is the white of the rest of the
// screen, peak the brightest the display goes.
struct Hdr {
    bool on = false;
    float sdrWhite = 1.0f, peak = 1.0f;
};

// [patched] 0.37.35.10, requested by Forrest Cowcat ("gpu 直画"): shapes for the graphics card to draw (tier
// 3d's beginning).  A picture made of triangles, drawn with `samples` samples a pixel (1: no anti-aliasing) on
// black, laid on the CPU picture at `at`.
struct Vertex {
    float x, y;             // pixels of the drawing; a pixel's centre is at 1/2
    float u, v;             // u < 0: plain colour; else a texel: of the atlas (how much of the colour), or of the batch's picture
    uint8_t rgba[4];
    int16_t clip[4];        // seen within x0, y0, x1, y1 only
};
struct Picture {            // 32 bits a pixel, 0xAARRGGBB, w a row, multiplied by alpha where that counts
    uint64_t id = 0;        // the same id: the same pixels; kept on the card while in use
    const uint32_t* pixels = nullptr;
    int w = 0, h = 0;
};
struct Batch {
    int first = 0, count = 0;       // vertices
    int picture = -1;               // of Drawing::pictures; -1: colours and the atlas
    bool invert = false;            // d (1 - c) + c (1 - d) instead of c
};
struct Atlas {              // one byte a texel
    const uint8_t* texels = nullptr;
    int w = 0, h = 0;
    unsigned epoch = 0;             // another one: all of it is new
    const Rect* added = nullptr;    // what was put in since the epoch began, in order
    int nAdded = 0;
};
struct Drawing {
    Rect at{0, 0, 0, 0};            // where, image pixels
    int w = 0, h = 0;               // its own size; its top left is at at.x, at.y
    const void* key = nullptr;      // whose: the card keeps the last one drawn for each key
    bool fresh = true;              // changed since the last present
    bool bright = false;            // HDR: as an image's top byte of 255
    const Vertex* vertices = nullptr;
    int nVertices = 0;
    const Batch* batches = nullptr;
    int nBatches = 0;
    const Picture* pictures = nullptr;
    int nPictures = 0;
};
struct Sprite {             // a picture with alpha over everything, at x, y; seen within clip
    Picture picture;
    int x = 0, y = 0;
    Rect clip{0, 0, 0, 0};
};
struct Drawn {
    const Drawing* drawings = nullptr;
    int nDrawings = 0;
    const Sprite* sprites = nullptr;
    int nSprites = 0;
    Atlas atlas;
    int samples = 1;                // the most there are up to this
};

// [patched] CowKit 0.37.46, requested by Forrest Cowcat: Linux.  The window for createPresenter(): a NativeXcb*,
// copied, connection: xcb_connection_t* (void* here, so that no X header is needed).
struct NativeXcb {
    void* connection = nullptr;
    uint32_t window = 0;
};
// Windows uses HWND. On macOS pass a CAMetalLayer* as (__bridge void*), sized in pixels.
// Destroy every Presenter before its window and before stop().
class Presenter {
public:
    virtual ~Presenter() {}
    // Show `img` in the window's client area: drawn at (0, 0), stretched by nearest neighbour to
    // dstW x dstH client pixels (dstW = the image width times the screen scale, rounded); the client
    // area beyond it filled with `fill` (0xRRGGBB).  dirty: the image rectangles changed since the last
    // present (only they are uploaded); n < 0: all of it changed.  The client size is read from the
    // window each time; a change resizes the swap chain.
    virtual Result present(const Image& img, int dstW, int dstH, const Rect* dirty, int n, uint32_t fill) = 0;
    // ---- two ways to HDR, from two lines of work, both kept in 0.37.39.00 (CHANGES.md): setHdr() -- the caller knows
    // what the display does and says it per presenter (0.37.35.08, the XEphem line; cowkit_x11's graphics/ and
    // cowkit_motif's XPresenter use it); the Look -- set once for all presenters, each asks its own display
    // (0.37.38, Consed's Win32 GUI).  A presenter whose caller switched setHdr on does not follow the Look.
    // The image's top byte means different things in the two: read each one's lines.
    // [patched] 0.37.35.08: HDR from the next present on (all of the image again then).  While on, the image's
    // top byte counts: 255, a pixel brighter the more saturated its colour is, up to the peak (black stays
    // black; white and grays at sdrWhite); 0, a pixel as on the rest of the screen.  false: this API or
    // this window can not; it goes on as before.  Direct3D 11 and 12 can (Windows 10 1703 and later).
    virtual bool setHdr(const Hdr& h) { return !h.on; }
    // [patched] 0.37.35.10: present() with drawings and sprites on the image.  img.pixels may be null when a
    // drawing covers all of it.  Only where canDraw() (Direct3D 11 so far); maxSamples(): 1, 2, 4 or 8.
    virtual bool canDraw() const { return false; }
    virtual int maxSamples() const { return 1; }
    virtual Result presentDrawn(const Image&, int, int, const Rect*, int, uint32_t, const Drawn&) { return Result::Failed; }
    // [patched] CowKit 0.37.38, requested by Forrest Cowcat.  HDR as of the last present or refreshHdr().
    virtual HdrState hdrState() const { return HdrState(); }
    // Ask the window's display again (HDR switched on or off in Windows, the window moved to another display, the
    // SDR white slider moved).  true: something changed -- present again.  Cheap enough for every few seconds;
    // the presenter itself asks only at its first present and after setLook().
    virtual bool refreshHdr() { return false; }
    // Look::keepFrame: the last present's picture as it went to the swap chain, RGBA floats, rows top to bottom
    // (8-bit targets: value / 255; scRGB: the linear values).  false: nothing kept.
    virtual bool lastFrame(std::vector<float>& rgba, int& w, int& h) const { (void)rgba; (void)w; (void)h; return false; }
};
Presenter* createPresenter(void* hwnd, std::string& why);   // nullptr: not possible (why says)

}  // namespace win32rhi

#endif
