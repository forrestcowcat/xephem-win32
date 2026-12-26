/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals/rhi_qt5: GPU drawing in widgets with Qt 5.15's QRhi, first written for Forrest
 * Cowcat's Qt port of Consed, where it was the port's own code; no Consed code and no Qt code is
 * in it.  It needs Qt 5.15.2 patched with not_cowkit's not_cowkit_qtbase/5.15.2 (public QRhi).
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
// rhiWidget_qt5.h -- From the Consed Qt port 29.1.0.19 (Qt 5 line), requested by Forrest Cowcat.
//
// RhiWidgetQt5: what QRhiWidget (Qt 6.7) is, for Qt 5.15, which has neither
// QRhiWidget nor an RHI backing store for widgets.  setApi(),
// setSampleCount() / sampleCount(), rhi(), renderTarget(), colorTexture(),
// depthStencilBuffer(), update() and the overrides initialize(), render(),
// releaseResources() mean the same.
//
// How: as QRhiWidget, the subclass draws into a texture (colorTexture();
// with sampleCount() > 1 into a multisample render buffer resolved into
// it).  Then the texture is drawn into the swap chain of a native child
// window (a QWindow placed with QWidget::createWindowContainer) and
// presented.  Each widget has its own QRhi.  Being a native window it lies
// over every plain widget of the same window: keep it out of places where
// something is to be drawn over it.
//
// Input: the child window gets the system's mouse and wheel events; they
// are handed to the widgets under it (the parent first; RhiWidgetQt5
// itself takes none).  The window never takes the keyboard focus; a click
// gives it to the widget.
//
// Defines (CMakeLists.txt / rhi_qt5.pri set them from the Qt they find):
//   COWKIT_RHI_QT5_D3D9   that Qt has not_cowkit's Direct3D 9 backend
//   COWKIT_RHI_QT5_HDR    Windows, and that Qt has not_cowkit's HDR for
//                         Direct3D 11 (rhiHdr_qt5.h)
// Shaders: resources :/cowkit_rhi_qt5/ (shaders/rhiWidget_qt5.qrc; a static
// library's user calls Q_INIT_RESOURCE( rhiWidget_qt5 )).  Qt 5.15 finds an
// OpenGL uniform block only by its instance name: name every block of your
// own shaders, and two different blocks of one program differently.
#ifndef COWKIT_ORIGINALS_RHI_WIDGET_QT5_H
#define COWKIT_ORIGINALS_RHI_WIDGET_QT5_H

#include <QWidget>
#include <QSize>
#include <memory>

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QRhi;
class QRhiCommandBuffer;
class QRhiTexture;
class QRhiRenderBuffer;
class QRhiRenderTarget;
QT_END_NAMESPACE

namespace cowkit::originals {

class RhiWidgetWindowQt5;

class RhiWidgetQt5 : public QWidget {
   Q_OBJECT
public:
   // the backends Qt 5.15's QRhi has (the names as QRhiWidget::Api's)
   // Direct3D9: a Qt with not_cowkit's Direct3D 9 backend (COWKIT_RHI_QT5_D3D9)
   enum class Api { Null, OpenGL, Vulkan, Direct3D11, Metal, Direct3D9 };

   explicit RhiWidgetQt5( QWidget* pParent = nullptr );
   ~RhiWidgetQt5() override;

   // before the widget is first shown (as QRhiWidget: a later change makes
   // the next frame start over with a new QRhi)
   void setApi( Api api );
   Api api() const { return api_; }
   void setSampleCount( int nSamples );
   int sampleCount() const { return nSampleCount_; }
   // vertical sync of the window's swap chain (on by default)
   void setVsync( bool bOn );

#ifdef COWKIT_RHI_QT5_HDR
   // HDR (rhiHdr_qt5.h): shown with an scRGB swap chain while it is wanted and
   // the display has HDR on; otherwise the swap chain is the ordinary one, as
   // without HDR.  Direct3D 11 on Windows 10 / 11 only.
   void setHdrWanted( bool bWanted );
   // ask the display again (it may have changed): hdrChanged when it did
   void checkHdr();
   bool bHdrPossible() const { return bHdrPossible_; }   // the display has HDR on
#endif

   // during initialize() / render() (and between frames: nullptr until the
   // first one)
   QRhi* rhi() const;
   QRhiTexture* colorTexture() const;
   QRhiRenderBuffer* msaaColorBuffer() const;
   QRhiRenderBuffer* depthStencilBuffer() const;
   QRhiRenderTarget* renderTarget() const;

   // a new frame soon (render() is called once for any number of these);
   // hides QWidget::update() on purpose, as QRhiWidget::update() does
   void update();

   // the QRhi could not be made (the backend, the driver): nothing is
   // drawn; why, for the log
   bool bFailed() const { return bFailed_; }
   const QString& soFailure() const { return soFailure_; }

signals:
   // as QRhiWidget's (Qt 6): a frame could not be drawn (no QRhi, no
   // render target); a frame was handed to the swap chain
   void renderFailed();
   void frameSubmitted();
   // bHdrPossible() changed
   void hdrChanged();

protected:
   // as QRhiWidget's: initialize() when the QRhi, the texture's size or the
   // sample count is new (before render()); render() for each frame, into
   // renderTarget(); releaseResources() before the QRhi goes
   virtual void initialize( QRhiCommandBuffer* pCommandBuffer );
   virtual void render( QRhiCommandBuffer* pCommandBuffer ) = 0;
   virtual void releaseResources();
#ifdef COWKIT_RHI_QT5_HDR
   // how bright saturated colors get, 1.0 = 80 nits (white is at fSdrWhite)
   virtual float fHdrColorsUpTo( float fSdrWhite, float fPeak ) const;
#endif

   void resizeEvent( QResizeEvent* pEvent ) override;

private:
   friend class RhiWidgetWindowQt5;
   void renderFrame();          // the window's UpdateRequest / expose
   bool bMakeRhi();
   void releaseAll();
   bool bMakeTarget( const QSize& size );
   void releaseTarget();
#ifdef COWKIT_RHI_QT5_HDR
   bool bMakeHdrBlit();
   bool bHdrWanted_ = false;
   bool bHdrPossible_ = false;
   bool bHdrRefused_ = false;   // the system said no to the scRGB swap chain
   float fHdrSdrWhite_ = 1.0f;  // 1.0 = 80 nits
   float fHdrPeak_ = 1.0f;
#endif

   Api api_ = Api::Null;
   int nSampleCount_ = 1;
   bool bVsync_ = true;
   bool bFailed_ = false;
   QString soFailure_;
   bool bNeedInitialize_ = true;
   QSize sizeTarget_;
   RhiWidgetWindowQt5* pWindow_ = nullptr;   // owned by its container
   QWidget* pContainer_ = nullptr;           // a child of this widget
   struct Gpu;                               // the QRhi and everything made with it
   std::unique_ptr<Gpu> pGpu_;
};

}   // namespace cowkit::originals

#endif
