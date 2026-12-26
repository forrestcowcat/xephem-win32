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
// rhiWidget_qt5.cpp -- From the Consed Qt port 29.1.0.19 (Qt 5 line), requested by Forrest Cowcat.
// See rhiWidget_qt5.h.

#include <cowkit_originals/rhi_qt5/rhiWidget_qt5.h>
#include <cowkit_originals/settings/UiSettings_qt.h>

#include <QtGui/qrhi.h>
#include <QtGui/qrhi_platform.h>
#include <QWindow>
#include <QFile>
#include <QCoreApplication>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QContextMenuEvent>
#include <QPlatformSurfaceEvent>
#include <QExposeEvent>
#include <QOffscreenSurface>
#include <QVBoxLayout>
#include <QSurfaceFormat>
#include <algorithm>
#include <cmath>
#if QT_CONFIG(vulkan)
#include <QVulkanInstance>
#endif

namespace cowkit::originals {

// the native child window: the swap chain is on it; its mouse goes to the
// widgets under it
class RhiWidgetWindowQt5 : public QWindow {
public:
   explicit RhiWidgetWindowQt5( RhiWidgetQt5* pWidget ) : pWidget_( pWidget )
   {
      setFlag( Qt::WindowDoesNotAcceptFocus );
   }
protected:
   void exposeEvent( QExposeEvent* ) override
   {
      if ( isExposed() ) pWidget_->renderFrame();
   }
   bool event( QEvent* pEvent ) override;
private:
   void forwardMouse( QMouseEvent* pMouse );
   void forwardWheel( QWheelEvent* pWheel );
   void forwardContextMenu( QContextMenuEvent* pMenu );
   RhiWidgetQt5* pWidget_;
};


struct RhiWidgetQt5::Gpu {
   // in this order: what is made with the QRhi goes before it
#if QT_CONFIG(opengl)
   std::unique_ptr<QOffscreenSurface> pFallbackSurface;
#endif
   std::unique_ptr<QRhi> pRhi;
   std::unique_ptr<QRhiSwapChain> pSwapChain;
   std::unique_ptr<QRhiRenderPassDescriptor> pSwapChainRp;
   bool bHasSwapChain = false;
   // what the subclass draws into
   std::unique_ptr<QRhiTexture> pColor;
   std::unique_ptr<QRhiRenderBuffer> pMsaa;
   std::unique_ptr<QRhiRenderBuffer> pDepthStencil;
   std::unique_ptr<QRhiRenderPassDescriptor> pTargetRp;
   std::unique_ptr<QRhiTextureRenderTarget> pTarget;
   // the texture drawn into the swap chain
   std::unique_ptr<QRhiBuffer> pQuad;
   std::unique_ptr<QRhiSampler> pSampler;
   std::unique_ptr<QRhiShaderResourceBindings> pBindings;
   std::unique_ptr<QRhiGraphicsPipeline> pPipeline;
   QRhiResourceUpdateBatch* pQuadUpload = nullptr;
#ifdef COWKIT_RHI_QT5_HDR   // the same quad, HDR
   bool bSwapChainHdr = false;
   std::unique_ptr<QRhiBuffer> pHdrParams;
   std::unique_ptr<QRhiShaderResourceBindings> pHdrBindings;   // (pColor in them)
   std::unique_ptr<QRhiGraphicsPipeline> pHdrPipeline;
#endif

   ~Gpu()
   {
      if ( pQuadUpload ) pQuadUpload->release();
#ifdef COWKIT_RHI_QT5_HDR
      pHdrPipeline.reset();
      pHdrBindings.reset();
      pHdrParams.reset();
#endif
      pPipeline.reset();
      pBindings.reset();
      pSampler.reset();
      pQuad.reset();
      pTarget.reset();
      pTargetRp.reset();
      pDepthStencil.reset();
      pMsaa.reset();
      pColor.reset();
      pSwapChainRp.reset();
      pSwapChain.reset();
      pRhi.reset();
   }
};


#if QT_CONFIG(vulkan)
// one Vulkan instance for the program (made the first time a widget asks)
static QVulkanInstance* pVulkanInstance_qt5()
{
   static QVulkanInstance* pInstance = nullptr;
   static bool bTried = false;
   if ( !bTried ) {
      bTried = true;
      pInstance = new QVulkanInstance;
      if ( !pInstance->create() ) {
         delete pInstance;
         pInstance = nullptr;
      }
   }
   return pInstance;
}
#endif


static QSurface::SurfaceType surfaceType_qt5( RhiWidgetQt5::Api api )
{
   switch( api ) {
#if QT_CONFIG(vulkan)
      case RhiWidgetQt5::Api::Vulkan: return QSurface::VulkanSurface;
#endif
      case RhiWidgetQt5::Api::Metal: return QSurface::MetalSurface;
      // Qt 5 has no Direct3D surface type: OpenGLSurface keeps Qt's raster
      // backing store off the window, which is what Direct3D needs too
      default: return QSurface::OpenGLSurface;
   }
}


RhiWidgetQt5 :: RhiWidgetQt5( QWidget* pParent )
   : QWidget( pParent )
{
   // vertical sync as Qt 6's windows do it (QBackingStoreRhiSupport): off
   // when the default surface format's swap interval is 0 (the
   // program's RhiUiQt::applyVsyncBeforeStart sets it before any window is made)
   bVsync_ = QSurfaceFormat::defaultFormat().swapInterval() != 0;
   pWindow_ = new RhiWidgetWindowQt5( this );
   pWindow_->setSurfaceType( surfaceType_qt5( api_ ) );
   pContainer_ = QWidget::createWindowContainer( pWindow_, this );
   pContainer_->setFocusPolicy( Qt::NoFocus );
   QVBoxLayout* pLayout = new QVBoxLayout( this );
   pLayout->setContentsMargins( 0, 0, 0, 0 );
   pLayout->setSpacing( 0 );
   pLayout->addWidget( pContainer_ );
}


RhiWidgetQt5 :: ~RhiWidgetQt5()
{
   // the subclass is gone already (its own resources with it); the rest here
   pGpu_.reset();
}


void RhiWidgetQt5 :: setApi( Api api )
{
   if ( api == api_ ) return;
   api_ = api;
   releaseAll();
   bFailed_ = false;
   soFailure_.clear();
   if ( !pWindow_->handle() ) pWindow_->setSurfaceType( surfaceType_qt5( api_ ) );
}


void RhiWidgetQt5 :: setSampleCount( int nSamples )
{
   if ( nSamples < 1 ) nSamples = 1;
   if ( nSamples == nSampleCount_ ) return;
   nSampleCount_ = nSamples;
   if ( pGpu_ ) {
      // the target is made again at the next frame; the subclass's
      // pipelines with it (initialize())
      pGpu_->pTarget.reset();
      sizeTarget_ = QSize();
   }
   update();
}


void RhiWidgetQt5 :: setVsync( bool bOn )
{
   if ( bOn == bVsync_ ) return;
   bVsync_ = bOn;
   if ( pGpu_ && pGpu_->pSwapChain ) {
      pGpu_->pSwapChain->setFlags( bVsync_ ? QRhiSwapChain::Flags() : QRhiSwapChain::NoVSync );
      pGpu_->bHasSwapChain = pGpu_->pSwapChain->buildOrResize();
   }
}


QRhi* RhiWidgetQt5 :: rhi() const
{
   return pGpu_ ? pGpu_->pRhi.get() : nullptr;
}


QRhiTexture* RhiWidgetQt5 :: colorTexture() const
{
   return pGpu_ ? pGpu_->pColor.get() : nullptr;
}


QRhiRenderBuffer* RhiWidgetQt5 :: msaaColorBuffer() const
{
   return pGpu_ ? pGpu_->pMsaa.get() : nullptr;
}


QRhiRenderBuffer* RhiWidgetQt5 :: depthStencilBuffer() const
{
   return pGpu_ ? pGpu_->pDepthStencil.get() : nullptr;
}


QRhiRenderTarget* RhiWidgetQt5 :: renderTarget() const
{
   return pGpu_ ? pGpu_->pTarget.get() : nullptr;
}


void RhiWidgetQt5 :: update()
{
   if ( pWindow_ ) pWindow_->requestUpdate();
}


void RhiWidgetQt5 :: initialize( QRhiCommandBuffer* )
{
}


void RhiWidgetQt5 :: releaseResources()
{
}


void RhiWidgetQt5 :: resizeEvent( QResizeEvent* pEvent )
{
   QWidget::resizeEvent( pEvent );
   update();
}


bool RhiWidgetQt5 :: bMakeRhi()
{
   std::unique_ptr<Gpu> pGpu( new Gpu );
   switch( api_ ) {
      case Api::Null: {
         QRhiNullInitParams params;
         pGpu->pRhi.reset( QRhi::create( QRhi::Null, &params ) );
         break;
      }
#if QT_CONFIG(opengl)
      case Api::OpenGL: {
         QRhiGles2InitParams params;
         params.format = QRhiGles2InitParams::adjustedFormat();
         pGpu->pFallbackSurface.reset( QRhiGles2InitParams::newFallbackSurface( params.format ) );
         params.fallbackSurface = pGpu->pFallbackSurface.get();
         params.window = pWindow_;
         if ( !pWindow_->handle() ) pWindow_->setFormat( params.format );
         pGpu->pRhi.reset( QRhi::create( QRhi::OpenGLES2, &params ) );
         break;
      }
#endif
#if QT_CONFIG(vulkan) && defined(QRHIVULKAN_H)
      case Api::Vulkan: {
         QVulkanInstance* pInstance = pVulkanInstance_qt5();
         if ( !pInstance ) {
            soFailure_ = QStringLiteral( "no Vulkan instance" );
            break;
         }
         if ( !pWindow_->vulkanInstance() ) pWindow_->setVulkanInstance( pInstance );
         QRhiVulkanInitParams params;
         params.inst = pInstance;
         params.window = pWindow_;
         pGpu->pRhi.reset( QRhi::create( QRhi::Vulkan, &params ) );
         break;
      }
#endif
#ifdef Q_OS_WIN
      case Api::Direct3D11: {
         QRhiD3D11InitParams params;
         pGpu->pRhi.reset( QRhi::create( QRhi::D3D11, &params ) );
         break;
      }
#ifdef COWKIT_RHI_QT5_D3D9
      case Api::Direct3D9: {
         QRhiD3D9InitParams params;
         pGpu->pRhi.reset( QRhi::create( QRhi::D3D9, &params ) );
         break;
      }
#endif
#endif
#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
      case Api::Metal: {
         QRhiMetalInitParams params;
         pGpu->pRhi.reset( QRhi::create( QRhi::Metal, &params ) );
         break;
      }
#endif
      default:
         break;
   }
   if ( !pGpu->pRhi ) {
      bFailed_ = true;
      if ( soFailure_.isEmpty() ) soFailure_ = QStringLiteral( "the backend could not be created" );
      return false;
   }

   QRhi* pRhi = pGpu->pRhi.get();
   pGpu->pSwapChain.reset( pRhi->newSwapChain() );
   pGpu->pSwapChain->setWindow( pWindow_ );
   if ( !bVsync_ ) pGpu->pSwapChain->setFlags( QRhiSwapChain::NoVSync );
   pGpu->pSwapChainRp.reset( pGpu->pSwapChain->newCompatibleRenderPassDescriptor() );
   pGpu->pSwapChain->setRenderPassDescriptor( pGpu->pSwapChainRp.get() );

   // the texture onto the swap chain: a quad over all of it
   QFile fileVert( QStringLiteral( ":/cowkit_rhi_qt5/rhiWidgetBlit_qt5.vert.qsb" ) );
   QFile fileFrag( QStringLiteral( ":/cowkit_rhi_qt5/rhiWidgetBlit_qt5.frag.qsb" ) );
   if ( !fileVert.open( QIODevice::ReadOnly ) || !fileFrag.open( QIODevice::ReadOnly ) ) {
      bFailed_ = true;
      soFailure_ = QStringLiteral( "rhiWidgetBlit_qt5 shaders not in the program's resources" );
      return false;
   }
   const QShader shaderVert = QShader::fromSerialized( fileVert.readAll() );
   const QShader shaderFrag = QShader::fromSerialized( fileFrag.readAll() );
   if ( !shaderVert.isValid() || !shaderFrag.isValid() ) {
      bFailed_ = true;
      soFailure_ = QStringLiteral( "rhiWidgetBlit_qt5 shaders cannot be read (not made by Qt 5.15's qsb?)" );
      return false;
   }

   // texture coordinates so that the texture's top row is at the top,
   // whatever way up this backend's normalized device coordinates and
   // framebuffers are
   const bool bSameWay = pRhi->isYUpInNDC() == pRhi->isYUpInFramebuffer();
   float afQuad[ 16 ];
   const float afCorners[ 4 ][ 2 ] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { -1.0f, 1.0f }, { 1.0f, 1.0f } };
   for( int n = 0; n < 4; ++n ) {
      const float x = afCorners[ n ][ 0 ];
      const float y = afCorners[ n ][ 1 ];
      const float v = y * 0.5f + 0.5f;
      afQuad[ n * 4 + 0 ] = x;
      afQuad[ n * 4 + 1 ] = y;
      afQuad[ n * 4 + 2 ] = x * 0.5f + 0.5f;
      afQuad[ n * 4 + 3 ] = bSameWay ? v : 1.0f - v;
   }
   pGpu->pQuad.reset( pRhi->newBuffer( QRhiBuffer::Immutable, QRhiBuffer::VertexBuffer, sizeof( afQuad ) ) );
   if ( !pGpu->pQuad->build() ) {
      bFailed_ = true;
      soFailure_ = QStringLiteral( "vertex buffer" );
      return false;
   }
   pGpu->pQuadUpload = pRhi->nextResourceUpdateBatch();
   pGpu->pQuadUpload->uploadStaticBuffer( pGpu->pQuad.get(), afQuad );
   pGpu->pSampler.reset( pRhi->newSampler( QRhiSampler::Nearest, QRhiSampler::Nearest, QRhiSampler::None,
                                           QRhiSampler::ClampToEdge, QRhiSampler::ClampToEdge ) );
   pGpu->pSampler->build();

   pGpu->pPipeline.reset( pRhi->newGraphicsPipeline() );
   pGpu->pPipeline->setShaderStages( { { QRhiShaderStage::Vertex, shaderVert },
                                       { QRhiShaderStage::Fragment, shaderFrag } } );
   pGpu->pPipeline->setTopology( QRhiGraphicsPipeline::TriangleStrip );
   QRhiVertexInputLayout layout;
   layout.setBindings( { { 4 * sizeof( float ) } } );
   layout.setAttributes( { { 0, 0, QRhiVertexInputAttribute::Float2, 0 },
                           { 0, 1, QRhiVertexInputAttribute::Float2, 2 * sizeof( float ) } } );
   pGpu->pPipeline->setVertexInputLayout( layout );
   pGpu->pPipeline->setRenderPassDescriptor( pGpu->pSwapChainRp.get() );
   // (the bindings are made with the texture, in bMakeTarget(); the pipeline
   // needs a layout-compatible set now)
   pGpu_ = std::move( pGpu );
   bNeedInitialize_ = true;
   sizeTarget_ = QSize();
#ifdef COWKIT_RHI_QT5_HDR
   checkHdr();
#endif
   return true;
}


#ifdef COWKIT_RHI_QT5_HDR
void RhiWidgetQt5 :: setHdrWanted( bool bWanted )
{
   if ( bWanted == bHdrWanted_ ) return;
   bHdrWanted_ = bWanted;
   update();
}


float RhiWidgetQt5 :: fHdrColorsUpTo( float, float fPeak ) const
{
   return fPeak;
}


void RhiWidgetQt5 :: checkHdr()
{
   if ( !pGpu_ || !pGpu_->pSwapChain || !pWindow_->handle() ) return;
   QRhiSwapChain* pSwapChain = pGpu_->pSwapChain.get();
   const bool bPossible = !bHdrRefused_ && api_ == Api::Direct3D11 &&
                          pSwapChain->isFormatSupported( QRhiSwapChain::HDRExtendedSrgbLinear );
   if ( bPossible ) {
      const QRhiSwapChainHdrInfo info = pSwapChain->hdrInfo();
      const float fWhiteNits = std::max( info.sdrWhiteLevel, 1.0f );
      const float fPeakNits = std::max( info.limits.luminanceInNits.maxLuminance, fWhiteNits );
      if ( std::abs( fWhiteNits / 80.0f - fHdrSdrWhite_ ) > 0.01f ||
           std::abs( fPeakNits / 80.0f - fHdrPeak_ ) > 0.01f ) {
         fHdrSdrWhite_ = fWhiteNits / 80.0f;
         fHdrPeak_ = fPeakNits / 80.0f;
         if ( pGpu_->bSwapChainHdr ) update();   // (Windows' SDR brightness was moved)
      }
   }
   if ( bPossible == bHdrPossible_ ) return;
   bHdrPossible_ = bPossible;
   update();
   emit hdrChanged();
}


// the quad through rhiHdr_qt5.frag
bool RhiWidgetQt5 :: bMakeHdrBlit()
{
   Gpu& g = *pGpu_;
   if ( g.pHdrPipeline ) return true;
   QFile fileVert( QStringLiteral( ":/cowkit_rhi_qt5/rhiWidgetBlit_qt5.vert.qsb" ) );
   QFile fileFrag( QStringLiteral( ":/cowkit_rhi_qt5/rhiHdr_qt5.frag.qsb" ) );
   if ( !fileVert.open( QIODevice::ReadOnly ) || !fileFrag.open( QIODevice::ReadOnly ) ) return false;
   const QShader shaderVert = QShader::fromSerialized( fileVert.readAll() );
   const QShader shaderFrag = QShader::fromSerialized( fileFrag.readAll() );
   if ( !shaderVert.isValid() || !shaderFrag.isValid() ) return false;
   QRhi* pRhi = g.pRhi.get();
   g.pHdrParams.reset( pRhi->newBuffer( QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, 4 * sizeof( float ) ) );
   if ( !g.pHdrParams->build() ) return false;
   g.pHdrBindings.reset( pRhi->newShaderResourceBindings() );
   g.pHdrBindings->setBindings( {
      QRhiShaderResourceBinding::sampledTexture( 1, QRhiShaderResourceBinding::FragmentStage,
                                                 g.pColor.get(), g.pSampler.get() ),
      QRhiShaderResourceBinding::uniformBuffer( 2, QRhiShaderResourceBinding::FragmentStage,
                                                g.pHdrParams.get() ) } );
   if ( !g.pHdrBindings->build() ) return false;
   std::unique_ptr<QRhiGraphicsPipeline> pPipeline( pRhi->newGraphicsPipeline() );
   pPipeline->setShaderStages( { { QRhiShaderStage::Vertex, shaderVert },
                                 { QRhiShaderStage::Fragment, shaderFrag } } );
   pPipeline->setTopology( QRhiGraphicsPipeline::TriangleStrip );
   pPipeline->setVertexInputLayout( g.pPipeline->vertexInputLayout() );
   pPipeline->setRenderPassDescriptor( g.pSwapChainRp.get() );
   pPipeline->setShaderResourceBindings( g.pHdrBindings.get() );
   if ( !pPipeline->build() ) return false;
   g.pHdrPipeline = std::move( pPipeline );
   return true;
}
#endif


bool RhiWidgetQt5 :: bMakeTarget( const QSize& size )
{
   Gpu& g = *pGpu_;
   QRhi* pRhi = g.pRhi.get();
   g.pTarget.reset();
   g.pTargetRp.reset();
   g.pDepthStencil.reset();
   g.pMsaa.reset();
#ifdef COWKIT_RHI_QT5_HDR   // (they are for the old texture)
   g.pHdrPipeline.reset();
   g.pHdrBindings.reset();
#endif
   g.pColor.reset();
   g.pColor.reset( pRhi->newTexture( QRhiTexture::RGBA8, size, 1,
                                     QRhiTexture::RenderTarget | QRhiTexture::UsedAsTransferSource ) );
   if ( !g.pColor->build() ) return false;
   QRhiColorAttachment color;
   if ( nSampleCount_ > 1 ) {
      g.pMsaa.reset( pRhi->newRenderBuffer( QRhiRenderBuffer::Color, size, nSampleCount_ ) );
      if ( !g.pMsaa->build() ) return false;
      color.setRenderBuffer( g.pMsaa.get() );
      color.setResolveTexture( g.pColor.get() );
   } else {
      color.setTexture( g.pColor.get() );
   }
   g.pDepthStencil.reset( pRhi->newRenderBuffer( QRhiRenderBuffer::DepthStencil, size, nSampleCount_ ) );
   if ( !g.pDepthStencil->build() ) return false;
   QRhiTextureRenderTargetDescription description( color );
   description.setDepthStencilBuffer( g.pDepthStencil.get() );
   g.pTarget.reset( pRhi->newTextureRenderTarget( description ) );
   g.pTargetRp.reset( g.pTarget->newCompatibleRenderPassDescriptor() );
   g.pTarget->setRenderPassDescriptor( g.pTargetRp.get() );
   if ( !g.pTarget->build() ) return false;

   // the quad samples the new texture
   g.pBindings.reset( pRhi->newShaderResourceBindings() );
   g.pBindings->setBindings( { QRhiShaderResourceBinding::sampledTexture(
                                  1, QRhiShaderResourceBinding::FragmentStage, g.pColor.get(), g.pSampler.get() ) } );
   if ( !g.pBindings->build() ) return false;
   g.pPipeline->setShaderResourceBindings( g.pBindings.get() );
   if ( !g.pPipeline->build() ) return false;
   sizeTarget_ = size;
   return true;
}


void RhiWidgetQt5 :: releaseAll()
{
   if ( !pGpu_ ) return;
   if ( pGpu_->pRhi ) releaseResources();
   pGpu_.reset();
   sizeTarget_ = QSize();
   bNeedInitialize_ = true;
}


void RhiWidgetQt5 :: renderFrame()
{
   if ( !isVisible() || bFailed_ ) return;
   if ( !pGpu_ && !bMakeRhi() ) {
      qWarning( "%s: RhiWidgetQt5: %s", UiSettings::logPrefix(), qPrintable( soFailure_ ) );
      emit renderFailed();
      return;
   }
   Gpu& g = *pGpu_;
   QRhi* pRhi = g.pRhi.get();
#ifdef COWKIT_RHI_QT5_HDR
   const bool bHdrNow = bHdrWanted_ && bHdrPossible_;
   if ( bHdrNow != g.bSwapChainHdr ) {
      g.bSwapChainHdr = bHdrNow;
      g.pSwapChain->setFormat( bHdrNow ? QRhiSwapChain::HDRExtendedSrgbLinear : QRhiSwapChain::SDR );
      g.bHasSwapChain = false;   // (made again, with the other format)
   }
#endif
   if ( !g.bHasSwapChain || g.pSwapChain->currentPixelSize() != g.pSwapChain->surfacePixelSize() ) {
      if ( g.pSwapChain->surfacePixelSize().isEmpty() ) return;
      g.bHasSwapChain = g.pSwapChain->buildOrResize();
      if ( !g.bHasSwapChain ) return;
   }
#ifdef COWKIT_RHI_QT5_HDR
   if ( g.bSwapChainHdr && g.pSwapChain->format() != QRhiSwapChain::HDRExtendedSrgbLinear ) {
      // the system refused scRGB: SDR from now on in this window
      qWarning( "%s: HDR: Windows refused the HDR swap chain; this drawing area stays without HDR", UiSettings::logPrefix() );
      g.bSwapChainHdr = false;
      bHdrRefused_ = true;
      bHdrPossible_ = false;
      emit hdrChanged();
   }
#endif
   QRhi::FrameOpResult result = pRhi->beginFrame( g.pSwapChain.get() );
   if ( result == QRhi::FrameOpSwapChainOutOfDate ) {
      g.bHasSwapChain = g.pSwapChain->buildOrResize();
      if ( !g.bHasSwapChain ) return;
      result = pRhi->beginFrame( g.pSwapChain.get() );
   }
   if ( result == QRhi::FrameOpDeviceLost ) {
      // as QRhi asks: everything made again, with a new QRhi
      releaseAll();
      update();
      return;
   }
   if ( result != QRhi::FrameOpSuccess ) {
      update();
      return;
   }
   QRhiCommandBuffer* pCommandBuffer = g.pSwapChain->currentFrameCommandBuffer();
   const QSize size = g.pSwapChain->currentPixelSize();
   if ( size != sizeTarget_ || !g.pTarget ) {
      if ( !bMakeTarget( size ) ) {
         pRhi->endFrame( g.pSwapChain.get() );
         bFailed_ = true;
         soFailure_ = QStringLiteral( "the render target could not be made" );
         qWarning( "%s: RhiWidgetQt5: %s", UiSettings::logPrefix(), qPrintable( soFailure_ ) );
         emit renderFailed();
         return;
      }
      bNeedInitialize_ = true;
   }
   if ( bNeedInitialize_ ) {
      bNeedInitialize_ = false;
      initialize( pCommandBuffer );
   }
   render( pCommandBuffer );

   // the subclass's texture onto the swap chain
   QRhiResourceUpdateBatch* pUpdates = g.pQuadUpload;
   g.pQuadUpload = nullptr;
   QRhiGraphicsPipeline* pPipeline = g.pPipeline.get();
   QRhiShaderResourceBindings* pBindings = g.pBindings.get();
#ifdef COWKIT_RHI_QT5_HDR
   if ( g.bSwapChainHdr ) {
      if ( bMakeHdrBlit() ) {
         if ( !pUpdates ) pUpdates = pRhi->nextResourceUpdateBatch();
         // rhiHdr_qt5.frag: HDR, white, the brightest color, the UI layer (alpha 0) at white
         const float afParams[ 4 ] = { 1.0f, fHdrSdrWhite_, fHdrColorsUpTo( fHdrSdrWhite_, fHdrPeak_ ), 1.0f };
         pUpdates->updateDynamicBuffer( g.pHdrParams.get(), 0, sizeof( afParams ), afParams );
         pPipeline = g.pHdrPipeline.get();
         pBindings = g.pHdrBindings.get();
      } else {
         qWarning( "%s: HDR: its shader could not be used; this drawing area stays without HDR", UiSettings::logPrefix() );
         bHdrRefused_ = true;
         bHdrPossible_ = false;
         emit hdrChanged();
         update();
      }
   }
#endif
   pCommandBuffer->beginPass( g.pSwapChain->currentFrameRenderTarget(), Qt::black, { 1.0f, 0 }, pUpdates );
   pCommandBuffer->setGraphicsPipeline( pPipeline );
   pCommandBuffer->setViewport( QRhiViewport( 0, 0, float( size.width() ), float( size.height() ) ) );
   pCommandBuffer->setShaderResources( pBindings );
   const QRhiCommandBuffer::VertexInput vertices( g.pQuad.get(), 0 );
   pCommandBuffer->setVertexInput( 0, 1, &vertices );
   pCommandBuffer->draw( 4 );
   pCommandBuffer->endPass();
   pRhi->endFrame( g.pSwapChain.get() );
   emit frameSubmitted();
}


bool RhiWidgetWindowQt5 :: event( QEvent* pEvent )
{
   switch( pEvent->type() ) {
      case QEvent::UpdateRequest:
         pWidget_->renderFrame();
         return true;
      case QEvent::PlatformSurface:
         // the native window goes: the swap chain first
         if ( static_cast<QPlatformSurfaceEvent*>( pEvent )->surfaceEventType() ==
              QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed && pWidget_->pGpu_ &&
              pWidget_->pGpu_->pSwapChain && pWidget_->pGpu_->bHasSwapChain ) {
            pWidget_->pGpu_->bHasSwapChain = false;
            pWidget_->pGpu_->pSwapChain->release();
         }
         break;
      case QEvent::MouseButtonPress:
      case QEvent::MouseButtonRelease:
      case QEvent::MouseButtonDblClick:
      case QEvent::MouseMove:
         forwardMouse( static_cast<QMouseEvent*>( pEvent ) );
         return true;
      case QEvent::Wheel:
         forwardWheel( static_cast<QWheelEvent*>( pEvent ) );
         return true;
      case QEvent::ContextMenu:
         forwardContextMenu( static_cast<QContextMenuEvent*>( pEvent ) );
         return true;
      default:
         break;
   }
   return QWindow::event( pEvent );
}


// Qt hands an event a widget did not take to its parents only for the
// system's own events, so the parents are tried here, the first one first
// (RhiWidgetQt5 itself takes no input)
void RhiWidgetWindowQt5 :: forwardMouse( QMouseEvent* pMouse )
{
   QWidget* pTarget = pWidget_->parentWidget();
   if ( !pTarget ) return;
   if ( pMouse->type() == QEvent::MouseMove && pMouse->buttons() == Qt::NoButton ) {
      if ( pTarget->cursor().shape() != cursor().shape() || pTarget->cursor().shape() == Qt::BitmapCursor )
         setCursor( pTarget->cursor() );
      if ( !pTarget->hasMouseTracking() ) return;
   }
   if ( pMouse->type() == QEvent::MouseButtonPress ) {
      // what a click on the drawing area itself does: its window active, the
      // focus to it (when it takes it)
      if ( pTarget->window() ) pTarget->window()->activateWindow();
      if ( pTarget->focusPolicy() & Qt::ClickFocus ) pTarget->setFocus( Qt::MouseFocusReason );
   }
   QPointF position = QPointF( pWidget_->mapTo( pTarget, QPoint( 0, 0 ) ) ) + pMouse->localPos();
   for( QWidget* pWidget = pTarget; pWidget; ) {
      const QPointF positionInWindow = QPointF( pWidget->window()->mapFromGlobal( pMouse->globalPos() ) );
      QMouseEvent mouse( pMouse->type(), position, positionInWindow, pMouse->screenPos(),
                         pMouse->button(), pMouse->buttons(), pMouse->modifiers(), pMouse->source() );
      mouse.setAccepted( false );
      QCoreApplication::sendEvent( pWidget, &mouse );
      if ( mouse.isAccepted() || pWidget->isWindow() ) {
         pMouse->setAccepted( mouse.isAccepted() );
         return;
      }
      position += QPointF( pWidget->pos() );
      pWidget = pWidget->parentWidget();
   }
}


void RhiWidgetWindowQt5 :: forwardWheel( QWheelEvent* pWheel )
{
   QWidget* pWidget = pWidget_->parentWidget();
   QPointF position = pWidget ? QPointF( pWidget_->mapTo( pWidget, QPoint( 0, 0 ) ) ) + pWheel->position()
                              : QPointF();
   while( pWidget ) {
      QWheelEvent wheel( position, pWheel->globalPosition(), pWheel->pixelDelta(), pWheel->angleDelta(),
                         pWheel->buttons(), pWheel->modifiers(), pWheel->phase(), pWheel->inverted(),
                         pWheel->source() );
      wheel.setAccepted( false );
      QCoreApplication::sendEvent( pWidget, &wheel );
      if ( wheel.isAccepted() || pWidget->isWindow() ) {
         pWheel->setAccepted( wheel.isAccepted() );
         return;
      }
      position += QPointF( pWidget->pos() );
      pWidget = pWidget->parentWidget();
   }
}


void RhiWidgetWindowQt5 :: forwardContextMenu( QContextMenuEvent* pMenu )
{
   QWidget* pWidget = pWidget_->parentWidget();
   QPoint position = pWidget ? pWidget_->mapTo( pWidget, QPoint( 0, 0 ) ) + pMenu->pos() : QPoint();
   while( pWidget ) {
      QContextMenuEvent menu( pMenu->reason(), position, pMenu->globalPos(), pMenu->modifiers() );
      menu.setAccepted( false );
      QCoreApplication::sendEvent( pWidget, &menu );
      if ( menu.isAccepted() || pWidget->isWindow() ) {
         pMenu->setAccepted( menu.isAccepted() );
         return;
      }
      position += pWidget->pos();
      pWidget = pWidget->parentWidget();
   }
}

}   // namespace cowkit::originals
