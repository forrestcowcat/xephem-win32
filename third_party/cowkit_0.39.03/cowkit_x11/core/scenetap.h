/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; Win32 in cowkit_x11/win32). Written from
 * scratch; the libX11 source files that do not talk to an X server are compiled as they are, and
 * these files take the place of the ones that do, one file each, under the same names.
 * Its first use: porting Consed to Windows with its own Motif code unchanged (the Consed 29 Motif
 * line, tier 3b). Consed was written by David Gordon in Phil Green's group at the University of
 * Washington (Department of Genome Sciences). With thanks to the University of Washington, and
 * to Phil Green, David Gordon and Brent Ewing, whose permission to port Consed made all of this
 * possible. Consed first came to its author in Gerard McNeil's bioinformatics course at York
 * College, City University of New York -- a course its author then dropped.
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
// backend.h -- cowkit_x11's backend interface: what the X side (Xlib/*.cpp) asks of the
// scenetap.h -- CowKit 0.37.35.10, requested by Forrest Cowcat: while "drawn by the GPU" is chosen, every
// drawing call goes into the drawable's graphics::Scene (../graphics/gfxscene.h) as well as into its pixels.
// The core's shape functions (xraster.cpp, midraw.cpp) and the drawing half's fills and copies each make a Tap
// for the time of their work; a Tap within another one does nothing (the spans a line is made of).  What a
// Scene has no shape for (tiles, stipples, other GC functions) goes in as a picture of the pixels it made.
// Used by every front end: cowkit_x11's surfaces and cowkit_motif's XCanvas.  When off, a Tap is one test.
#ifndef COWKIT_X11_CORE_SCENETAP_H
#define COWKIT_X11_CORE_SCENETAP_H

#include "backend.h"
#include "../graphics/gfxscene.h"

#include <functional>

namespace cowx11 {
namespace scene {

typedef cowkit::graphics::Scene Scene;

inline bool on() { return cowkit::graphics::gpuDrawing.on; }

// a drawing half tells: a surface without a Scene of its own (a bitmap; a top-level window's), one new in size, one gone
void plain(be::Surface);
void resized(be::Surface);
void gone(be::Surface);
// a top-level window's surface has a Scene for each picture in it that the graphics options know
struct Area { const void* key; be::Rect at; };
void setAreas(std::function<void(be::Surface, std::vector<Area>&)>);

// what was drawn on a surface (its pixels as a picture, if nothing was seen yet); nullptr: none
const Scene* of(be::Surface);
const Scene* of(be::Surface top, const void* key, const be::Rect& at);

class Tap {
public:
    explicit Tap(const be::PaintState& st) : st_(st) { if (on()) begin(); }
    ~Tap() { if (busy_) end(); }
    Tap(const Tap&) = delete;
    Tap& operator=(const Tap&) = delete;
    void lines(const be::Point* p, int n) { if (busy_) doLines(p, n); }
    void segments(const be::Seg* s, int n) { if (busy_) doSegments(s, n); }
    void outlines(const be::Rect* r, int n) { if (busy_) doOutlines(r, n); }
    void arcs(const be::Arc* a, int n) { if (busy_) doArcs(a, n, false); }
    void fillArcs(const be::Arc* a, int n) { if (busy_) doArcs(a, n, true); }
    void polygon(const be::Point* p, int n) { if (busy_) doPolygon(p, n); }
    void rects(const be::Rect* r, int n) { if (busy_) doRects(r, n); }
    void coverage(int x, int y, int w, int h, const uint8_t* a) { if (busy_) doCoverage(x, y, w, h, a); }
    void picture(int x, int y, int w, int h, const uint32_t* px) { if (busy_) doPicture(x, y, w, h, px); }
    void copy(be::Surface src, int sx, int sy, int w, int h, int dx, int dy) { if (busy_) doCopy(src, sx, sy, w, h, dx, dy); }
    void pixels(int x, int y, int w, int h) { if (busy_) after(x, y, w, h); }   // whatever this makes there

private:
    struct Target { Scene* scene; be::Rect at; Scene::Clips clips; };
    void begin();
    void end();
    void doLines(const be::Point*, int);
    void doSegments(const be::Seg*, int);
    void doOutlines(const be::Rect*, int);
    void doArcs(const be::Arc*, int, bool fill);
    void doPolygon(const be::Point*, int);
    void doRects(const be::Rect*, int);
    void doCoverage(int, int, int, int, const uint8_t*);
    void doPicture(int, int, int, int, const uint32_t*);
    void doCopy(be::Surface, int, int, int, int, int, int);
    void after(int x, int y, int w, int h);
    bool simple() const;
    const be::PaintState& st_;
    bool busy_ = false;
    std::vector<Target> targets_;
    cowkit::graphics::ScenePen pen_;
    bool later_ = false;
    int ax0_ = 0, ay0_ = 0, ax1_ = 0, ay1_ = 0;   // what end() takes a picture of, surface coordinates
};

}  // namespace scene
}  // namespace cowx11

#endif
