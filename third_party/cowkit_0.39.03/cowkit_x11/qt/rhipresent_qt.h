/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; a Win32 one is planned).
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
// rhipresent_qt.h -- CowKit 0.37.7 (Consed 29 Motif line, tier 3b-M6, requested by Forrest Cowcat):
// how a top-level window's finished X picture (its QImage surface) gets onto the screen.
//
// Two ways, the same pixels (Forrest 2026-12-17 22:27-22:30: "CPU 画图的是必选项 ... rhi 是个
// optional 选项 ... 编译好的程序 程序优先运行 rhi 这条路"):
//   QPainter (always built): the window's QBackingStore, as QRasterWindow does;
//   QRhi (built with COWKIT_X11_RHI, the default since 0.37.7): the picture as a texture on one quad,
//     nearest sampling, through Direct3D 11 / 12, Vulkan, OpenGL or Metal.  Used when built and it
//     works; otherwise, and on request, QPainter.
// X drawing itself is QPainter into the QImage in both cases (XGetImage and xdifftest read the
// QImage); only presenting differs.  Decided once, before the first window: environment variable
//   COWKIT_X11_RHI = auto (default) | off | d3d11 | d3d12 | vulkan | opengl | metal
//   COWKIT_X11_RHI_SOFTWARE = 1   also take a software renderer (WARP, llvmpipe: tests without a GPU)
// [patched] 0.37.20, requested by Forrest Cowcat (the same rules as 3a's Win32RHI): forced = that API alone; the menu's
// choice, then the others; automatic = the platform's default, then the others; none: QPainter.  While
// running: a lost device is made again (at most 3 times), any other failure -> QPainter for every window.
//   COWKIT_X11_RHI_TEST_LOSE / _FAIL = n, COWKIT_X11_RHI_TEST_REFUSE = <api>: tests only
// Windows that bypass the window manager (menus, tool tips) always use QPainter: they come and go
// often and are small.  Only Qt headers here.
#ifndef COWKIT_X11_QT_RHIPRESENT_QT_H
#define COWKIT_X11_QT_RHIPRESENT_QT_H

#include <QImage>
#include <QRegion>
#include <QSurface>

#include <string>

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QWindow;
QT_END_NAMESPACE
namespace win32rhi { struct Drawn; }   // ../../win32rhi/win32rhi.h

namespace cowx11 {
namespace be {

// decided once (the first call): should normal top-level windows present through QRhi?
bool rhiPresenting();
// [patched] 0.37.20, requested by Forrest Cowcat: called when QRhi stops while the program runs (a failure, or a
// lost device that could not be made again): every window must go on with QPainter
void setRhiStoppedHandler(void (*f)());
// [patched] 0.37.42.00, requested by Forrest Cowcat: X windows as QWidgets (backend_widget_qt.cpp): Qt Widgets told to use the
// graphics API chosen here.  Once, after the application object is there and before its first window
void rhiForWidgets();
// the surface type such a window must have before it is created, and what it needs set on it
QSurface::SurfaceType rhiSurfaceType();
void rhiPrepareWindow(QWindow* w);
// one line: "QRhi: Direct3D 11 on <device>" or "QPainter (<why>)"; for logs and tests
const char* presentInfo();
// (0.37.10) the program's saved choice (see cowkit_x11.h, CowkitX11SetSettings)
void setSettings(const char* organization, const char* application);
std::string savedPresenter();
void setSavedPresenter(const char* key);
const char* presenterKeys();
// [patched] 0.37.35.08, requested by Forrest Cowcat: before the first window -- the program's own choice instead of the saved one
void preferPresenter(const char* key);
std::string rhiApiName();      // "Direct3D 11" ...: what QRhi runs on
bool rhiCanHdr();              // Direct3D 11 / 12

class RhiPresenter {
public:
    explicit RhiPresenter(QWindow* w);
    ~RhiPresenter();
    // shows img (the window's surface); dirty: the part that changed since the last call (its
    // pixels are uploaded; the rest of the texture is kept).  false: could not present this time.
    bool present(const QImage& img, const QRegion& dirty) { return present(img, dirty, nullptr); }
    // 0.37.35.17, requested by Forrest Cowcat: with drawings and sprites on img, drawn by the graphics card (rhidraw_qt.h),
    // only where canDraw().  false and canDraw() false after it: this device can not after all, show the pixels
    bool present(const QImage& img, const QRegion& dirty, const win32rhi::Drawn*);
    static bool canDraw();
    static int maxSamples();   // 1, 2, 4 or 8 a pixel
    // [patched] 0.37.35.08: from the next present on -- in HDR (img's top byte: 255 may shine up to peak, 0 stays at
    // sdrWhite, both in units of 80 nits), or as before; false: this window can not.  vsync: wait for the
    // screen's refresh (as before), or not.
    bool setHdr(bool on, float sdrWhite, float peak);
    void setVsync(bool on);
    void releaseResources();   // the swap chain and everything made from the QRhi
    struct Impl;

private:
    bool presentFrame(const QImage& img, const QRegion& dirty, const win32rhi::Drawn*);   // [patched] 0.37.20: one frame
    Impl* d;
};

}  // namespace be
}  // namespace cowx11

#endif
