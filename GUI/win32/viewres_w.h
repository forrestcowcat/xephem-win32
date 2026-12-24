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
/* viewres_w.h: what the Windows interface's views share: resources, colours, fonts, the objects'
 * colours, the sky background of the planet views, gif pictures.  xmisc.cpp's get_color_resource,
 * get_views_font, getXResFont, make_objgcs, obj_pickgc and gif2X, and the four planet views'
 * sky_background, without X.  52, requested by Forrest Cowcat.  No Windows headers: tests/view_w_shot.cpp
 * draws the views on Linux, tests/view_w_compare.py compares them with the Motif program's.
 */
#ifndef VIEWRES_W_H
#define VIEWRES_W_H

#include <stdint.h>
#include <functional>
#include <string>
#include <vector>

#include "drawlist.h"
#include "resdb.h"
#include "xcanvas.h"

/* the resource database everything below looks in */
extern void vr_setdb (ResDB *db);
/* a widget's resource by its Motif path: vr_res ({"Jupiter", "Scale", "value"}), def if none */
extern std::string vr_res (const std::vector<std::string> &path, const char *def = "");
extern int vr_int (const std::vector<std::string> &path, int def);
extern bool vr_flag (const std::vector<std::string> &path);	/* a toggle's .set */
extern void vr_setres (const std::vector<std::string> &path, const std::string &val);

/* 66: what sr_reg() is for the Motif program: a resource that something here holds now.  now() tells its
 * present value to the Save window (savewin_w.cpp), start is what it was.  Same path again: replaced.
 * What is given by reference must stay where it is as long as the program runs */
struct VRBound {
    std::vector<std::string> path;
    std::function<std::string ()> now;
    std::string start;
};
extern std::vector<VRBound> &vr_bound (void);
extern void vr_bind (const std::vector<std::string> &path, const std::function<std::string ()> &now);
/* vr_flag, vr_int, vr_res into v, and v is what is saved */
template<class T> void
vr_bflag (const std::vector<std::string> &path, T &v)
{
	v = (T)vr_flag (path);
	vr_bind (path, [&v] () { return (std::string (v ? "True" : "False")); });
}
template<class T> void
vr_bint (const std::vector<std::string> &path, int def, T &v)
{
	v = (T)vr_int (path, def);
	vr_bind (path, [&v] () { return (std::to_string ((int)v)); });
}
inline void
vr_bres (const std::vector<std::string> &path, const char *def, std::string &v)
{
	v = vr_res (path, def);
	vr_bind (path, [&v] () { return (v); });
}
/* one of several toggles: on while v is k */
template<class T, class K> void
vr_bpick (const std::vector<std::string> &path, const T &v, K k)
{
	vr_bind (path, [&v, k] () { return (std::string (v == (T)k ? "True" : "False")); });
}

/* get_color_resource: the named colour resource, white (and a message) if it is not usable */
extern uint32_t vr_color (const char *cname);
/* getXResFont: the X font name in a resource, "fixed" if there is no such font */
extern std::string vr_font (const char *rn);
extern DLFont vr_dlfont (const std::string &font);

/* gif2X: a gif file's colour indices and the pixels they get; false: err says why */
struct VRGif {
    int w = 0, h = 0;
    std::vector<unsigned char> pix;
    uint32_t col[256];
};
extern bool vr_gif (const std::string &path, VRGif &g, std::string &err);
extern bool vr_gif (std::vector<unsigned char> &raw, VRGif &g, std::string &err);	/* 67: in memory */

/* alloc_ramp on a 24-bit TrueColor screen: up to n different colours from black to base */
extern std::vector<uint32_t> vr_ramp (uint32_t base, int n);
extern std::vector<uint32_t> vr_gray_ramp (void);	/* gray_ramp */

/* jpegRead: the pixels of a JPEG file; false: err says why */
struct VRJpeg {
    int w = 0, h = 0;
    std::vector<unsigned char> pix;		/* palette indices */
    unsigned char r[256], g[256], b[256];
};
extern bool vr_jpeg (const std::string &path, VRJpeg &j, std::string &err);

/* the magnifying glass of the Mars and Moon views (doGlass, fillGlass): GLASSSZ pixels around the
 * pointer, twice as large, over the picture */
class VRGlass
{
    public:
	/* img: w x h, its corner at [bord,bord] of cv; [x,y] on cv */
	void show (XCanvas &cv, const std::vector<uint32_t> &img, int w, int h, int bord, int x, int y);
	void hide (XCanvas &cv);	/* put back what it covers */
    private:
	std::vector<uint32_t> under;
	int ux = 0, uy = 0, uw = 0, uh = 0;
};

/* obj_pickgc: the pen an object is drawn with */
extern XPen vr_objpen (Obj *op);
extern void vr_newobjcolors (void);	/* 66: they changed */

/* sv_draw_obj_x on a canvas: op's symbol at [x,y]; op NULL draws what is still kept back */
struct VRObjView {
    int flip_tb, flip_lr, aa_mode, cyl_proj;
    double altdec, azra, vfov, hfov;
    int w, h;
};
extern void vr_draw_obj (XCanvas &cv, const VRObjView &v, Obj *op, int x, int y, int diam);
/* XPSDrawEllipse, XPSFillEllipse: turned by a0, angles in 1/64 degree */
extern void vr_ellipse (XCanvas &cv, const XPen &gc, int fill, int x, int y, int a0, int w, int h, int a1, int a2);

/* the planet views' sky_background: every db object near ra0/dec0 except the planet itself; what is
 * drawn goes to picks.  64: and the field stars given */
extern void vr_sky_background (XCanvas &cv, PickList &picks, int planet, int fmag, double ra0,
    double dec0, double scale, double rad, int fliptb, int fliplr, ObjF *stars, int nstars);

/* timestamp() */
extern std::string vr_timestamp (Now *np);

#endif /* VIEWRES_W_H */
