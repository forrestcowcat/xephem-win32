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
/* psout.h: the PostScript that Print... writes, without a GUI.
 *
 * 67, requested by Forrest Cowcat: the file half of GUI/xephem/ps.cpp's XPS* calls, so the Motif and
 * the Windows interface write the same file.  Positions are the view's pixels; begin() maps a
 * rectangle of them onto the page.  The colours, line style and font of an X GC come as a PSPen.
 */
#ifndef PSOUT_H
#define PSOUT_H

#include <stdio.h>

#include <functional>
#include <string>
#include <vector>

/* annotation y coord from row */
#ifndef ANNOT_PTSZ
#define	ANNOT_PTSZ	8	/* font size for annotation, PS's points.
				 * if change, must redesign all annotations.
				 */
#define	AROWY(r)	(72 + (ANNOT_PTSZ+1)*(r))
#endif

struct PSColor {
    unsigned short red, green, blue;	/* as XColor: 0 .. 65535 */
};

struct PSPen {
    PSColor c;
    bool paper;			/* draws as no ink: the view's background */
    bool dashed;
    int width;
};

class PSOut
{
    public:
	enum { AT_MLEFT, AT_MRIGHT, AT_BLEFT, AT_BCENTRE, AT_TLEFT, AT_TCENTRE };	/* turned(): where [x,y] is on the text */

	/* what the user chose */
	bool color = false, a4 = false, thick = false;

	PSOut () {}
	~PSOut () { if (fp) fclose (fp); }
	PSOut (const PSOut &) = delete;
	PSOut &operator= (const PSOut &) = delete;

	void open (FILE *f);		/* takes f over */
	bool isOpen (void) const { return (fp != NULL); }
	bool drawing (void) const { return (indraw); }
	void begin (int Xx0, int Xy0, int Xw, int Xh, int Px0, int Py0, int Pw);
	void end (void);
	void direct (const char *s);
	bool close (const std::string &title);	/* last lines, and the file; false: trouble writing */
	void abandon (void);

	/* only between begin() and end() */
	void line (const PSPen &p, int x1, int y1, int x2, int y2);
	void lines (const PSPen &p, const int *xy, int n, int mode);		/* mode: X's CoordMode */
	void segments (const PSPen &p, const int *xyxy, int n);
	void points (const PSPen &p, const int *xy, int n);
	void arcs (const PSPen &p, const int *xywhaa, int n, bool fill);	/* 64ths of a degree */
	void ellipse (const PSPen &p, int x, int y, int a0, unsigned w, unsigned h, int a1, int a2, bool fill);
	void rects (const PSPen &p, const int *xywh, int n, bool fill);	/* an outline: X's, 1 bigger */
	void fillPoly (const PSPen &p, const int *xy, int n, int mode);
	void string (const PSPen &p, const char *psfont, int pixsz, int x, int y, const char *s, int l);
	void turned (const PSPen &p, const char *psfont, int pixsz, double angle, double mag, int x, int y,
							const char *s, int align);
	void star (const PSPen &p, int x, int y, int d);
	/* the picture so far: at(x,y) is a pixel's colour.  black: whatever comes after is black
	 * when not in color */
	void image (int w, int h, bool black, const std::function<PSColor(int, int)> &at);

	/* a string with ( ) and \ escaped */
	static std::string clean (const char *s, int l = -1);
	/* the PostScript font for a family (in lower case, or a whole XLFD) */
	static std::string fontName (const char *fam, bool bold, bool ital);

    private:
	FILE *fp = NULL;
	bool indraw = false;
	bool overimg = false;	/* hint to tweak colors over an image */
	bool black = false;	/* if !color, whether to force black overlay */
	double scale = 1;	/* PS's points / X's pixels */

	void setColor (const PSPen &p);
	void setLineStyle (const PSPen &p);
	void seg (int x1, int y1, int x2, int y2);
	void arc (int x, int y, int w, int h, int a1, int a2, int fill);
	void poly (const int *xy, int nxp, int mode, int fill);
	void rect (int x, int y, int w, int h, int fill);
	void printTime (int x, int y);
};

/* RGB <-> HSV, all [0..1) */
extern void ps_toHSV (double r, double g, double b, double *hp, double *sp, double *vp);
extern void ps_toRGB (double h, double s, double v, double *rp, double *gp, double *bp);

#endif /* PSOUT_H */
