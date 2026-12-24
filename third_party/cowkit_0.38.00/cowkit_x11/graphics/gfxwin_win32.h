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
// gfxwin_win32.h -- CowKit 0.37.35.08, requested by Forrest Cowcat: what gfxhud.h needs of Windows, for the
// two kinds of windows CowKit shows a picture in (cowkit_x11's top-level windows, cowkit_motif's
// XmDrawingArea): the display's HDR, a tick at every screen refresh, the floating window.
#ifndef COWKIT_X11_GRAPHICS_GFXWIN_WIN32_H
#define COWKIT_X11_GRAPHICS_GFXWIN_WIN32_H

#include <memory>
#include <string>
#include <vector>

#include "gfxhud.h"
#include "gfxscene.h"

struct HWND__;

namespace cowkit::graphics {

typedef ::HWND__* Hwnd;

// The display the window is on: HDR on (Windows' "Use HDR": an HDR10 output), the white of the rest of the
// screen and the display's peak, both in units of 80 nits.  Asked anew when 3 seconds old, by a thread of its own
// (0.37.35.09: asking takes long enough to be felt): the answer is for the next call.
// COWKIT_GRAPHICS_TEST_HDR=<white>,<peak>: as if (tests).
struct DisplayHdr {
    bool on = false;
    float sdrWhite = 1.0f, peak = 1.0f;
};
// [patched] CowKit 0.37.40.00, requested by Forrest Cowcat (2026-12-23 16:25: "修复以nestopia这边为准"): how bright a picture's
// colours go with HDR on -- the display's peak, but at most kMaxHdrBoost times SDR white, and at least SDR white.
// Nestopia's finding on a real display (Nestopia Qt 1.540.81, 0.37.35.55.04's RhiHdrQt::fPicturePeak): on a TV that
// says 1499 nits the bright parts were blown out, the saturated colours six times as bright as white; 2 x looked
// best.  displayHdr() gives this as `peak` for a real display (0.37.35.08 - 0.37.39 gave the display's own peak);
// COWKIT_GRAPHICS_TEST_HDR's two numbers are taken as they are.
const float kMaxHdrBoost = 2.0f;
inline float picturePeak(float sdrWhite, float displayPeak)
{
    const float most = sdrWhite * kMaxHdrBoost;
    return displayPeak < sdrWhite ? sdrWhite : displayPeak > most ? most : displayPeak;
}
DisplayHdr displayHdr(Hwnd);

// 0.37.35.20: the windows' title bars: dark, and on Windows 11 in these colours (0xRRGGBB); not dark: Windows'
// own.  Nothing is touched until setTitleColors() was called once; titleBar() then does one window.
void setTitleColors(bool dark, uint32_t caption, uint32_t text);
void titleBar(Hwnd);
// why a window has no HDR, for the notice; capable: the graphics API in use can
std::string whyNoHdr(bool capable, const std::string& api, const DisplayHdr&);

// Refresh: tickMessage() is posted to the window once per screen refresh (options().vsync), or as often as
// the window takes it; the next one only after tickTaken().  Slow (0.37.35.09): sent twice a second, when the
// program has nothing else to do.  Call it in the window's thread.
enum class Tick { Off, Slow, Refresh };
unsigned tickMessage();
void tick(Hwnd, Tick);
void tickTaken(Hwnd);

// One window's pictures with their displays on them.
class WindowGraphics {
public:
    explicit WindowGraphics(Hwnd);
    ~WindowGraphics();

    // Before a present.  api: how the window is shown ("Direct3D 11", "GDI"); hdrCapable: it can do HDR.
    // false: nothing to lay over the picture, show it as it is (and hdr() is off).  true: show pixels()
    // (width as given, no padding), of which changed() differ, or everything if all().
    bool prepare(const std::vector<Placed>& views, const std::string& api, bool hdrCapable, const uint32_t* pixels,
                 int w, int h, int stride, const Rect* dirty, int n);
    // 0.37.35.10: the same for pictures drawn by the graphics card, scenes[i] being views[i]'s: frame gets
    // what to draw.  Below them is the image itself: pixels(), or nullptr if covered says that they cover it.
    // false: one of them can not be drawn so (nullptr, or Scene::ok() is false); use prepare().
    bool prepareDrawn(const std::vector<Placed>& views, const std::vector<const Scene*>& scenes, const std::string& api,
                      bool hdrCapable, bool covered, const uint32_t* pixels, int w, int h, int stride, const Rect* dirty, int n,
                      GpuFrame& frame);
    const uint32_t* pixels() const { return pixels_; }
    const std::vector<Rect>& changed() const { return composer_.changed(); }
    bool all() const { return bare_ || composer_.all(); }
    const DisplayHdr& hdr() const { return hdr_; }      // on: present in HDR, top bytes as in gfxhud.h
    // after it was shown: counts the frame if the program drew it, asks for the next one while something moves
    void presented(const std::vector<Placed>& views, bool drawn);
    void failed() { composer_.reset(); }                // the picture has to be shown whole next time

private:
    Hwnd hwnd_;
    Composer composer_;
    DisplayHdr hdr_, display_;
    unsigned long asked_ = 0;
    bool composed_ = false, drawn_ = false, bare_ = false;
    bool ask(const std::vector<Placed>& views, const std::string& api, bool capable);
    Tick ticking_ = Tick::Off;
    const uint32_t* pixels_ = nullptr;
};

// the display floating in a small window of its own over the program's (owner: any of its windows)
class FloatWindow {
public:
    FloatWindow(View&, Hwnd owner);                      // in its owner's top left corner
    FloatWindow(View&, Hwnd owner, int screenX, int screenY);
    ~FloatWindow();
    void refresh();              // the numbers again (call it with the view's frames); shown if it was hidden
    void hide();                 // while the view's own window is not to be seen
    std::function<void(int screenX, int screenY)> onMenu;   // instead of menuHook()
    struct Impl;
private:
    std::unique_ptr<Impl> d;
};
// the display's text in Windows' message font, anti-aliased (for setTextPainter)
TextPainter& windowsTextPainter();

// sets the view's onFloat and onMenu for a view shown at `at` (client pixels, scale screen pixels each) of
// the window; the FloatWindow is kept in `slot`
void connectView(View&, Hwnd, std::unique_ptr<FloatWindow>& slot, std::function<Rect()> at, double scale);

}  // namespace cowkit::graphics

#endif
