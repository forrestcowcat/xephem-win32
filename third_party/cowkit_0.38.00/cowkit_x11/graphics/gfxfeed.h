/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11/graphics (0.37.35.10): a drawing kept as shapes, for a graphics card
 * to draw smoothly, where the program draws by X's rules. For Forrest Cowcat. No Qt, no X.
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
// gfxhud.cpp -- see gfxhud.h.  CowKit 0.37.35.08, requested by Forrest Cowcat.
#include "gfxhud.h"
// gfxscene.h -- the "drawn by the GPU" mode's list of shapes.  CowKit 0.37.35.10, requested by Forrest
// gfxfeed.h -- a GpuFrame (gfxscene.h) as win32rhi's Drawn.  CowKit 0.37.35.10, requested by Forrest Cowcat.
// Included by the two places that present with Win32RHI: cowkit_x11/win32/backend_win32.cpp and
// cowkit_motif/Xlib/XPresenter_win32rhi.cpp.
#ifndef COWKIT_X11_GRAPHICS_GFXFEED_H
#define COWKIT_X11_GRAPHICS_GFXFEED_H

#include "gfxscene.h"
#include "../../win32rhi/win32rhi.h"

#include <cstddef>
#include <map>
#include <vector>

namespace cowkit::graphics {

// One window's; it keeps the triangles until a Scene changes.
class Feeder {
public:
    // nullptr: its text does not fit the atlas; show the pixels
    const win32rhi::Drawn* feed(const GpuFrame& f)
    {
        static_assert(sizeof(SceneVertex) == sizeof(win32rhi::Vertex) && offsetof(SceneVertex, clip) == offsetof(win32rhi::Vertex, clip) &&
                      offsetof(SceneVertex, rgba) == offsetof(win32rhi::Vertex, rgba), "the same corners");
        static_assert(sizeof(SceneAtlas::Added) == sizeof(win32rhi::Rect), "x, y, w, h");
        for (auto& k : kept_)
            k.second.used = false;
        for (int attempt = 0;; ++attempt) {
            for (const GpuFrame::Part& p : f.parts) {
                Kept& k = kept_[p.key];
                k.used = true;
                if (k.scene == p.scene && k.serial == p.scene->serial() && k.epoch == sceneAtlas().round)
                    continue;
                if (!p.scene->mesh(k.mesh)) {
                    kept_.clear();
                    return nullptr;
                }
                k.scene = p.scene;
                k.serial = p.scene->serial();
                k.epoch = sceneAtlas().round;
                k.fresh = true;
                k.pictures.clear();
                k.batches.clear();
                for (const SceneBatch& b : k.mesh.batches) {
                    win32rhi::Batch o;
                    o.first = b.first;
                    o.count = b.count;
                    o.invert = b.invert;
                    if (b.picture) {
                        o.picture = static_cast<int>(k.pictures.size());
                        win32rhi::Picture q;
                        q.id = b.picture->id;
                        q.pixels = b.picture->px.data();
                        q.w = b.picture->w;
                        q.h = b.picture->h;
                        k.pictures.push_back(q);
                    }
                    k.batches.push_back(o);
                }
            }
            bool same = true;                        // a later one may have emptied the atlas
            for (const GpuFrame::Part& p : f.parts)
                same = same && kept_[p.key].epoch == sceneAtlas().round;
            if (same)
                break;
            if (attempt == 1) {
                kept_.clear();
                return nullptr;
            }
        }
        for (auto i = kept_.begin(); i != kept_.end();)
            i = i->second.used ? std::next(i) : kept_.erase(i);
        drawings_.clear();
        for (const GpuFrame::Part& p : f.parts) {
            Kept& k = kept_[p.key];
            win32rhi::Drawing d;
            d.at = {p.at.x, p.at.y, p.at.w, p.at.h};
            d.w = p.scene->width();
            d.h = p.scene->height();
            d.key = p.key;
            d.fresh = k.fresh;
            d.bright = p.bright;
            d.vertices = reinterpret_cast<const win32rhi::Vertex*>(k.mesh.vertices.data());
            d.nVertices = static_cast<int>(k.mesh.vertices.size());
            d.batches = k.batches.data();
            d.nBatches = static_cast<int>(k.batches.size());
            d.pictures = k.pictures.data();
            d.nPictures = static_cast<int>(k.pictures.size());
            drawings_.push_back(d);
        }
        sprites_.clear();
        for (const GpuFrame::Over& o : f.overs) {
            win32rhi::Sprite s;
            s.picture.id = o.id;
            s.picture.pixels = o.image->px.data();
            s.picture.w = o.image->w;
            s.picture.h = o.image->h;
            s.x = o.x;
            s.y = o.y;
            s.clip = {o.clip.x, o.clip.y, o.clip.w, o.clip.h};
            sprites_.push_back(s);
        }
        const SceneAtlas& a = sceneAtlas();
        drawn_.drawings = drawings_.data();
        drawn_.nDrawings = static_cast<int>(drawings_.size());
        drawn_.sprites = sprites_.data();
        drawn_.nSprites = static_cast<int>(sprites_.size());
        drawn_.atlas.texels = a.texels.empty() ? nullptr : a.texels.data();
        drawn_.atlas.w = SceneAtlas::W;
        drawn_.atlas.h = SceneAtlas::H;
        drawn_.atlas.epoch = a.round;
        drawn_.atlas.added = reinterpret_cast<const win32rhi::Rect*>(a.added.data());
        drawn_.atlas.nAdded = static_cast<int>(a.added.size());
        drawn_.samples = f.samples;
        return &drawn_;
    }
    void shown()                                     // it is on the card now
    {
        for (auto& k : kept_)
            k.second.fresh = false;
    }

private:
    struct Kept {
        const Scene* scene = nullptr;
        unsigned serial = 0, epoch = 0;
        bool fresh = true, used = true;
        SceneMesh mesh;
        std::vector<win32rhi::Picture> pictures;
        std::vector<win32rhi::Batch> batches;
    };
    std::map<const void*, Kept> kept_;
    std::vector<win32rhi::Drawing> drawings_;
    std::vector<win32rhi::Sprite> sprites_;
    win32rhi::Drawn drawn_;
};

}  // namespace cowkit::graphics

#endif
