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
// gfxhud.h -- CowKit 0.37.35.08, requested by Forrest Cowcat ("consed 带的那些 graphic options hdr
// hud 都加上 motif 和 win32 两边都加").
//
// What lies over a picture on its way to the screen.  The picture itself (an X window's surface, an
// XCanvas) is never touched: Composer copies it and lays over each View what Consed's drawing areas have:
//  - the performance display: graphics API, HDR on / off, frames per second, 1% low, the GPU's load.
//    Its triangle: purple shown (a click hides it), yellow hidden (a click shows it), a double
//    click floats it in a small window of its own (then green there, gray here), a right click
//    opens the menu.  An arrow at its left edge (while the mouse is there) folds it to one column, the
//    right one, and opens it again (0.37.35.09; as Consed's);
//  - the HDR switch: the bottom left and top right corners, green on, gray off; without HDR a click
//    says why, on a small panel at the mouse;
//  - their shadows.
// The display never asks for pictures (0.37.35.09; it did at every screen refresh, and the windows lagged): it counts
// those the program shows, and puts its numbers up twice a second with them; without any for a second it
// says "idle".  Only the short animations run at the screen's refresh.  With nothing switched on, Composer is not used
// and the picture goes to the screen as before.
//
// Portable C++17; a View belongs to the thread of its window.
#ifndef COWKIT_X11_GRAPHICS_GFXHUD_H
#define COWKIT_X11_GRAPHICS_GFXHUD_H

#include <cstdint>
#include <deque>
#include <functional>
#include <string>
#include <vector>

namespace cowkit::graphics {

struct Rect { int x = 0, y = 0, w = 0, h = 0; };

// ---- the options (one set for the program)
struct Options {
    std::string api;        // for the next start: "" automatic, "off", "d3d11", "d3d12", "opengl", ...
    bool hud = false;       // the performance display
    bool hdrSwitch = false; // the HDR switch is there
    bool hdr = true;        // HDR where the display has it
    bool shadows = true;
    bool vsync = true;      // one frame per screen refresh; off: as many as it can
    bool gpu = false;       // 0.37.35.10: the graphics card draws the pictures' shapes (gfxscene.h), where it can
    int msaa = 4;           // ... with so many samples a pixel, 0: none
};
const Options& options();
// Options by name, as a program keeps them: api, hud, hdrswitch, hdr, shadows, vsync ("on" / "off"),
// draw ("cpu" / "gpu"), msaa ("off", "2", "4", "8").
// The environment wins at the start: COWKIT_GRAPHICS_HUD, _HDRSWITCH, _HDR,
// _SHADOWS, _VSYNC, _DRAW, _MSAA.  false: no such name.
bool setOption(const std::string& name, const std::string& value);
std::string option(const std::string& name);
bool optionFromEnvironment(const std::string& name);
// called after an option was changed by a menu or a click (to keep it), not by setOption
void setKeeper(std::function<void(const std::string& name, const std::string& value)>);
// as setOption, and tells the keeper
void changeOption(const std::string& name, const std::string& value);
const char* productName();               // in the notices; "This program" until set
void setProductName(const std::string&);
// 0.37.35.10: whether the way pictures reach the screen here can draw shapes (said by who presents); without it
// Options::gpu changes nothing.  Until said: maybe.
void setGpuCapable(bool);
bool gpuCapable();
// [patched] 0.37.43.00, requested by Forrest Cowcat (2026-12-23 22:43 "motif的hud写了吗？"): the same for options().vsync (said by who presents)
void setVsyncCapable(bool);
bool vsyncCapable();

// ---- text.  Without a painter: X's 7x13 fonts
struct TextPainter {
    virtual ~TextPainter() {}
    virtual int ascent(bool bold) = 0;
    virtual int height(bool bold) = 0;
    virtual int width(const std::string& text, bool bold) = 0;
    // coverage 0..255 into mask (w x h), the text's left end at x, its baseline at y
    virtual void draw(std::vector<uint8_t>& mask, int w, int h, int x, int y, const std::string& text, bool bold) = 0;
};
void setTextPainter(TextPainter*);       // kept by the caller; nullptr: the 7x13 fonts again
// 0.37.35.19: the display's colours, 0xRRGGBB: the API and HDR (also the arrow, and the triangle while the
// display is hidden), the frame rates, the GPU; without this they are yellow, green and orange
void setTextColors(uint32_t api, uint32_t rates, uint32_t gpu);

// a small picture: 0xAARRGGBB, premultiplied
struct Image {
    int w = 0, h = 0;
    std::vector<uint32_t> px;
    void reset(int width, int height, uint32_t fill = 0);
};

// ---- one picture with the display on it (a drawing area)
class View {
public:
    enum Mode { Shown, Hidden, Floating };
    enum Place { TopRight, TopCenter, BottomRight, Spot };   // where the performance display is (0.37.43.00: BottomRight, Spot)

    View();
    ~View();
    View(const View&) = delete;
    View& operator=(const View&) = delete;

    // the window's side
    std::function<void()> onFrame;               // something changed: present again
    std::function<void(int x, int y)> onMenu;    // the menu, at this place of the view
    std::function<void(bool)> onFloat;           // open / close the floating window

    void setSize(int w, int h);
    void setPlace(Place);
    // [patched] 0.37.43.00, requested by Forrest Cowcat (2026-12-23 23:23 "aligned reads 窗口里的hud qt6版放的位置 motif版不能放吗？"): two lines
    // without a plate in a place the program keeps for them, as Consed's Aligned Reads (rhiPerfOverlay_qt.cpp,
    // setPlacement): at in the view; baseline2: the lower line's baseline, last2: where it may begin; their colours
    void setSpot(const Rect& at, int baseline2, int last2, uint32_t rgb1, uint32_t rgb2);
    void setApi(const std::string&);             // "Direct3D 11", "GDI" ...
    // CowKit 0.38.12, requested by Forrest Cowcat (Nestopia on Linux: "你还是把hud带上吧 容易看"): lines of the program's own under
    // the display, on a plate as its; shown and hidden with it.  Changed ones appear with the next numbers
    void setNotes(const std::vector<std::string>&);
    // the window can show HDR now; why it can not (a sentence or two)
    void setHdrState(bool possible, const std::string& whyNot);
    bool hdrWanted() const;                      // the switch is on and options().hdrSwitch

    bool visible() const;                        // anything to lay over the picture
    bool running() const;                        // wants a frame at every screen refresh: an animation
    bool ticking() const;                        // wants one now and then, for its numbers
    void frame(bool drawn = true);               // one was presented (drawn: the program's picture had changed, it is
                                                 // counted); moves the animations on

    // the mouse, in the view; true: it was for the display, not for the picture
    bool press(int button, int x, int y);
    bool release(int button, int x, int y);
    bool motion(int x, int y);
    void leave();
    bool hovering() const { return hoverPerf_ || hoverHdr_ || hoverArrow_; }   // on a triangle: a hand for the pointer
    void hideOrShow();                           // the menu's items
    void floatOrDock();
    void narrowOrWiden();                        // one column, or both
    bool narrow() const { return narrow_; }
    void clickHdr(int x, int y);
    Mode mode() const { return mode_; }
    bool hdrOn() const;                          // HDR is what it shows now
    bool hdrPossible() const { return hdrPossible_; }   // [patched] 0.37.43.00: ... or could

    // the floating window's picture; its triangle, its arrow
    const Image& floatImage();
    bool onFloatTriangle(int x, int y) const;
    void setFloatHover(bool);
    bool onFloatArrow(int x, int y) const;
    void setFloatArrow(bool);

    // what to lay over the picture; a layer whose serial is as before has not changed
    struct Layer { const Image* image; int x, y; unsigned serial; };
    void layers(std::vector<Layer>&);

private:
    struct Part { Image image; int x = 0, y = 0; unsigned serial = 0; bool there = false; };
    void place(Part&, Image&&, int x, int y);
    void remake();
    void remakeContent();
    void remakeCorners();
    void remakeNotice();
    void remakePerf();
    void remakeNotes();
    void wake();
    void setMode(Mode, int x, int y);
    bool inPerfTriangle(int x, int y) const;
    bool inPerf(int x, int y) const;
    bool inArrow(int x, int y) const;
    double narrowness() const;                   // 0 both columns .. 1 one
    void drawContent(Image&, bool arrow, bool spot) const;
    bool inHdrCorner(int x, int y) const;
    int hdrLeg() const;
    int perfLeg() const;
    int64_t now() const;

    int w_ = 0, h_ = 0;
    Place place_ = TopRight;
    Rect spot_;                                  // 0.37.43.00: setSpot
    int spotBase2_ = 0, spotLast2_ = 0;
    uint32_t spotRgb1_ = 0, spotRgb2_ = 0;
    std::string api_, whyNoHdr_;
    bool hdrPossible_ = false, hdrUser_ = true;
    Mode mode_ = Shown, from_ = Shown;
    bool optHud_ = false;
    unsigned generation_ = 0;
    std::deque<int64_t> frames_;                 // the times of the last 10 seconds' frames, ns
    int64_t contentTime_ = -1;
    int64_t modeStart_ = -1, hdrStart_ = -1, narrowStart_ = -1;   // animations
    bool narrow_ = false, idle_ = true;
    std::string sApi_, sFps_, sLow_, sGpu_;      // what it says
    int plateX_ = 0, arrowRoom_ = 0;             // in content_: where the plate starts now, and the arrow's room before it
    int plateTo_ = 0;                            // ... and where it goes
    int64_t clickTime_ = -1;                     // a click on the triangle, waiting for a second one
    int clickX_ = 0, clickY_ = 0, modeX_ = 0, modeY_ = 0;
    int taken_ = 0;                              // the button whose press was the display's
    bool hoverPerf_ = false, hoverHdr_ = false, hoverFloat_ = false, hoverArrow_ = false, floatArrow_ = false;
    int64_t noticeStart_ = -1;
    int noticeX_ = 0, noticeY_ = 0;
    std::string noticeText_;
    Image content_, float_;
    bool dirty_ = true;
    std::vector<std::string> notes_;
    Part note_;
    Part perf_, cornerBL_, cornerTR_, notice_;
};

// called for every live View (the options changed)
void allViews(const std::function<void(View&)>&);
// what a right click on the display does: the program's (or cowkit_motif's) menu, at these screen pixels
std::function<void(View&, int screenX, int screenY)>& menuHook();

// ---- the picture with everything on it
struct Placed { View* view; Rect at; };          // where a view is in the picture
class Composer {
public:
    // pixels: w x h, stride pixels a row, 0x00RRGGBB; dirty: what changed since the last call, n < 0:
    // all of it.  hdr: a top byte of 255 marks what may shine brighter than the screen's white (the views'
    // own pixels), 0 what stays at it.  The answer: w x h pixels, no padding, until the next call; changed():
    // the parts that differ from the last answer (all(): everything).
    const uint32_t* compose(const uint32_t* pixels, int w, int h, int stride, const Rect* dirty, int n,
                            const std::vector<Placed>& views, bool hdr);
    const std::vector<Rect>& changed() const { return changed_; }
    bool all() const { return all_; }
    void reset() { w_ = h_ = 0; }

private:
    struct Shown { const View* view; Rect at; std::vector<unsigned> serials; std::vector<Rect> rects; };
    void copy(const uint32_t* px, int stride, Rect r, const std::vector<Placed>& views, bool hdr);
    std::vector<uint32_t> out_;
    std::vector<Rect> changed_;
    std::vector<Shown> shown_;
    int w_ = 0, h_ = 0;
    bool all_ = true, hdr_ = false;
};

// ---- gfxload.cpp: the GPU's load in percent, -1 when not known; the first call starts measuring
int gpuLoad();

}  // namespace cowkit::graphics

#endif
