/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt port of
 * Nestopia (nestopia-qt), where it was the port's own code (Nestopia has nothing of it); no
 * Nestopia code is used.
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

// rhiSpriteLayer_qt.cpp -- see rhiSpriteLayer_qt.h. CowKit 0.37.35.55.05, requested by Forrest Cowcat; the code as it
// was in Nestopia Qt 1.540.49-103's NstQtHud.cpp.

#include <cowkit_originals/rhi/rhiSpriteLayer_qt.h>

#include <QImage>
#include <QtGlobal>
#if QT_VERSION >= QT_VERSION_CHECK( 6, 6, 0 )
#include <rhi/qrhi.h>
#else
#include <QtGui/private/qrhi_p.h>
#endif
#include <algorithm>

namespace cowkit::originals
{
void RhiSpriteLayerQt::Sprite :: release()
{
   delete pBindings; pBindings = nullptr;
   delete pVertices; pVertices = nullptr;
   delete pTexture;  pTexture = nullptr;
   rect = QRect();
   bVisible = false;
}


void RhiSpriteLayerQt :: release()
{
   delete pPipeline_; pPipeline_ = nullptr;
   delete pLayout_;   pLayout_ = nullptr;
   delete pDummy_;    pDummy_ = nullptr;
   delete pSampler_;  pSampler_ = nullptr;
   delete pUniforms_; pUniforms_ = nullptr;
   nUniformsSize_ = 0;
   pRhi_ = nullptr;
   pRenderPass_ = nullptr;
}


bool RhiSpriteLayerQt :: create( QRhi* pRhi, QRhiRenderPassDescriptor* pRenderPass, const QShader& shaderVertex,
                                 const QShader& shaderFragment, unsigned nUniformsSize )
{
   release();
   if ( !pRhi || !pRenderPass || !shaderVertex.isValid() || !shaderFragment.isValid() ) return false;
   pRhi_ = pRhi;
   pRenderPass_ = pRenderPass;
   nUniformsSize_ = nUniformsSize;

   pSampler_ = pRhi->newSampler( QRhiSampler::Nearest, QRhiSampler::Nearest, QRhiSampler::None, QRhiSampler::ClampToEdge, QRhiSampler::ClampToEdge );
   pUniforms_ = pRhi->newBuffer( QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, nUniformsSize );
   pDummy_ = pRhi->newTexture( QRhiTexture::RGBA8, QSize( 1, 1 ) );
   if ( !pSampler_->create() || !pUniforms_->create() || !pDummy_->create() ) {
      release();
      return false;
   }

   pLayout_ = pRhi->newShaderResourceBindings();
   pLayout_->setBindings( {
      QRhiShaderResourceBinding::uniformBuffer( 0, QRhiShaderResourceBinding::VertexStage | QRhiShaderResourceBinding::FragmentStage, pUniforms_ ),
      QRhiShaderResourceBinding::sampledTexture( 1, QRhiShaderResourceBinding::FragmentStage, pDummy_, pSampler_ )
   } );
   if ( !pLayout_->create() ) {
      release();
      return false;
   }

   pPipeline_ = pRhi->newGraphicsPipeline();
   // premultiplied alpha
   QRhiGraphicsPipeline::TargetBlend blend;
   blend.enable = true;
   blend.srcColor = QRhiGraphicsPipeline::One;
   blend.dstColor = QRhiGraphicsPipeline::OneMinusSrcAlpha;
   blend.srcAlpha = QRhiGraphicsPipeline::One;
   blend.dstAlpha = QRhiGraphicsPipeline::OneMinusSrcAlpha;
   pPipeline_->setTargetBlends( { blend } );
   pPipeline_->setTopology( QRhiGraphicsPipeline::TriangleStrip );
   pPipeline_->setShaderStages( {
      { QRhiShaderStage::Vertex, shaderVertex },
      { QRhiShaderStage::Fragment, shaderFragment }
   } );
   QRhiVertexInputLayout input;
   input.setBindings( { { 8 * sizeof( float ) } } );
   input.setAttributes( {
      { 0, 0, QRhiVertexInputAttribute::Float4, 0 },
      { 0, 1, QRhiVertexInputAttribute::Float2, 4 * sizeof( float ) },
      { 0, 2, QRhiVertexInputAttribute::Float2, 6 * sizeof( float ) }
   } );
   pPipeline_->setVertexInputLayout( input );
   pPipeline_->setShaderResourceBindings( pLayout_ );
   pPipeline_->setRenderPassDescriptor( pRenderPass );
   if ( !pPipeline_->create() ) {
      release();
      return false;
   }
   return true;
}


void RhiSpriteLayerQt :: setUniforms( QRhiResourceUpdateBatch* pBatch, const void* pData )
{
   if ( pBatch && pUniforms_ && pData ) pBatch->updateDynamicBuffer( pUniforms_, 0, nUniformsSize_, pData );
}


void RhiSpriteLayerQt :: fillQuad( float aQuad[4][8], const QRect& rect )
{
   const float fL = float( rect.left() ), fT = float( rect.top() );
   const float fR = fL + float( rect.width() ), fB = fT + float( rect.height() );
   const float aaQuad[4][8] = {
      { fL, fT, 0, 1, 0, 0, 0, 0 },
      { fL, fB, 0, 1, 0, 1, 0, 0 },
      { fR, fT, 0, 1, 1, 0, 0, 0 },
      { fR, fB, 0, 1, 1, 1, 0, 0 }
   };
   std::copy( &aaQuad[0][0], &aaQuad[0][0] + 32, &aQuad[0][0] );
}


void RhiSpriteLayerQt :: setSprite( Sprite& sprite, QRhiResourceUpdateBatch* pBatch, const QImage& image, bool bChanged, const QRect& rect )
{
   sprite.bVisible = false;
   if ( image.isNull() || rect.isEmpty() || !pRhi_ || !pBatch ) return;

   if ( !sprite.pTexture || sprite.pTexture->pixelSize() != image.size() ) {
      delete sprite.pBindings;
      delete sprite.pTexture;
      sprite.pBindings = nullptr;
      sprite.pTexture = pRhi_->newTexture( QRhiTexture::RGBA8, image.size() );
      if ( !sprite.pTexture->create() ) {
         sprite.release();
         return;
      }
      sprite.pBindings = pRhi_->newShaderResourceBindings();
      sprite.pBindings->setBindings( {
         QRhiShaderResourceBinding::uniformBuffer( 0, QRhiShaderResourceBinding::VertexStage | QRhiShaderResourceBinding::FragmentStage, pUniforms_ ),
         QRhiShaderResourceBinding::sampledTexture( 1, QRhiShaderResourceBinding::FragmentStage, sprite.pTexture, pSampler_ )
      } );
      if ( !sprite.pBindings->create() ) {
         sprite.release();
         return;
      }
      bChanged = true;
   }

   if ( !sprite.pVertices ) {
      sprite.pVertices = pRhi_->newBuffer( QRhiBuffer::Dynamic, QRhiBuffer::VertexBuffer, 4 * 8 * sizeof( float ) );
      if ( !sprite.pVertices->create() ) {
         sprite.release();
         return;
      }
   }

   if ( bChanged ) pBatch->uploadTexture( sprite.pTexture, image.convertToFormat( QImage::Format_RGBA8888_Premultiplied ) );

   float aQuad[4][8];
   fillQuad( aQuad, rect );
   pBatch->updateDynamicBuffer( sprite.pVertices, 0, sizeof( aQuad ), aQuad );
   sprite.rect = rect;
   sprite.bVisible = true;
}


void RhiSpriteLayerQt :: beginDraw( QRhiCommandBuffer* pCb, const QSize& sizePixels )
{
   if ( !pPipeline_ || !pCb ) return;
   pCb->setGraphicsPipeline( pPipeline_ );
   pCb->setViewport( QRhiViewport( 0, 0, float( sizePixels.width() ), float( sizePixels.height() ) ) );
}


void RhiSpriteLayerQt :: drawSprite( QRhiCommandBuffer* pCb, const Sprite& sprite )
{
   if ( !pCb || !sprite.bVisible || !sprite.pBindings || !sprite.pVertices ) return;
   pCb->setShaderResources( sprite.pBindings );
   const QRhiCommandBuffer::VertexInput input( sprite.pVertices, 0 );
   pCb->setVertexInput( 0, 1, &input );
   pCb->draw( 4 );
}
}  // namespace cowkit::originals
