/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif, the half without Qt (0.37.35.03): things Motif, Xt and Xlib give a program and
 * Win32 does not, written for Forrest Cowcat's native Windows version of XEphem. No Motif code is
 * used, in namespace cowkit::motif. No Qt, no X server; portable C++17.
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
// rhidraw_qt.h -- CowKit 0.37.35.17, requested by Forrest Cowcat ("那你 补上吧"): the "drawn by the GPU" mode
// (graphics/gfxscene.h) through QRhi, as win32rhi/d3d11 does it for Win32RHI: each view's shapes as triangles,
// with several samples a pixel, then laid on the window's picture.  Direct3D 11 and 12, Vulkan, OpenGL and
// Metal alike.  Takes win32rhi's Drawn (graphics/gfxfeed.h); that header is plain C++.
// Written against QRhi's public API (Qt 6.6+); no Qt source in it.
#ifndef COWKIT_X11_QT_RHIDRAW_QT_H
#define COWKIT_X11_QT_RHIDRAW_QT_H

#include <map>
#include <memory>
#include <vector>

#include "../../win32rhi/win32rhi.h"

#include <QtGlobal>   // QT_BEGIN_NAMESPACE

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QRhi;
class QRhiCommandBuffer;
class QRhiResourceUpdateBatch;
class QRhiTexture;
QT_END_NAMESPACE

namespace cowx11 {
namespace be {

// what all windows share: shaders, pipelines, the atlas and the pictures.  One for each QRhi.
class RhiDrawShared;
std::shared_ptr<RhiDrawShared> newRhiDraw(QRhi*);        // nullptr: this device can not
int rhiDrawSamples(const RhiDrawShared&);                // the most samples a pixel

// one window's drawings; it must go before the QRhi does
class RhiDrawer {
public:
    explicit RhiDrawer(std::shared_ptr<RhiDrawShared>);
    ~RhiDrawer();
    RhiDrawer(const RhiDrawer&) = delete;
    RhiDrawer& operator=(const RhiDrawer&) = delete;
    // before the frame begins: everything the drawings need is made, their data goes into the batch.  onto:
    // the window's picture (made with QRhiTexture::RenderTarget).  false: not possible, show the pixels
    bool prepare(const win32rhi::Drawn&, QRhiTexture* onto, QRhiResourceUpdateBatch*);
    // in the frame, before the window's own pass; the first pass takes the batch and leaves nullptr there
    void draw(QRhiCommandBuffer*, QRhiResourceUpdateBatch*&);

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};

}  // namespace be
}  // namespace cowx11

#endif
