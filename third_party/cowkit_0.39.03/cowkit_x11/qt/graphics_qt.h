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
// graphics_qt.h -- CowKit 0.37.35.08, requested by Forrest Cowcat: the graphics options (graphics/gfxhud.h) for the Qt
// backend's windows, as graphics/gfxwin_win32.h is for Win32 windows.  Only Qt headers here.
#ifndef COWKIT_X11_QT_GRAPHICS_QT_H
#define COWKIT_X11_QT_GRAPHICS_QT_H

#include <QImage>
#include <QRegion>

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "../graphics/gfxhud.h"
#include "../graphics/gfxscene.h"

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QWindow;
class QWidget;
QT_END_NAMESPACE

namespace cowx11 {
namespace be {

// [patched] 0.37.43.00, requested by Forrest Cowcat (2026-12-23 22:43 "motif的hud写了吗？"): with X windows that are QWidgets (backend_widget_qt.cpp,
// COWKIT_X11_QT_WIDGET) the same, the small window of its own a QWidget too
#ifdef COWKIT_X11_QT_WIDGET
typedef QWidget GraphicsHostQt;
#else
typedef QWindow GraphicsHostQt;
#endif

// One window's pictures with their displays on them.
class WindowGraphicsQt {
public:
    WindowGraphicsQt(GraphicsHostQt*, std::function<void()> again);   // again: present now, a frame is due
    ~WindowGraphicsQt();
    WindowGraphicsQt(const WindowGraphicsQt&) = delete;
    WindowGraphicsQt& operator=(const WindowGraphicsQt&) = delete;

    // Before a present.  api: how the window is shown; hdrCapable: it can do HDR.  false: show img as it is.
    // true: show picture(), of which changed() differs.
    bool prepare(const std::vector<cowkit::graphics::Placed>&, const std::string& api, bool hdrCapable, const QImage& img,
                 const QRegion& region);
    // 0.37.35.17: the same for pictures drawn by the graphics card (as gfxwin_win32.h's prepareDrawn): scenes[i] is
    // views[i]'s, frame gets what to draw on picture().  false: not possible, use prepare()
    bool prepareDrawn(const std::vector<cowkit::graphics::Placed>&, const std::vector<const cowkit::graphics::Scene*>&,
                      const std::string& api, bool hdrCapable, const QImage& img, const QRegion& region,
                      cowkit::graphics::GpuFrame& frame);
    QImage picture() const;
    QRegion changed() const;
    bool hdr() const { return hdr_; }
    float sdrWhite() const { return white_; }
    float peak() const { return peak_; }
    void presented(const std::vector<cowkit::graphics::Placed>&, bool drawn);   // drawn: the X picture had changed
    void failed() { composer_.reset(); }
    void openFloat(cowkit::graphics::View*, int x, int y);
    void closeFloat(cowkit::graphics::View*);
    void hideFloats();

private:
    class Float;
    class Pacer;
    GraphicsHostQt* window_;
    std::function<void()> again_;
    cowkit::graphics::Composer composer_;
    const uint32_t* pixels_ = nullptr;
    int w_ = 0, h_ = 0;
    bool composed_ = false, drawn_ = false, hdr_ = false;
    void ask(const std::vector<cowkit::graphics::Placed>&, const std::string& api, bool capable, bool& any);
    float white_ = 1.0f, peak_ = 1.0f;
    std::vector<Float*> floats_;
};

}  // namespace be
}  // namespace cowx11

#endif
