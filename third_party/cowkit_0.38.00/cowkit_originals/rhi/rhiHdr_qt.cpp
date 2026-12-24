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
// rhiHdr_qt.cpp -- Qt port only (29.2.5.11).  See rhiHdr_qt.h.
// CowKit 0.37.35.55.04: RhiHdrQt (the decision) is in rhiHdrDecide_qt.cpp now; here the window.
// Windows first, as the port's other Windows files (the tree's assert.h,
// pulled in by Qt's headers, brings "using namespace std", after which
// windows.h's byte clashes with std::byte)
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dxgi1_6.h>
#endif

#include <cowkit_originals/rhi/rhiHdr_qt.h>
#include <cowkit_originals/settings/UiSettings_qt.h>   // CowKit 0.3.0

#include <rhi/qrhi.h>
#include <QCoreApplication>
#include <QCursor>
#include <QMatrix4x4>
#include <QFile>
#include <QMouseEvent>
#include <QPlatformSurfaceEvent>
#include <QTimer>
#include <QVulkanInstance>
#include <QWheelEvent>
#include <QWidget>
#include <QtDebug>
#include <algorithm>
#include <cmath>

namespace cowkit::originals {

namespace {

QShader shaderFromResource_qt( const char* szName )
{
   QFile file( QString::fromLatin1( szName ) );
   if ( !file.open( QIODevice::ReadOnly ) ) {
      qWarning( "%s: no shader %s", UiSettings::logPrefix(), szName );
      return QShader();
   }
   return QShader::fromSerialized( file.readAll() );
}

}   // namespace


// ---------------------------------------------------------------------------
// the window
// ---------------------------------------------------------------------------

RhiHdrWindowQt :: RhiHdrWindowQt( QWidget* pEventTarget, QSurface::SurfaceType eSurface )
   : pEventTarget_( pEventTarget )
{
   setSurfaceType( eSurface );
   setFlags( Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus );
#if QT_CONFIG( vulkan )
   if ( eSurface == QSurface::VulkanSurface && pEventTarget && pEventTarget->window()->windowHandle() )
      setVulkanInstance( pEventTarget->window()->windowHandle()->vulkanInstance() );
#endif
   // the display may change: moved to another screen, HDR turned off
   connect( this, &QWindow::screenChanged, this, [this]( QScreen* ) { checkHdr(); } );
   pTimerCheck_ = new QTimer( this );
   connect( pTimerCheck_, &QTimer::timeout, this, [this]() { checkHdr(); } );
   pTimerCheck_->start( 3000 );
}


RhiHdrWindowQt :: ~RhiHdrWindowQt()
{
   releaseRhi();
}


void RhiHdrWindowQt :: releaseSwapChain()
{
   pPipeline_.reset();
   pSwapChain_.reset();
   pRenderPass_.reset();
}


void RhiHdrWindowQt :: releaseRhi()
{
   releaseSwapChain();
   pBindings_.reset();
   pSampler_.reset();
   pParams_.reset();
   pMatrix_.reset();
   pVertices_.reset();
   nTextureBoundId_ = 0;
   bVerticesUploaded_ = false;
   pRhi_ = nullptr;
}


void RhiHdrWindowQt :: setHdr( bool bHdr )
{
   if ( bHdr == bHdr_ ) return;
   bHdr_ = bHdr;
   if ( fnHdrChanged ) fnHdrChanged( bHdr );
}


bool RhiHdrWindowQt :: bMakeSwapChain()
{
   pSwapChain_.reset( pRhi_->newSwapChain() );
   pSwapChain_->setWindow( this );
   // the frames are paced by the drawing area's own window; waiting for
   // the display here as well would halve the frame rate
   pSwapChain_->setFlags( QRhiSwapChain::NoVSync );
   const bool bHdrNow = RhiHdrQt::bHdrAllowed() &&
                        pSwapChain_->isFormatSupported( QRhiSwapChain::HDRExtendedSrgbLinear );
   if ( bHdrNow ) pSwapChain_->setFormat( QRhiSwapChain::HDRExtendedSrgbLinear );
   pRenderPass_.reset( pSwapChain_->newCompatibleRenderPassDescriptor() );
   pSwapChain_->setRenderPassDescriptor( pRenderPass_.get() );
   if ( !pSwapChain_->createOrResize() ) {
      qWarning( "%s: HDR: a drawing area's swap chain could not be made", UiSettings::logPrefix() );
      releaseSwapChain();
      return false;
   }
   bSwapChainHdr_ = bHdrNow;
   fSdrWhite_ = 1.0f;
   fPeak_ = 1.0f;
   if ( bHdrNow ) {
      const QRhiSwapChainHdrInfo info = pSwapChain_->hdrInfo();
      if ( info.limitsType == QRhiSwapChainHdrInfo::LuminanceInNits ) {
         const float fSdrNits = std::max( info.sdrWhiteLevel, 1.0f );
         const float fPeakNits = std::max( info.limits.luminanceInNits.maxLuminance, fSdrNits );
         if ( info.luminanceBehavior == QRhiSwapChainHdrInfo::SceneReferred ) {
            // scRGB (Windows): 1.0 is 80 nits
            fSdrWhite_ = fSdrNits / 80.0f;
            fPeak_ = fPeakNits / 80.0f;
         }
         else {
            fSdrWhite_ = 1.0f;
            fPeak_ = fPeakNits / fSdrNits;
         }
      }
      else {
         // (macOS EDR) 1.0 is SDR white; the headroom now
         fSdrWhite_ = 1.0f;
         fPeak_ = std::max( info.limits.colorComponentValue.maxColorComponentValue, 1.0f );
      }
      // [patched] CowKit 0.37.40.00, requested by Forrest Cowcat (2026-12-23 16:25: "修复以nestopia这边为准"): the picture's
      // peak, not the display's -- at most fMaxBoost (2) times SDR white (fPicturePeak, Nestopia Qt 1.540.81: on a TV that
      // says 1499 nits the bright parts were blown out).  This window still handed the display's own peak to its shader:
      // in the Nestopia line's package only the test calls fPicturePeak (Nestopia's own code does), not this window.
      fPeak_ = RhiHdrQt::fPicturePeak( fSdrWhite_, fPeak_ );
      qInfo( "%s: HDR on in a drawing area: SDR white %.2f, peak %.2f (swap chain units)", UiSettings::logPrefix(),
             double( fSdrWhite_ ), double( fPeak_ ) );
   }
   setHdr( bHdrNow );
   return true;
}


void RhiHdrWindowQt :: checkHdr()
{
   if ( !pSwapChain_ || !pRhi_ ) return;
   const bool bCan = RhiHdrQt::bHdrAllowed() &&
                     pSwapChain_->isFormatSupported( QRhiSwapChain::HDRExtendedSrgbLinear );
   bool bRemake = bCan != bSwapChainHdr_;
   if ( !bRemake && bCan ) {
      // the SDR brightness slider or the display's peak may have changed
      const QRhiSwapChainHdrInfo info = pSwapChain_->hdrInfo();
      if ( info.limitsType == QRhiSwapChainHdrInfo::LuminanceInNits &&
           info.luminanceBehavior == QRhiSwapChainHdrInfo::SceneReferred &&
           std::abs( std::max( info.sdrWhiteLevel, 1.0f ) / 80.0f - fSdrWhite_ ) > 0.01f )
         bRemake = true;
   }
   if ( !bRemake ) return;
   releaseSwapChain();
   present();
}


void RhiHdrWindowQt :: present()
{
   QRhi* pRhi = fnRhi ? fnRhi() : nullptr;
   QRhiTexture* pTexture = fnTexture ? fnTexture() : nullptr;
   if ( !pRhi || !pTexture ) return;
   if ( pRhi != pRhi_ ) {
      releaseRhi();
      pRhi_ = pRhi;
   }
   if ( !isExposed() ) return;
   if ( !pSwapChain_ && !bMakeSwapChain() ) return;
   if ( pSwapChain_->currentPixelSize() != pSwapChain_->surfacePixelSize() ) {
      if ( pSwapChain_->surfacePixelSize().isEmpty() ) return;
      if ( !pSwapChain_->createOrResize() ) return;
   }

   QRhi::FrameOpResult result = pRhi_->beginFrame( pSwapChain_.get() );
   if ( result == QRhi::FrameOpSwapChainOutOfDate ) {
      if ( !pSwapChain_->createOrResize() ) return;
      result = pRhi_->beginFrame( pSwapChain_.get() );
   }
   if ( result != QRhi::FrameOpSuccess ) return;
   QRhiCommandBuffer* pCommandBuffer = pSwapChain_->currentFrameCommandBuffer();
   QRhiResourceUpdateBatch* pUpdates = pRhi_->nextResourceUpdateBatch();

   if ( !pVertices_ ) {
      pVertices_.reset( pRhi_->newBuffer( QRhiBuffer::Immutable, QRhiBuffer::VertexBuffer, 16 * sizeof( float ) ) );
      pVertices_->create();
      pMatrix_.reset( pRhi_->newBuffer( QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, 64 ) );
      pMatrix_->create();
      pParams_.reset( pRhi_->newBuffer( QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, 16 ) );
      pParams_->create();
      // 1:1: nearest, the pixels as they are
      pSampler_.reset( pRhi_->newSampler( QRhiSampler::Nearest, QRhiSampler::Nearest, QRhiSampler::None,
                                          QRhiSampler::ClampToEdge, QRhiSampler::ClampToEdge ) );
      pSampler_->create();
   }
   if ( !bVerticesUploaded_ ) {
      // one quad over the window, x, y (y up), u, v; the texture was drawn
      // into (not uploaded from an image): its top row is at v = 1 where
      // the framebuffer's y goes up (OpenGL)
      const float fTop = pRhi_->isYUpInFramebuffer() ? 1.0f : 0.0f;
      const float fBottom = 1.0f - fTop;
      const float afVertices[ 16 ] = {
         -1.0f,  1.0f,   0.0f, fTop,
         -1.0f, -1.0f,   0.0f, fBottom,
          1.0f,  1.0f,   1.0f, fTop,
          1.0f, -1.0f,   1.0f, fBottom
      };
      pUpdates->uploadStaticBuffer( pVertices_.get(), afVertices );
      const QMatrix4x4 matrix = pRhi_->clipSpaceCorrMatrix();
      pUpdates->updateDynamicBuffer( pMatrix_.get(), 0, 64, matrix.constData() );
      bVerticesUploaded_ = true;
   }
   // [patched] Qt port (29.2.5.22): the area's switch off: the peak is SDR
   // white (no color brighter than white); w: the UI layer (the corner
   // triangles, marked in the alpha channel) stays at SDR white
   const float afParams[ 4 ] = { bSwapChainHdr_ ? 1.0f : 0.0f, fSdrWhite_,
                                 bUserOn_ ? fPeak_ : fSdrWhite_, 1.0f };
   pUpdates->updateDynamicBuffer( pParams_.get(), 0, sizeof( afParams ), afParams );

   if ( !pBindings_ || nTextureBoundId_ != pTexture->globalResourceId() ) {
      pBindings_.reset( pRhi_->newShaderResourceBindings() );
      pBindings_->setBindings( {
         QRhiShaderResourceBinding::uniformBuffer( 0, QRhiShaderResourceBinding::VertexStage, pMatrix_.get() ),
         QRhiShaderResourceBinding::sampledTexture( 1, QRhiShaderResourceBinding::FragmentStage,
                                                    pTexture, pSampler_.get() ),
         QRhiShaderResourceBinding::uniformBuffer( 2, QRhiShaderResourceBinding::FragmentStage, pParams_.get() )
      } );
      pBindings_->create();
      nTextureBoundId_ = pTexture->globalResourceId();
   }
   if ( !pPipeline_ ) {
      pPipeline_.reset( pRhi_->newGraphicsPipeline() );
      pPipeline_->setTopology( QRhiGraphicsPipeline::TriangleStrip );
      pPipeline_->setShaderStages( {
         { QRhiShaderStage::Vertex, shaderFromResource_qt( ":/cowkit/rhi_qt/drawingArea_qt.vert.qsb" ) },
         { QRhiShaderStage::Fragment, shaderFromResource_qt( ":/cowkit/rhi_qt/rhiHdr_qt.frag.qsb" ) }
      } );
      QRhiVertexInputLayout inputLayout;
      inputLayout.setBindings( { { 4 * sizeof( float ) } } );
      inputLayout.setAttributes( {
         { 0, 0, QRhiVertexInputAttribute::Float2, 0 },
         { 0, 1, QRhiVertexInputAttribute::Float2, 2 * sizeof( float ) }
      } );
      pPipeline_->setVertexInputLayout( inputLayout );
      pPipeline_->setShaderResourceBindings( pBindings_.get() );
      pPipeline_->setRenderPassDescriptor( pRenderPass_.get() );
      if ( !pPipeline_->create() ) {
         qWarning( "%s: HDR: the drawing area's window pipeline could not be made", UiSettings::logPrefix() );
         pPipeline_.reset();
         pUpdates->release();
         pRhi_->endFrame( pSwapChain_.get() );
         return;
      }
   }

   const QSize size = pSwapChain_->currentPixelSize();
   pCommandBuffer->beginPass( pSwapChain_->currentFrameRenderTarget(), Qt::black, { 1.0f, 0 }, pUpdates );
   pCommandBuffer->setGraphicsPipeline( pPipeline_.get() );
   pCommandBuffer->setViewport( QRhiViewport( 0, 0, float( size.width() ), float( size.height() ) ) );
   pCommandBuffer->setShaderResources( pBindings_.get() );
   const QRhiCommandBuffer::VertexInput input( pVertices_.get(), 0 );
   pCommandBuffer->setVertexInput( 0, 1, &input );
   pCommandBuffer->draw( 4 );
   pCommandBuffer->endPass();
   pRhi_->endFrame( pSwapChain_.get() );
}


void RhiHdrWindowQt :: exposeEvent( QExposeEvent* )
{
   if ( isExposed() ) present();
}


// the mouse: to the drawing area, as if this window were not there
bool RhiHdrWindowQt :: event( QEvent* pEvent )
{
   switch( pEvent->type() ) {
   case QEvent::PlatformSurface:
      // the native window goes: its swap chain first
      if ( static_cast<QPlatformSurfaceEvent*>( pEvent )->surfaceEventType() ==
           QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed )
         releaseSwapChain();
      break;
   case QEvent::UpdateRequest:
      present();
      return true;
   case QEvent::MouseButtonPress:
   case QEvent::MouseButtonRelease:
   case QEvent::MouseButtonDblClick:
   case QEvent::MouseMove: {
      QWidget* pTarget = pEventTarget_.data();
      if ( !pTarget ) break;
      QMouseEvent* pMouse = static_cast<QMouseEvent*>( pEvent );
      if ( pEvent->type() == QEvent::MouseMove && pMouse->buttons() == Qt::NoButton ) {
         if ( pTarget->cursor().shape() != cursor().shape() || pTarget->cursor().shape() == Qt::BitmapCursor )
            setCursor( pTarget->cursor() );
         if ( !pTarget->hasMouseTracking() ) return true;
      }
      if ( pEvent->type() == QEvent::MouseButtonPress ) {
         // what a click on the drawing area itself does: its window active,
         // the focus to it (when it takes it)
         if ( pTarget->window() ) pTarget->window()->activateWindow();
         if ( pTarget->focusPolicy() & Qt::ClickFocus ) pTarget->setFocus( Qt::MouseFocusReason );
      }
      const QPoint offset = pContainer_ ? pContainer_->mapTo( pTarget, QPoint( 0, 0 ) ) : QPoint();
      QMouseEvent mouse( pEvent->type(), pMouse->position() + QPointF( offset ), pMouse->globalPosition(),
                         pMouse->button(), pMouse->buttons(), pMouse->modifiers(), pMouse->pointingDevice() );
      QCoreApplication::sendEvent( pTarget, &mouse );
      pEvent->setAccepted( mouse.isAccepted() );
      return true;
   }
   case QEvent::Wheel: {
      QWidget* pTarget = pEventTarget_.data();
      if ( !pTarget ) break;
      QWheelEvent* pWheel = static_cast<QWheelEvent*>( pEvent );
      const QPoint offset = pContainer_ ? pContainer_->mapTo( pTarget, QPoint( 0, 0 ) ) : QPoint();
      // as Qt hands a wheel event the widget did not take to its parents
      // (it does that only for the system's own events)
      QWidget* pWidget = pTarget;
      QPointF position = pWheel->position() + QPointF( offset );
      bool bAccepted = false;
      while( pWidget ) {
         QWheelEvent wheel( position, pWheel->globalPosition(),
                            pWheel->pixelDelta(), pWheel->angleDelta(), pWheel->buttons(),
                            pWheel->modifiers(), pWheel->phase(), pWheel->inverted(), pWheel->source(),
                            pWheel->pointingDevice() );
         wheel.setAccepted( false );
         QCoreApplication::sendEvent( pWidget, &wheel );
         if ( wheel.isAccepted() ) {
            bAccepted = true;
            break;
         }
         if ( pWidget->isWindow() ) break;
         position += QPointF( pWidget->pos() );
         pWidget = pWidget->parentWidget();
      }
      pEvent->setAccepted( bAccepted );
      return true;
   }
   default:
      break;
   }
   return QWindow::event( pEvent );
}

}   // namespace cowkit::originals
