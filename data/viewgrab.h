/*
 * C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * Based on XEphem 4.3.0, Copyright (c) 1990-2025 Elwood Charles Downey, MIT License.
 * Third-party libraries in this tree (libjpeg, libpng, zlib, the AIPS WCS code in libip,
 * liblilxml) keep their own licenses.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 */
/* viewgrab.h: turning a view by hand, without a GUI.  59, requested by Forrest Cowcat ("点在视野任何一个位置
 * 鼠标变成小手 然后可以拖"): the point of the sky or of the globe that was taken hold of stays under the pointer.
 * The original has only button 2, by angles; this is button 1 with nothing else to do.
 */
#ifndef VIEWGRAB_H
#define VIEWGRAB_H

#include <functional>

/* a press with button 1, and whether it has become a drag: a click that moves by less than 3 pixels stays one */
struct HandDrag {
    bool down = false, on = false;
    int x0 = 0, y0 = 0;		/* where it was pressed */
    int x = 0, y = 0;		/* where it was last */
    bool held = false;		/* la, lo is what the hand has hold of */
    double la = 0, lo = 0;

    void press (int px, int py) { *this = HandDrag(); down = true; x0 = x = px; y0 = y = py; }
    /* the pointer is at px, py now: true while it drags; dx, dy: how far since the last time */
    bool move (int px, int py, int &dx, int &dy);
    bool release () { bool was = on; down = on = held = false; return (was); }
};

/* the lat/lng (or alt/az, dec/ra) seen at the pointer when the view is centred on clat, clng; 0: none */
typedef std::function<int (double clat, double clng, double *la, double *lo)> ViewAt;

/* turn the view centred on *clat, *clng so that h's point comes under the pointer.  Turning about the pole
 * always can; the tilt goes as near as it gets.  px: about how large a pixel is at the centre, rads; dx, dy: from
 * HandDrag::move.  Outside the picture (at says 0) it turns by angles: sx, sy: +1 or -1, how the centre's lng and
 * lat go with dx and dy then. */
extern void vg_turn (HandDrag &h, int dx, int dy, double px, int sx, int sy, const ViewAt &at, double *clat,
										double *clng);

#endif /* VIEWGRAB_H */
