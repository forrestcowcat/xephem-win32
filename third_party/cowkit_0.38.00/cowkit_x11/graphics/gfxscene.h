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
// Cowcat: "gpu 直画模式，不严格像素对齐，这样也就能加 MSAA 了".
// A Scene is what was drawn on a drawable since it was last wiped, as shapes instead of pixels: lines, arcs
// and polygons as triangles with fractions of a pixel, text as coverage masks, pictures as they are.  The
// pixels are still drawn as before (XGetImage, printing and saving use them, and the picture on the screen
// whenever a Scene can not be shown); core/scenetap.h puts every drawing call in both.
// X puts a pixel's centre at whole coordinates, a graphics card at halves: shapes are moved by 1/2; filled
// rectangles, text and pictures are whole pixels in both and stay sharp.
// Portable C++17; one thread.
#ifndef COWKIT_X11_GRAPHICS_GFXSCENE_H
#define COWKIT_X11_GRAPHICS_GFXSCENE_H

#include "gfxhud.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace cowkit::graphics {

// Whether drawing goes into Scenes now; setGpuDrawing: off forgets them all (generation: which forgetting).
struct GpuDrawing { bool on = false; unsigned generation = 0; };
extern GpuDrawing gpuDrawing;
void setGpuDrawing(bool);

// a corner of a triangle.  u < 0: plain colour; else the texel of the atlas (coverage) or of the batch's picture.
// Only what lies in clip (x0, y0, x1, y1) is drawn.
struct SceneVertex {
    float x, y, u, v;
    uint8_t rgba[4];
    int16_t clip[4];
};

struct ScenePicture {
    uint64_t id = 0;                 // no two have the same
    int w = 0, h = 0;
    std::vector<uint32_t> px;        // 0x00RRGGBB
};

struct SceneBatch {
    int first = 0, count = 0;                      // vertices, three for a triangle
    std::shared_ptr<const ScenePicture> picture;   // nullptr: plain colours and the atlas
    bool invert = false;                           // X's GXxor: d (1 - c) + c (1 - d)
};

struct SceneMesh {
    std::vector<SceneVertex> vertices;
    std::vector<SceneBatch> batches;
    void clear() { vertices.clear(); batches.clear(); }
};

// all masks' coverage in one picture, one byte a texel; one for the program
struct SceneAtlas {
    enum { W = 2048, H = 2048 };
    std::vector<uint8_t> texels;     // W * H once used
    unsigned round = 0;              // changed: everything is new
    struct Added { int x, y, w, h; };
    std::vector<Added> added;        // since the round began, in order
};
const SceneAtlas& sceneAtlas();

struct ScenePen {
    uint32_t rgb = 0, back = 0xffffff;
    bool invert = false;
    int width = 0;                   // as X's line width: 0 is the thinnest
    int style = 0;                   // LineSolid, LineOnOffDash, LineDoubleDash
    int cap = 1, join = 0;           // CapButt, JoinMiter
    int dash = 4, dashOffset = 0;
    bool winding = false;
    bool chord = false;              // filled arcs: ArcChord
};

class Scene {
public:
    Scene(int w, int h) : w_(w), h_(h) {}
    int width() const { return w_; }
    int height() const { return h_; }
    // false: more than is sensible to keep; show the pixels.  Wiping it (a filled rectangle over all) helps.
    bool ok() const { return !overflow_; }
    unsigned serial() const { return serial_; }    // changes with every shape

    // clips: where they may be seen, one or more rectangles that do not overlap
    typedef std::vector<Rect> Clips;
    void rects(const Rect* r, int n, const ScenePen&, const Clips&);
    void lines(const int* xy, int n, const ScenePen&, const Clips&);            // one polyline of n points
    void segments(const int* x1y1x2y2, int n, const ScenePen&, const Clips&);
    void arc(int x, int y, int w, int h, int a1, int a2, const ScenePen&, const Clips&);      // X's angles, 1/64 degree
    void fillArc(int x, int y, int w, int h, int a1, int a2, const ScenePen&, const Clips&);
    bool polygon(const int* xy, int n, const ScenePen&, const Clips&);          // false: too many points, not taken
    void mask(int x, int y, int w, int h, const uint8_t* coverage, const ScenePen&, const Clips&);
    void picture(int x, int y, int w, int h, const uint32_t* px, int stride, const Clips&);
    // part of another one (src, its coordinates), moved by dx, dy; from may be this one
    void copy(const Scene& from, const Rect& src, int dx, int dy, const Clips&);
    void clear();

    // as triangles, in drawing order; the masks go to the atlas.  false: they do not fit there
    bool mesh(SceneMesh&) const;
    size_t shapes() const { return items_.size(); }

private:
    struct Shape {
        std::vector<float> xy;                        // triangles
        std::shared_ptr<const ScenePicture> picture;  // or a picture
        int w = 0, h = 0;                             // or a mask
        std::vector<uint8_t> a;
        uint64_t hash = 0;
        float x0 = 0, y0 = 0, x1 = 0, y1 = 0;         // where it is
    };
    struct Item {
        std::shared_ptr<const Shape> shape;
        int dx, dy;
        Rect clip;                                    // what of it is seen; within it
        uint32_t rgb;
        bool invert;
    };
    void add(std::shared_ptr<Shape>, uint32_t rgb, bool invert, const Clips&);
    void put(Item&&);
    void cover(const Rect&);                          // what lies wholly under it goes
    int w_, h_;
    std::vector<Item> items_;
    size_t weight_ = 0;
    unsigned serial_ = 1;
    bool overflow_ = false;
};

// What a window shows in this mode: Scenes at their places, and over them pictures with alpha (the
// performance display).
struct GpuFrame {
    struct Part { const void* key; const Scene* scene; Rect at; bool bright; };   // key: whose; bright: HDR
    struct Over { const Image* image; int x, y; Rect clip; uint64_t id; };        // id: the same as long as the image is
    std::vector<Part> parts;
    std::vector<Over> overs;
    int samples = 1;
};
struct Placed;                       // gfxhud.h
// 0.37.35.17: the frame of these views, scenes[i] being views[i]'s; false: one of them can not be drawn so
// (nullptr, or Scene::ok() is false).  hdr: the window is in HDR.  whole: the one view covers this, not Placed::at
bool gpuFrame(const std::vector<Placed>& views, const std::vector<const Scene*>& scenes, bool hdr, const Rect* whole, GpuFrame&);

}  // namespace cowkit::graphics

#endif
