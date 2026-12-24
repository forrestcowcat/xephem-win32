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

// rhiSpriteLayer_qt.h -- CowKit 0.37.35.55.05 (requested by Forrest Cowcat), from Nestopia Qt's HUD (Hud: MakePipeline,
// SetSprite, DrawSprite, Release; 1.540.49), where it was the port's own code. Pictures (QImages, premultiplied) drawn
// over a QRhi swap chain's frame, in the program's own render pass: the HUD's display and its triangles, a notice,
// anything made with QPainter. One pipeline (premultiplied alpha blending, a triangle strip), one sampler, the
// program's uniform block; each picture a Sprite (its texture, made again only when its size changes; uploaded only
// when it changed; its four vertices).
//
// The program gives the shaders (QShader, from qsb). What they get:
//   * vertices, 8 floats each: x, y in the swap chain's pixels, 0, 1 (Direct3D's pretransformed layout), then the
//     texture's u, v, then two not used (0); a triangle strip: top left, bottom left, top right, bottom right;
//   * binding 0: the program's uniform block (vertex and fragment stages; e.g. the matrix from pixels to clip space);
//   * binding 1: the sprite's texture with the sampler (nearest, clamped).
// QRhi: Qt 6.6's <rhi/qrhi.h> (the private headers before): built with Qt's GuiPrivate.
#ifndef COWKIT_ORIGINALS_RHI_SPRITE_LAYER_QT_H
#define COWKIT_ORIGINALS_RHI_SPRITE_LAYER_QT_H

#include <QRect>
#include <QSize>

QT_FORWARD_DECLARE_CLASS(QImage)
QT_FORWARD_DECLARE_CLASS(QRhi)
QT_FORWARD_DECLARE_CLASS(QRhiBuffer)
QT_FORWARD_DECLARE_CLASS(QRhiCommandBuffer)
QT_FORWARD_DECLARE_CLASS(QRhiGraphicsPipeline)
QT_FORWARD_DECLARE_CLASS(QRhiRenderPassDescriptor)
QT_FORWARD_DECLARE_CLASS(QRhiResourceUpdateBatch)
QT_FORWARD_DECLARE_CLASS(QRhiSampler)
QT_FORWARD_DECLARE_CLASS(QRhiShaderResourceBindings)
QT_FORWARD_DECLARE_CLASS(QRhiTexture)
QT_FORWARD_DECLARE_CLASS(QShader)

namespace cowkit::originals
{
class RhiSpriteLayerQt {
public:
   struct Sprite {
      QRhiTexture* pTexture = nullptr;
      QRhiShaderResourceBindings* pBindings = nullptr;
      QRhiBuffer* pVertices = nullptr;
      QRect rect;            // where (swap chain pixels)
      bool bVisible = false;
      void release();
   };

   RhiSpriteLayerQt() = default;
   ~RhiSpriteLayerQt() { release(); }
   RhiSpriteLayerQt( const RhiSpriteLayerQt& ) = delete;
   RhiSpriteLayerQt& operator=( const RhiSpriteLayerQt& ) = delete;

   // the pipeline for this QRhi and render pass, with a uniform block of nUniformsSize bytes; false: not made (all
   // released). The sprites are the program's: release them first when the QRhi changes
   bool create( QRhi* pRhi, QRhiRenderPassDescriptor* pRenderPass, const QShader& shaderVertex,
                const QShader& shaderFragment, unsigned nUniformsSize );
   void release();
   bool bReady() const { return pPipeline_ != nullptr; }
   // made for these (a program asks: made again when one changed)
   QRhi* rhi() const { return pRhi_; }
   QRhiRenderPassDescriptor* renderPass() const { return pRenderPass_; }
   unsigned nUniformsSize() const { return nUniformsSize_; }

   // the uniform block, this frame
   void setUniforms( QRhiResourceUpdateBatch* pBatch, const void* pData );
   // the sprite shows image at rect (bChanged: the image is not the one uploaded last; a new size uploads anyway);
   // an empty image or rect: it does not show
   void setSprite( Sprite& sprite, QRhiResourceUpdateBatch* pBatch, const QImage& image, bool bChanged, const QRect& rect );
   // in the render pass: the pipeline and the viewport (the swap chain's size in pixels), then the sprites
   void beginDraw( QRhiCommandBuffer* pCb, const QSize& sizePixels );
   void drawSprite( QRhiCommandBuffer* pCb, const Sprite& sprite );

   // the four vertices of rect, in the layout above
   static void fillQuad( float aQuad[4][8], const QRect& rect );

private:
   QRhi* pRhi_ = nullptr;
   QRhiRenderPassDescriptor* pRenderPass_ = nullptr;
   unsigned nUniformsSize_ = 0;
   QRhiGraphicsPipeline* pPipeline_ = nullptr;
   QRhiShaderResourceBindings* pLayout_ = nullptr;   // the pipeline's (a 1 x 1 texture: the sprites' bindings are made like it)
   QRhiTexture* pDummy_ = nullptr;
   QRhiSampler* pSampler_ = nullptr;
   QRhiBuffer* pUniforms_ = nullptr;
};
}  // namespace cowkit::originals

#endif
