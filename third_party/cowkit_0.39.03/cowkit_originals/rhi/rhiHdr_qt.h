/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts (Cowcat Blue, the Glass theme, the
 * performance display, the HDR switch), first written for his Qt port of Consed, where they
 * were the port's own code (Consed has nothing of them); no Consed code is used.
 * cowkit_originals needs Qt 6 (Widgets; the HDR window: Qt 6.7 or later).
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
// CowKit 0.3.0: moved from the Consed Qt port (29.2.5.60), where it was the
// port's own code.  The comments still tell of Consed, where it was first
// used: its "CONSED_..." variables, "Consed / QtPort" settings and
// "consed:" log lines are UiSettings' (UiSettings_qt.h) with Consed's
// configuration; with another program's they carry its names.
// rhiHdr_qt.h -- Qt port only (29.2.5.11), RHI builds (CONSED_RHI_QT).
//
// HDR (the user's request): on an HDR display, the drawing areas' colored
// things (bases, quality colors, traces, cursors, tags ...) brighter than
// the white of the rest of the screen, up to the display's peak, as an HDR
// video in a browser makes the page around it look dim.  Black stays
// black; white and grays stay at the SDR white of the rest of the screen.
//
// Why a window of its own: a QRhiWidget (RhiDrawingAreaQt) is put
// together with the rest of its window into the window's 8-bit SDR swap
// chain; Qt has no HDR for widgets.  So with HDR each drawing area also
// gets a native child window (RhiHdrWindowQt, by
// QWidget::createWindowContainer) exactly over the RhiDrawingAreaQt, with
// its own swap chain in HDR (extended linear sRGB, FP16: scRGB on
// Windows), on the same QRhi.  After each frame of the RhiDrawingAreaQt
// (its finished picture, the same pixels as QPainter's, in its texture)
// the window shows that texture, brightened by rhi_qt/rhiHdr_qt.frag.  The
// mouse goes to the window: it hands every mouse and wheel event on to the
// drawing area (its original callbacks), as if the window were not there.
//
// When: decided once at startup.  CONSED_RHI_HDR=
//   auto (or not set): Direct3D and an HDR display on (Windows: Settings >
//        Display > "Use HDR"; checked with DXGI: an output in the HDR10
//        color space); otherwise as before (no windows)
//   off: never
//   on:  the windows on any backend; HDR where the swap chain can do it
//   sdr: (testing) the windows, never HDR: must look exactly as without
// Each window then checks its own display (moved to another screen, every
// 3 seconds): HDR there or not.  The performance display says "HDR on" /
// "HDR off".  Turning HDR on in Windows after Consed started: start Consed
// again.
#ifndef COWKIT_ORIGINALS_RHI_HDR_QT_H
#define COWKIT_ORIGINALS_RHI_HDR_QT_H   // CowKit 0.3.0: was RHIHDR_QT_H

#include <QWindow>
#include <QPointer>
#include <QString>
#include <functional>
#include <memory>

QT_FORWARD_DECLARE_CLASS(QRhi)
QT_FORWARD_DECLARE_CLASS(QRhiTexture)
QT_FORWARD_DECLARE_CLASS(QRhiSwapChain)
QT_FORWARD_DECLARE_CLASS(QRhiRenderPassDescriptor)
QT_FORWARD_DECLARE_CLASS(QRhiBuffer)
QT_FORWARD_DECLARE_CLASS(QRhiSampler)
QT_FORWARD_DECLARE_CLASS(QRhiShaderResourceBindings)
QT_FORWARD_DECLARE_CLASS(QRhiGraphicsPipeline)
QT_FORWARD_DECLARE_CLASS(QWidget)
QT_FORWARD_DECLARE_CLASS(QTimer)

namespace cowkit::originals {

class RhiHdrQt {
public:
   // once, at startup, after the backend has been chosen (bD3d: Direct3D
   // 11 / 12); says in consed.log what was decided
   static void decide( bool bD3d );
   // the drawing areas get their own windows (HDR possible)
   static bool bWindows();
   // those windows may use HDR (not CONSED_RHI_HDR=sdr)
   static bool bHdrAllowed();
   // [patched] Qt port (29.2.5.22): why a drawing area has no HDR now, for
   // the notice its HDR switch shows (rhiCornerSwitch_qt.h): a title and a
   // sentence or two.  bWindow: the area has its own window; bWindowHdr:
   // that window's display is in HDR.  Windows: asks DXGI again (HDR may
   // have been turned on after Consed started).
   static void whyNoHdr( bool bWindow, bool bWindowHdr, QString& soTitle, QString& soText );
   // CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt (rhiHdrDecide_qt.cpp): decide() decides
   // once (later calls do nothing); what it decided, in a few words (the tests, the log); forget it (the tests)
   static QString soDecision();
   static void reset();
   // CowKit 0.37.35.55.04, from Nestopia Qt 1.540.81 (on a TV that says 1499 nits the bright parts were blown out,
   // the saturated colors six times as bright as white): the brightest a picture's colors go with HDR on, in the
   // swap chain's units: the display's peak, but at most fMaxBoost times SDR white (Nestopia: 2x with Brightness
   // -0.06 looked best)
   static constexpr float fMaxBoost = 2.f;
   static float fPicturePeak( float fSdrWhite, float fDisplayPeak );
};


class RhiHdrWindowQt : public QWindow {
public:
   // pEventTarget: the drawing area (mouse events go to it); eSurface:
   // the backend's (Direct3D, OpenGL, Vulkan, Metal)
   RhiHdrWindowQt( QWidget* pEventTarget, QSurface::SurfaceType eSurface );
   ~RhiHdrWindowQt() override;

   // the widget that holds this window (createWindowContainer), a child of
   // the drawing area: where the window is in it
   void setContainer( QWidget* pContainer ) { pContainer_ = pContainer; }
   // where the picture is: the RhiDrawingAreaQt's QRhi and its finished
   // frame (asked each time: the texture is made again when it is resized)
   std::function<QRhi*()> fnRhi;
   std::function<QRhiTexture*()> fnTexture;
   // show the RhiDrawingAreaQt's frame (after it was drawn)
   void present();
   // pRhi is going away (QRhiWidget::releaseResources)
   void releaseRhi();
   bool bHdr() const { return bHdr_; }
   // called when bHdr() changes
   std::function<void( bool )> fnHdrChanged;
   // [patched] Qt port (29.2.5.22): the area's HDR switch (its corner
   // triangles): on (the default) shows HDR where the display has it; off
   // shows the picture at SDR white, as without HDR, in the same swap chain
   void setUserOn( bool bOn ) { bUserOn_ = bOn; }
   bool bUserOn() const { return bUserOn_; }
   // HDR is what the area shows now: the display has it and the switch is on
   bool bHdrShown() const { return bHdr_ && bUserOn_; }

protected:
   bool event( QEvent* pEvent ) override;
   void exposeEvent( QExposeEvent* pEvent ) override;

private:
   bool bMakeSwapChain();
   void releaseSwapChain();
   void checkHdr();
   void setHdr( bool bHdr );

   QPointer<QWidget> pEventTarget_;
   QPointer<QWidget> pContainer_;
   QRhi* pRhi_ = nullptr;
   quint64 nTextureBoundId_ = 0;   // (QRhiResource::globalResourceId)
   bool bHdr_ = false;
   bool bUserOn_ = true;   // [patched] Qt port (29.2.5.22): the area's switch
   bool bSwapChainHdr_ = false;
   float fSdrWhite_ = 1.0f;   // in the swap chain's units
   float fPeak_ = 1.0f;
   std::unique_ptr<QRhiSwapChain> pSwapChain_;
   std::unique_ptr<QRhiRenderPassDescriptor> pRenderPass_;
   std::unique_ptr<QRhiBuffer> pVertices_;
   std::unique_ptr<QRhiBuffer> pMatrix_;
   std::unique_ptr<QRhiBuffer> pParams_;
   std::unique_ptr<QRhiSampler> pSampler_;
   std::unique_ptr<QRhiShaderResourceBindings> pBindings_;
   std::unique_ptr<QRhiGraphicsPipeline> pPipeline_;
   bool bVerticesUploaded_ = false;
   QTimer* pTimerCheck_ = nullptr;
};

}   // namespace cowkit::originals

#endif
