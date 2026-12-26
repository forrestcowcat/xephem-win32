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
// rhidraw_qt.cpp -- see rhidraw_qt.h.  CowKit 0.37.35.17, requested by Forrest Cowcat.
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4702)   // in Qt's own headers, as in rhipresent_qt.cpp
#endif
#include "rhidraw_qt.h"

#include <QFile>
#include <QImage>
#include <rhi/qrhi.h>
#ifdef _MSC_VER
#pragma warning(pop)
#endif

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace cowx11 {
namespace be {

namespace {

// a corner as the shaders take it.  The place is there twice: in the target's own coordinates, so that no
// shader needs a uniform, and in pixels, for the clip.  u, v: 0 to 1 of the texture; u < 0: plain colour
struct Corner {
    float x, y, px, py, u, v;
    uint8_t rgba[4];
    float clip[4];
};

QShader shader(const char* path)
{
    QFile f(QString::fromLatin1(path));
    return f.open(QIODevice::ReadOnly) ? QShader::fromSerialized(f.readAll()) : QShader();
}

enum Paint { Over, Invert, Lay, Copy };   // shapes; GXxor; sprites; a finished drawing onto the picture

}  // namespace

class RhiDrawShared {
public:
    explicit RhiDrawShared(QRhi* r) : rhi(r) {}
    ~RhiDrawShared()
    {
        for (auto& p : pipelines)
            delete p.second;
        for (auto& p : pictures)
            p.second.clear();
        delete atlasBinding;
        delete atlas;
        delete layout;
        for (auto& p : passes)
            delete p.second;
        delete layPass;
        delete sampler;
    }

    bool start()
    {
        vs = shader(":/cowkit_x11/rhi/shape.vert.qsb");
        shape = shader(":/cowkit_x11/rhi/shape.frag.qsb");
        sprite = shader(":/cowkit_x11/rhi/sprite.frag.qsb");
        if (!vs.isValid() || !shape.isValid() || !sprite.isValid() || !rhi->isTextureFormatSupported(QRhiTexture::R8) ||
            !rhi->isTextureFormatSupported(QRhiTexture::RGBA8, QRhiTexture::RenderTarget))
            return false;
        bgra = rhi->isTextureFormatSupported(QRhiTexture::BGRA8);
        if (rhi->isFeatureSupported(QRhi::MultisampleRenderBuffer))
            for (int n : rhi->supportedSampleCounts())
                if (n <= 8)
                    samples = std::max(samples, n);
        sampler = rhi->newSampler(QRhiSampler::Nearest, QRhiSampler::Nearest, QRhiSampler::None, QRhiSampler::ClampToEdge,
                                  QRhiSampler::ClampToEdge);
        // rows of a texture that is drawn into begin at the bottom where the frame buffer's y is up (OpenGL)
        flip = rhi->isYUpInFramebuffer() == rhi->isYUpInNDC();
        // what every pipeline is made for: one texture (which one is said when drawing)
        layout = rhi->newShaderResourceBindings();
        layout->setBindings({ QRhiShaderResourceBinding::sampledTexture(0, QRhiShaderResourceBinding::FragmentStage, nullptr, nullptr) });
        return sampler->create() && layout->create();
    }

    // the binding of one texture; nullptr: no memory
    QRhiShaderResourceBindings* bind(QRhiTexture* t)
    {
        QRhiShaderResourceBindings* b = rhi->newShaderResourceBindings();
        b->setBindings({ QRhiShaderResourceBinding::sampledTexture(0, QRhiShaderResourceBinding::FragmentStage, t, sampler) });
        if (b->create())
            return b;
        delete b;
        return nullptr;
    }

    bool takeAtlas(const win32rhi::Atlas& a, QRhiResourceUpdateBatch* u)
    {
        if (!atlas) {
            const QSize size = a.texels ? QSize(a.w, a.h) : QSize(1, 1);
            if (std::max(size.width(), size.height()) > rhi->resourceLimit(QRhi::TextureSizeMax))
                return false;
            atlas = rhi->newTexture(QRhiTexture::R8, size);
            if (!atlas->create() || !(atlasBinding = bind(atlas))) {
                delete atlas;
                atlas = nullptr;
                return false;
            }
            epoch = a.epoch + 1;           // nothing of it is there
            added = 0;
        } else if (a.texels && atlas->pixelSize() != QSize(a.w, a.h)) {
            delete atlasBinding;           // it was the small one, for drawings without text
            delete atlas;
            atlasBinding = nullptr;
            atlas = nullptr;
            return takeAtlas(a, u);
        }
        if (!a.texels)
            return true;
        if (epoch != a.epoch) {
            epoch = a.epoch;
            added = 0;
        }
        QList<QRhiTextureUploadEntry> list;
        for (; added < a.nAdded; ++added) {
            const win32rhi::Rect& r = a.added[added];
            if (r.w <= 0 || r.h <= 0)
                continue;
            QByteArray rows(static_cast<qsizetype>(r.w) * r.h, Qt::Uninitialized);
            for (int y = 0; y < r.h; ++y)
                std::copy_n(a.texels + static_cast<size_t>(r.y + y) * static_cast<size_t>(a.w) + r.x, r.w,
                            reinterpret_cast<uint8_t*>(rows.data()) + static_cast<size_t>(y) * static_cast<size_t>(r.w));
            QRhiTextureSubresourceUploadDescription s(rows);
            s.setDataStride(static_cast<quint32>(r.w));
            s.setSourceSize(QSize(r.w, r.h));
            s.setDestinationTopLeft(QPoint(r.x, r.y));
            list.append(QRhiTextureUploadEntry(0, 0, s));
        }
        if (!list.isEmpty()) {
            QRhiTextureUploadDescription up;
            up.setEntries(list.cbegin(), list.cend());
            u->uploadTexture(atlas, up);
        }
        return true;
    }

    QRhiShaderResourceBindings* take(const win32rhi::Picture& p, QRhiResourceUpdateBatch* u)
    {
        const auto i = pictures.find(p.id);
        if (i != pictures.end()) {
            i->second.used = turn;
            return i->second.binding;
        }
        const int most = rhi->resourceLimit(QRhi::TextureSizeMax);
        if (p.w <= 0 || p.h <= 0 || p.w > most || p.h > most)
            return nullptr;
        Kept k;
        k.texture = rhi->newTexture(bgra ? QRhiTexture::BGRA8 : QRhiTexture::RGBA8, QSize(p.w, p.h));
        if (!k.texture->create() || !(k.binding = bind(k.texture))) {
            k.clear();
            return nullptr;
        }
        const QImage as(reinterpret_cast<const uchar*>(p.pixels), p.w, p.h, p.w * 4, QImage::Format_ARGB32_Premultiplied);
        // (a copy: the caller's pixels may go before the batch is carried out)
        u->uploadTexture(k.texture, bgra ? as.copy() : as.convertToFormat(QImage::Format_RGBA8888_Premultiplied));
        k.used = turn;
        pictures.emplace(p.id, k);
        return k.binding;
    }
    void sweep()                           // pictures not drawn for some frames go
    {
        ++turn;
        for (auto i = pictures.begin(); i != pictures.end();)
            if (turn - i->second.used > 30) {
                i->second.clear();
                i = pictures.erase(i);
            } else
                ++i;
    }

    QRhiGraphicsPipeline* pipeline(Paint how, bool picture, int n, QRhiRenderPassDescriptor* pass)
    {
        const int key = how * 100 + (picture ? 50 : 0) + n;
        const auto i = pipelines.find(key);
        if (i != pipelines.end())
            return i->second;
        QRhiGraphicsPipeline* p = rhi->newGraphicsPipeline();
        p->setTopology(QRhiGraphicsPipeline::Triangles);
        p->setCullMode(QRhiGraphicsPipeline::None);
        p->setSampleCount(n);
        p->setShaderStages({ { QRhiShaderStage::Vertex, vs }, { QRhiShaderStage::Fragment, picture ? sprite : shape } });
        QRhiVertexInputLayout in;
        in.setBindings({ { sizeof(Corner) } });
        in.setAttributes({ { 0, 0, QRhiVertexInputAttribute::Float4, offsetof(Corner, x) },
                           { 0, 1, QRhiVertexInputAttribute::Float2, offsetof(Corner, u) },
                           { 0, 2, QRhiVertexInputAttribute::UNormByte4, offsetof(Corner, rgba) },
                           { 0, 3, QRhiVertexInputAttribute::Float4, offsetof(Corner, clip) } });
        p->setVertexInputLayout(in);
        // colours are multiplied by their coverage; the target's alpha (HDR's mark) stays, but goes where a sprite is
        QRhiGraphicsPipeline::TargetBlend b;
        b.enable = how != Copy;
        b.srcColor = how == Invert ? QRhiGraphicsPipeline::OneMinusDstColor : QRhiGraphicsPipeline::One;
        b.dstColor = how == Invert ? QRhiGraphicsPipeline::OneMinusSrcColor : QRhiGraphicsPipeline::OneMinusSrcAlpha;
        b.srcAlpha = QRhiGraphicsPipeline::Zero;
        b.dstAlpha = how == Lay ? QRhiGraphicsPipeline::OneMinusSrcAlpha : QRhiGraphicsPipeline::One;
        p->setTargetBlends({ b });
        p->setShaderResourceBindings(layout);
        p->setRenderPassDescriptor(pass);
        if (!p->create()) {
            delete p;
            return nullptr;
        }
        pipelines[key] = p;
        return p;
    }

    // samples a pixel, up to those asked for; refused: could not be made
    int most(int asked) const
    {
        int n = 1;
        for (int k = 2; k <= std::min(asked, samples); k *= 2)
            if (!(refused & k))
                n = k;
        return n;
    }

    void place(Corner& c, float x, float y, int w, int h) const
    {
        c.px = x;
        c.py = y;
        c.x = x * 2.0f / static_cast<float>(w) - 1.0f;
        c.y = flip ? y * 2.0f / static_cast<float>(h) - 1.0f : 1.0f - y * 2.0f / static_cast<float>(h);
    }

    struct Kept {
        QRhiTexture* texture = nullptr;
        QRhiShaderResourceBindings* binding = nullptr;
        unsigned used = 0;
        void clear()
        {
            delete binding;
            delete texture;
            binding = nullptr;
            texture = nullptr;
        }
    };
    QRhi* rhi;
    bool bgra = true, flip = false;
    int samples = 1, refused = 0;
    QShader vs, shape, sprite;
    QRhiSampler* sampler = nullptr;
    QRhiShaderResourceBindings *atlasBinding = nullptr, *layout = nullptr;
    QRhiTexture* atlas = nullptr;
    unsigned epoch = 0;
    int added = 0;
    std::map<uint64_t, Kept> pictures;
    unsigned turn = 0;
    std::map<int, QRhiGraphicsPipeline*> pipelines;
    std::map<int, QRhiRenderPassDescriptor*> passes;   // a drawing's, by its samples
    QRhiRenderPassDescriptor* layPass = nullptr;       // the window's picture's
};

std::shared_ptr<RhiDrawShared> newRhiDraw(QRhi* rhi)
{
    std::shared_ptr<RhiDrawShared> s = std::make_shared<RhiDrawShared>(rhi);
    return s->start() ? s : nullptr;
}

int rhiDrawSamples(const RhiDrawShared& s) { return s.samples; }

namespace {

// vertices on the card
struct Corners {
    QRhiBuffer* buffer = nullptr;
    quint32 room = 0;
    bool take(QRhi* rhi, const std::vector<Corner>& v, QRhiResourceUpdateBatch* u)
    {
        const quint32 bytes = static_cast<quint32>(v.size() * sizeof(Corner));
        if (!bytes)
            return true;
        if (bytes > room) {
            clear();
            buffer = rhi->newBuffer(QRhiBuffer::Static, QRhiBuffer::VertexBuffer, bytes + bytes / 2);
            if (!buffer->create()) {
                clear();
                return false;
            }
            room = bytes + bytes / 2;
        }
        u->uploadStaticBuffer(buffer, 0, bytes, v.data());
        return true;
    }
    void clear()
    {
        delete buffer;
        buffer = nullptr;
        room = 0;
    }
};

struct Run {                               // triangles drawn with one pipeline and one texture
    QRhiGraphicsPipeline* pipeline;
    QRhiShaderResourceBindings* binding;
    quint32 first, count;
};

void drawRuns(QRhiCommandBuffer* cb, const std::vector<Run>& runs, QRhiBuffer* corners, const QSize& size)
{
    bool begun = false;
    for (const Run& r : runs) {
        cb->setGraphicsPipeline(r.pipeline);
        if (!begun) {
            cb->setViewport({ 0, 0, static_cast<float>(size.width()), static_cast<float>(size.height()) });
            begun = true;
        }
        cb->setShaderResources(r.binding);
        const QRhiCommandBuffer::VertexInput in(corners, 0);
        cb->setVertexInput(0, 1, &in);
        cb->draw(r.count, 1, r.first);
    }
}

// a drawing on the card: the samples it is drawn with, and the finished picture
struct Card {
    int w = 0, h = 0, samples = 0;
    bool ready = false, bright = false, used = false, fresh = false;
    QRhiRenderBuffer* many = nullptr;
    QRhiTexture* one = nullptr;
    QRhiTextureRenderTarget* target = nullptr;
    QRhiShaderResourceBindings* binding = nullptr;
    Corners corners;
    std::vector<Run> runs;
    void clear()
    {
        delete binding;
        delete target;
        delete many;
        delete one;
        binding = nullptr;
        target = nullptr;
        many = nullptr;
        one = nullptr;
        corners.clear();
        runs.clear();
        w = h = samples = 0;
        ready = fresh = false;
    }
};

}  // namespace

struct RhiDrawer::Impl {
    std::shared_ptr<RhiDrawShared> s;
    std::map<const void*, Card> cards;
    quint64 onto = 0;                      // the window's picture, by QRhi's number
    QRhiTextureRenderTarget* ontoTarget = nullptr;
    QSize ontoSize;
    Corners corners;                       // the drawings' places and the sprites
    std::vector<Run> runs;
    std::vector<Corner> made;

    bool target(Card& c, const win32rhi::Drawing& g, int samples)
    {
        if (c.target && c.w == g.w && c.h == g.h && c.samples == samples)
            return true;
        c.clear();
        QRhi* rhi = s->rhi;
        const QSize size(g.w, g.h);
        if (std::max(g.w, g.h) > rhi->resourceLimit(QRhi::TextureSizeMax))
            return false;
        c.one = rhi->newTexture(QRhiTexture::RGBA8, size, 1, QRhiTexture::RenderTarget);
        if (!c.one->create())
            return false;
        QRhiColorAttachment a;
        if (samples > 1) {
            c.many = rhi->newRenderBuffer(QRhiRenderBuffer::Color, size, samples, {}, QRhiTexture::RGBA8);
            if (!c.many->create())
                return false;
            a.setRenderBuffer(c.many);
            a.setResolveTexture(c.one);
        } else
            a.setTexture(c.one);
        c.target = rhi->newTextureRenderTarget(QRhiTextureRenderTargetDescription(a));
        QRhiRenderPassDescriptor*& pass = s->passes[samples];
        if (!pass)
            pass = c.target->newCompatibleRenderPassDescriptor();
        c.target->setRenderPassDescriptor(pass);
        c.binding = s->bind(c.one);
        if (!c.binding || !c.target->create())
            return false;
        c.w = g.w;
        c.h = g.h;
        c.samples = samples;
        return true;
    }

    bool fill(Card& c, const win32rhi::Drawing& g, const win32rhi::Atlas& atlas, QRhiResourceUpdateBatch* u)
    {
        c.ready = false;
        c.runs.clear();
        made.clear();
        made.reserve(static_cast<size_t>(std::max(g.nVertices, 0)));
        for (int i = 0; i < g.nBatches; ++i) {
            const win32rhi::Batch& b = g.batches[i];
            if (b.count <= 0)
                continue;
            const win32rhi::Picture* p = b.picture >= 0 ? &g.pictures[b.picture] : nullptr;
            Run r;
            r.binding = p ? s->take(*p, u) : s->atlasBinding;
            r.pipeline = s->pipeline(b.invert ? Invert : Over, p != nullptr, c.samples, s->passes[c.samples]);
            if (!r.binding || !r.pipeline)
                return false;
            r.first = static_cast<quint32>(made.size());
            r.count = static_cast<quint32>(b.count);
            const float w = static_cast<float>(p ? p->w : std::max(atlas.w, 1)), h = static_cast<float>(p ? p->h : std::max(atlas.h, 1));
            for (const win32rhi::Vertex *v = g.vertices + b.first, *end = v + b.count; v != end; ++v) {
                Corner k;
                s->place(k, v->x, v->y, g.w, g.h);
                k.u = v->u < 0.0f ? -1.0f : v->u / w;
                k.v = v->u < 0.0f ? 0.0f : v->v / h;
                std::copy_n(v->rgba, 4, k.rgba);
                std::copy_n(v->clip, 4, k.clip);
                if (p)
                    k.rgba[3] = 0;         // its own pixels, all of them seen
                made.push_back(k);
            }
            c.runs.push_back(r);
        }
        c.bright = g.bright;
        c.fresh = c.corners.take(s->rhi, made, u);
        return c.fresh;
    }

    // a rectangle of `size`, its texture's top left at x, y; seen within x0, y0, x1, y1
    void quad(int x, int y, const QSize& size, int x0, int y0, int x1, int y1)
    {
        static const int corner[6][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 0 }, { 1, 1 }, { 0, 1 } };
        for (const auto& c : corner) {
            Corner k;
            s->place(k, static_cast<float>(x + c[0] * size.width()), static_cast<float>(y + c[1] * size.height()), ontoSize.width(),
                     ontoSize.height());
            k.u = static_cast<float>(c[0]);
            k.v = static_cast<float>(c[1]);
            std::fill_n(k.rgba, 4, static_cast<uint8_t>(255));   // with the texture's own alpha
            k.clip[0] = static_cast<float>(x0);
            k.clip[1] = static_cast<float>(y0);
            k.clip[2] = static_cast<float>(x1);
            k.clip[3] = static_cast<float>(y1);
            made.push_back(k);
        }
    }
};

RhiDrawer::RhiDrawer(std::shared_ptr<RhiDrawShared> s) : d(new Impl) { d->s = std::move(s); }

RhiDrawer::~RhiDrawer()
{
    for (auto& c : d->cards)
        c.second.clear();
    d->corners.clear();
    delete d->ontoTarget;
}

bool RhiDrawer::prepare(const win32rhi::Drawn& g, QRhiTexture* onto, QRhiResourceUpdateBatch* u)
{
    RhiDrawShared& s = *d->s;
    QRhi* rhi = s.rhi;
    d->runs.clear();
    for (auto& c : d->cards)
        c.second.used = c.second.fresh = false;
    if (!s.takeAtlas(g.atlas, u))
        return false;
    if (!d->ontoTarget || d->onto != onto->globalResourceId()) {
        delete d->ontoTarget;
        d->ontoTarget = rhi->newTextureRenderTarget(QRhiTextureRenderTargetDescription(QRhiColorAttachment(onto)),
                                                    QRhiTextureRenderTarget::PreserveColorContents);
        if (!s.layPass)
            s.layPass = d->ontoTarget->newCompatibleRenderPassDescriptor();
        d->ontoTarget->setRenderPassDescriptor(s.layPass);
        if (!d->ontoTarget->create()) {
            delete d->ontoTarget;
            d->ontoTarget = nullptr;
            return false;
        }
        d->onto = onto->globalResourceId();
    }
    d->ontoSize = onto->pixelSize();
    int samples = s.most(g.samples);
    for (int i = 0; i < g.nDrawings; ++i) {
        const win32rhi::Drawing& a = g.drawings[i];
        Card& c = d->cards[a.key];
        c.used = true;
        if (a.w <= 0 || a.h <= 0)
            continue;
        if (!a.fresh && c.ready && c.w == a.w && c.h == a.h && c.samples == samples && c.bright == a.bright)
            continue;
        // (Direct3D says 2, 4 and 8 are there, always; which of them really are comes out here)
        while (!d->target(c, a, samples)) {
            c.clear();
            if (samples == 1)
                return false;
            s.refused |= samples;
            samples = s.most(g.samples);
        }
        if (!d->fill(c, a, g.atlas, u))
            return false;
    }
    for (auto i = d->cards.begin(); i != d->cards.end();)
        if (!i->second.used) {
            i->second.clear();
            i = d->cards.erase(i);
        } else
            ++i;
    d->made.clear();
    const QSize whole = d->ontoSize;
    const auto run = [&](Paint how, QRhiShaderResourceBindings* b) {
        const Run r = { s.pipeline(how, true, 1, s.layPass), b, static_cast<quint32>(d->made.size()) - 6u, 6u };
        d->runs.push_back(r);
        return r.pipeline && r.binding;
    };
    for (int i = 0; i < g.nDrawings; ++i) {
        const win32rhi::Drawing& a = g.drawings[i];
        const int x0 = std::max(0, a.at.x), y0 = std::max(0, a.at.y);
        const int x1 = std::min(whole.width(), a.at.x + std::min(a.at.w, a.w)), y1 = std::min(whole.height(), a.at.y + std::min(a.at.h, a.h));
        if (x1 <= x0 || y1 <= y0)
            continue;
        d->quad(a.at.x, a.at.y, QSize(a.w, a.h), x0, y0, x1, y1);
        if (!run(Copy, d->cards[a.key].binding))
            return false;
    }
    for (int i = 0; i < g.nSprites; ++i) {
        const win32rhi::Sprite& p = g.sprites[i];
        d->quad(p.x, p.y, QSize(p.picture.w, p.picture.h), p.clip.x, p.clip.y, p.clip.x + p.clip.w, p.clip.y + p.clip.h);
        if (!run(Lay, s.take(p.picture, u)))
            return false;
    }
    if (!d->corners.take(rhi, d->made, u))
        return false;
    s.sweep();
    return true;
}

void RhiDrawer::draw(QRhiCommandBuffer* cb, QRhiResourceUpdateBatch*& u)
{
    for (auto& e : d->cards) {
        Card& c = e.second;
        if (!c.fresh)
            continue;
        cb->beginPass(c.target, QColor(0, 0, 0, c.bright ? 255 : 0), { 1.0f, 0 }, u);
        u = nullptr;
        drawRuns(cb, c.runs, c.corners.buffer, QSize(c.w, c.h));
        cb->endPass();
        c.fresh = false;
        c.ready = true;
        c.runs.clear();                    // their pictures may go
    }
    if (d->runs.empty())
        return;
    cb->beginPass(d->ontoTarget, Qt::black, { 1.0f, 0 }, u);
    u = nullptr;
    drawRuns(cb, d->runs, d->corners.buffer, d->ontoSize);
    cb->endPass();
}

}  // namespace be
}  // namespace cowx11
