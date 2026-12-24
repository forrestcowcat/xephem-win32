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
/* psout.cpp: the PostScript that Print... writes, see psout.h.  67: moved here from
 * GUI/xephem/ps.cpp (requested by Forrest Cowcat); what is written is unchanged.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <iterator>

#include "patchlevel.h"
#include "psout.h"

#define MYMIN(a,b)      ((a) < (b) ? (a) : (b))
#define MYMAX(a,b)      ((a) > (b) ? (a) : (b))

/* gray from color, ala Soc of Motion Picture and TV Engineers */
#define	SMPTE(xc)	((unsigned)(.33*xc.red + .5*xc.green + .17*xc.blue))

static char deffont[] = "Helvetica";	/* default font */

void
PSOut::open (FILE *f)
{
	abandon();
	fp = f;
	indraw = overimg = black = false;
	scale = 1;
}

void
PSOut::abandon (void)
{
	if (fp)
	    fclose (fp);
	fp = NULL;
	indraw = false;
}

/* set up to convert subsequent drawing calls into Postscript.  [Xx0,Xy0] is the X coordinates of the
 * upper left corner of a window Xw pixels wide to be mapped to a rectangle Pw
 * points wide whose upper left corner is at [Px0,Py0], also specified in
 * points. This allows any X rectangle to me mapped into any Postscript
 * rectangle, scaled but with the same aspect ratio.  Xh > 0 means to clip.
 * we also define some handy functions.
 */
void
PSOut::begin (int Xx0, int Xy0, int Xw, int Xh, int Px0, int Py0, int Pw)
{
	/* Postscript */
	fprintf (fp, "%%!PS-Adobe\n\n");

	/* define function to set solid or nominal dashed line.
	 * By: C. P. Price <price@sedona.uafcns.alaska.edu>
	 */
	fprintf (fp, "%% Define solid and dashed\n");
	fprintf (fp, "/dashed { [4 6] 0 setdash } def\n");
	fprintf (fp, "/solid { [] 0 setdash } def\n");
	fprintf (fp, "\n");

	/* define function Spline to draw an array of points as splint */
	fprintf (fp, "%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%\n");
	fprintf (fp, "%% Spline to Bezier curve\n");
	fprintf (fp, "%%   [x0 y0 x1 y1 x2 y2 ... ] Spline\n");
	fprintf (fp, "%% Chris Beecroft (chrisb@netcom.com)\n");
	fprintf (fp, "%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%\n");
	fprintf (fp, "\n");
	fprintf (fp, "/SplineDict 7 dict def\n");
	fprintf (fp, "\n");
	fprintf (fp, "SplineDict begin\n");
	fprintf (fp, "\n");
	fprintf (fp, "/CPointDict 8 dict def\n");
	fprintf (fp, "/ComputeCPDict 21 dict def\n");
	fprintf (fp, "\n");
	fprintf (fp, "%% Some constants\n");
	fprintf (fp, "/Tension 0.65 def  %% 0 (loose) to 1 (tight)\n");
	fprintf (fp, "/SQR2 2 sqrt def\n");
	fprintf (fp, "/recipSQR2 1 SQR2 div def\n");
	fprintf (fp, "\n");
	fprintf (fp, "/CPoint    %% calculate control bezier points\n");
	fprintf (fp, "{          %% stack:  x y len1 len2 angle1 angle2 \n");
	fprintf (fp, "	   %% return: xa ya xb yb\n");
	fprintf (fp, "CPointDict begin\n");
	fprintf (fp, "    /theta2 exch def\n");
	fprintf (fp, "    /theta1 exch def\n");
	fprintf (fp, "\n");
	fprintf (fp, "    /theta theta1 theta2 add 2 div def\n");
	fprintf (fp, "\n");
	fprintf (fp, "    theta1 theta2 gt {\n");
	fprintf (fp, "	/s theta theta2 sub sin def\n");
	fprintf (fp, "	/theta1 theta 90 add def\n");
	fprintf (fp, "	/theta2 theta 90 sub def\n");
	fprintf (fp, "    } {\n");
	fprintf (fp, "	/s theta2 theta sub sin def\n");
	fprintf (fp, "	/theta1 theta 90 sub def\n");
	fprintf (fp, "	/theta2 theta 90 add def\n");
	fprintf (fp, "    } ifelse\n");
	fprintf (fp, "\n");
	fprintf (fp, "    s recipSQR2 gt {\n");
	fprintf (fp, "	/s SQR2 s sub def\n");
	fprintf (fp, "    } if\n");
	fprintf (fp, "\n");
	fprintf (fp, "    /s s 1 Tension sub mul def\n");
	fprintf (fp, "\n");
	fprintf (fp, "    %% stack: x y len1 len2\n");
	fprintf (fp, "\n");
	fprintf (fp, "    /len2 exch s mul def  %% len2 = len2 * s\n");
	fprintf (fp, "    /len1 exch s mul def  %% len1 = len1 * s\n");
	fprintf (fp, "\n");
	fprintf (fp, "    /y exch def\n");
	fprintf (fp, "    /x exch def\n");
	fprintf (fp, "\n");
	fprintf (fp, "  x len1 theta1 cos mul add %% x + len1 * cos(theta1)\n");
	fprintf (fp, "  y len1 theta1 sin mul sub %% y - len1 * sin(theta1)\n");
	fprintf (fp, "  x len2 theta2 cos mul add %% x + len2 * cos(theta2)\n");
	fprintf (fp, "  y len2 theta2 sin mul sub %% y - len2 * sin(theta2)\n");
	fprintf (fp, "end\n");
	fprintf (fp, "} def\n");
	fprintf (fp, "\n");
	fprintf (fp, "\n");
	fprintf (fp, "/ComputeCP %% spline through points\n");
	fprintf (fp, "{          %% stack:  [ x0 y0 x1 y1 x2 y2 .... ]\n");
	fprintf (fp, "	   %% return: nothing  %% spline path added to current path\n");
	fprintf (fp, "ComputeCPDict begin\n");
	fprintf (fp, "    /SplinePoints exch def\n");
	fprintf (fp, "    /elems SplinePoints length def\n");
	fprintf (fp, "\n");
	fprintf (fp, "    /x1 SplinePoints 0 get def\n");
	fprintf (fp, "    /y1 SplinePoints 1 get def\n");
	fprintf (fp, "    /x2 SplinePoints 2 get def\n");
	fprintf (fp, "    /y2 SplinePoints 3 get def\n");
	fprintf (fp, "    /x3 SplinePoints 4 get def\n");
	fprintf (fp, "    /y3 SplinePoints 5 get def\n");
	fprintf (fp, "\n");
	fprintf (fp, "    /dx x1 x2 sub def\n");
	fprintf (fp, "    /dy y2 y1 sub def\n");
	fprintf (fp, "    /len1 dx dx mul dy dy mul add sqrt def\n");
	fprintf (fp, "    len1 0.0 eq {\n");
	fprintf (fp, "	/theta1 0.0 def\n");
	fprintf (fp, "    } {\n");
	fprintf (fp, "	/theta1 dy dx atan def\n");
	fprintf (fp, "	theta1 0 lt {\n");
	fprintf (fp, "	    /theta1 theta1 360 add def\n");
	fprintf (fp, "	} if\n");
	fprintf (fp, "    } ifelse\n");
	fprintf (fp, "\n");
	fprintf (fp, "    /dx x3 x2 sub def\n");
	fprintf (fp, "    /dy y2 y3 sub def\n");
	fprintf (fp, "    /len2 dx dx mul dy dy mul add sqrt def\n");
	fprintf (fp, "    len2 0.0 eq {\n");
	fprintf (fp, "	/theta2 0.0 def\n");
	fprintf (fp, "    } {\n");
	fprintf (fp, "	/theta2 dy dx atan def\n");
	fprintf (fp, "	theta2 0 lt {\n");
	fprintf (fp, "	    /theta2 theta2 360 add def\n");
	fprintf (fp, "	} if\n");
	fprintf (fp, "    } ifelse\n");
	fprintf (fp, "\n");
	fprintf (fp, "    %% compute and store the left and right control points\n");
	fprintf (fp, "    x2 y2 len1 len2 theta1 theta2 CPoint\n");
	fprintf (fp, "    /yright exch def\n");
	fprintf (fp, "    /xright exch def\n");
	fprintf (fp, "    /yleft  exch def\n");
	fprintf (fp, "    /xleft  exch def\n");
	fprintf (fp, "\n");
	fprintf (fp, "    x1 y1 moveto\n");
	fprintf (fp, "\n");
	fprintf (fp, "    x1 3 xleft mul add 4 div\n");
	fprintf (fp, "    y1 3 yleft mul add 4 div\n");
	fprintf (fp, "    xleft 3 mul x2 add 4 div\n");
	fprintf (fp, "    yleft 3 mul y2 add 4 div\n");
	fprintf (fp, "    x2 y2 curveto\n");
	fprintf (fp, "\n");
	fprintf (fp, "    /xsave xright def\n");
	fprintf (fp, "    /ysave yright def\n");
	fprintf (fp, "    \n");
	fprintf (fp, "    6 2 elems 1 sub {\n");
	fprintf (fp, "	/index exch def\n");
	fprintf (fp, "\n");
	fprintf (fp, "	/x2 x3 def\n");
	fprintf (fp, "	/y2 y3 def\n");
	fprintf (fp, "	/len1 len2 def\n");
	fprintf (fp, "\n");
	fprintf (fp, "	theta2 180 ge {\n");
	fprintf (fp, "	    /theta1 theta2 180 sub def\n");
	fprintf (fp, "	} {\n");
	fprintf (fp, "	    /theta1 theta2 180 add def\n");
	fprintf (fp, "	} ifelse\n");
	fprintf (fp, "\n");
	fprintf (fp, "	/x3 SplinePoints index get def\n");
	fprintf (fp, "	/y3 SplinePoints index 1 add get def\n");
	fprintf (fp, "\n");
	fprintf (fp, "	/dx x3 x2 sub def\n");
	fprintf (fp, "	/dy y2 y3 sub def\n");
	fprintf (fp, "	/len2 dx dx mul dy dy mul add sqrt def\n");
	fprintf (fp, "	len2 0.0 eq {\n");
	fprintf (fp, "	    /theta2 0.0 def\n");
	fprintf (fp, "	} {\n");
	fprintf (fp, "	    /theta2 dy dx atan def\n");
	fprintf (fp, "	    theta2 0 lt {\n");
	fprintf (fp, "		/theta2 theta2 360 add def\n");
	fprintf (fp, "	    } if\n");
	fprintf (fp, "	} ifelse\n");
	fprintf (fp, "\n");
	fprintf (fp, "	x2 y2 len1 len2 theta1 theta2 CPoint\n");
	fprintf (fp, "	/yright exch def\n");
	fprintf (fp, "	/xright exch def\n");
	fprintf (fp, "	/yleft  exch def\n");
	fprintf (fp, "	/xleft  exch def\n");
	fprintf (fp, "\n");
	fprintf (fp, "	xsave ysave xleft yleft x2 y2 curveto\n");
	fprintf (fp, "	/xsave xright def\n");
	fprintf (fp, "	/ysave yright def\n");
	fprintf (fp, "    } for\n");
	fprintf (fp, "\n");
	fprintf (fp, "    xright 3 mul x2 add 4 div\n");
	fprintf (fp, "    yright 3 mul y2 add 4 div\n");
	fprintf (fp, "    xright 3 mul x3 add 4 div\n");
	fprintf (fp, "    yright 3 mul y3 add 4 div\n");
	fprintf (fp, "    x3 y3 curveto\n");
	fprintf (fp, "end\n");
	fprintf (fp, "} def\n");
	fprintf (fp, "\n");
	fprintf (fp, "end\n");
	fprintf (fp, "\n");
	fprintf (fp, "\n");
	fprintf (fp, "/Spline\n");
	fprintf (fp, "{\n");
	fprintf (fp, "    SplineDict begin ComputeCP end\n");
	fprintf (fp, "} def\n");

	/* function to draw rotated ellipes -- thanks Chris! */
	fprintf (fp, "%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%\n");
	fprintf (fp, "%% General Rotated ellipses.\n");
	fprintf (fp, "%%   x y a0 xrad yrad a1 a2 ellipse\n");
	fprintf (fp, "%%   N.B. xrad and yrad must be != 0 \n");
	fprintf (fp, "%% Chris Beecroft (chrisb@netcom.com)\n");
	fprintf (fp, "%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%\n");
	fprintf (fp, "/ellipsedict 9 dict def\n");
	fprintf (fp, "ellipsedict /mtrx matrix put\n");
	fprintf (fp, "/ellipse\n");
	fprintf (fp, "    { ellipsedict begin\n");
	fprintf (fp, "      /endangle exch def\n");
	fprintf (fp, "      /startangle exch def\n");
	fprintf (fp, "      /yrad exch def\n");
	fprintf (fp, "      /xrad exch def\n");
	fprintf (fp, "      /rotation exch def\n");
	fprintf (fp, "      /y exch def\n");
	fprintf (fp, "      /x exch def\n");
	fprintf (fp, "\n");
	fprintf (fp, "      /savematrix mtrx currentmatrix def\n");
	fprintf (fp, "      x y translate\n");
	fprintf (fp, "      rotation rotate\n");
	fprintf (fp, "      xrad yrad scale\n");
	fprintf (fp, "\n");
	fprintf (fp, "      %% convert angle/radius (radius=1) to x,y\n");
	fprintf (fp, "      %% divide in x,y scaling and convert back to polar.\n");
	fprintf (fp, "      %% subtract a bit off endangle to force 360 sin\n");
	fprintf (fp, "      %% to be a small negative number so atan results in\n");
	fprintf (fp, "      %% a degree of 360 rather than 0. If startangle is 0\n");
	fprintf (fp, "      %% then a surprise appears and no ellipse is drawn.\n");
	fprintf (fp, "\n");
	fprintf (fp, "      /endangle endangle 0.001 sub sin yrad div endangle cos xrad div atan def\n");
	fprintf (fp, "      /startangle startangle sin yrad div  startangle cos xrad div  atan def\n");
	fprintf (fp, "\n");
	fprintf (fp, "      0 0 1 startangle endangle arc\n");
	fprintf (fp, "      savematrix setmatrix\n");
	fprintf (fp, "      end\n");
	fprintf (fp, "    } def\n");

	/* define function lstr to place and show a l-justifed string */
	fprintf (fp, "%% Define l-justified string: (..) x y lstr\n");
	fprintf (fp, "/lstr { newpath moveto show } def\n");
	fprintf (fp, "\n");

	/* define function rstr to place and show a r-justifed string */
	fprintf (fp, "%% Define r-justified string: (..) x y rstr\n");
	fprintf (fp, "/rstr { newpath moveto\n");
	fprintf (fp, "  dup         %% make copies for stringwidth and show\n");
	fprintf (fp, "  stringwidth %% yields X and Y size\n");
	fprintf (fp, "  pop         %% don't need Y\n");
	fprintf (fp, "  neg 0 rmoveto %% move back\n");
	fprintf (fp, "  show        %% show the string\n");
	fprintf (fp, "} def\n");
	fprintf (fp, "\n");

	/* define function cstr to place and show a centered string */
	fprintf (fp, "%% Define centered string: (..) x y cstr\n");
	fprintf (fp, "/cstr { newpath moveto\n");
	fprintf (fp, "  dup         %% make copies for stringwidth and show\n");
	fprintf (fp, "  stringwidth %% yields X and Y size\n");
	fprintf (fp, "  pop         %% don't need Y\n");
	fprintf (fp, "  2 div neg 0 rmoveto %% move back halfway\n");
	fprintf (fp, "  show        %% show the string\n");
	fprintf (fp, "} def\n");
	fprintf (fp, "\n");

	/* define function strsz to return width and height of a string */
	fprintf (fp, "%% Define string size: (..) strsz w h\n");
	fprintf (fp, "/strsz {\n");
	fprintf (fp, "  gsave\n");
	fprintf (fp, "    newpath 0 0 moveto true charpath pathbbox\n");
	fprintf (fp, "    4 2 roll pop pop\n");
	fprintf (fp, "  grestore\n");
	fprintf (fp, "} def\n");
	fprintf (fp, "\n");

	/* all the users of this module assume they are drawing on 8.5x11"
	 * letter size paper with 1" margins all around. By setting an
	 * initial transformation matrix, we can change to anything desired,
	 * such as A4 paper with 15mm margins. Along the way I decided to
	 * change the letter margins to .75". Easy. I love postscript.
	 */
	if (a4) {
	    fprintf (fp, "%% change 8.5x11@1\" margin to A4@15mm margin\n");
	    fprintf (fp, "306 396 translate\n");
	    fprintf (fp, "1.0902 1.0902 scale\n");
	    fprintf (fp, "-314 -375 translate\n");
	} else {
	    fprintf (fp, "%% change vertical margin from 1 to 3/4\"\n");
	    fprintf (fp, "306 396 translate\n");
	    fprintf (fp, "1.0556 1.0556 scale\n");
	    fprintf (fp, "-306 -396 translate\n");
	}
	fprintf (fp, "\n");

	/* set up for possibly-clipped X Windows coord system, assuming
	 * 8.5x11" letter format with 1" margins
	 */
	scale = (double)Pw/(double)Xw;
	fprintf (fp, "%% Set up to use %sX Windows coord system.\n",
						    Xh > 0 ? "clipped " : "");
	fprintf (fp,"%% [%d,%d] maps to [%d,%d], scaled by %g and Y-flipped.\n",
					    Xx0, Xy0, Px0, Py0, scale);
	fprintf (fp, "gsave\n");
	fprintf (fp, "%g setlinewidth\n", thick ? 0.5 : 0.0);
	fprintf (fp, "%g %g translate\n", Px0 - scale*Xx0,
							Py0 + scale*Xy0);
	fprintf (fp, "%g %g scale\n", scale, -scale);
	if (Xh > 0) {
	    fprintf (fp, "newpath\n");
	    fprintf (fp,
	    "  %d %d moveto %d 0 rlineto 0 %d rlineto %d 0 rlineto closepath\n",
							Xx0, Xy0, Xw, Xh, -Xw);
	    fprintf (fp, "clip\n");
	}
	fprintf (fp, "\n");

	indraw = true;
}

/* return the postscript coord system back to the original.
 * this prepares for additional direct entries or closing down.
 */
void
PSOut::end (void)
{
	/* back to native PS coord system */
	fprintf (fp, "\n");
	fprintf (fp, "%% Restore native PS coord system.\n");
	fprintf (fp, "grestore\n");

	/* set a font to use */
	fprintf (fp, "\n");
	fprintf (fp, "%% Set up a font to use for remaining text.\n");
	fprintf (fp, "/%s findfont %d scalefont setfont\n",deffont,ANNOT_PTSZ);
	indraw = false;
}

/* add a raw PS string to the file.
 */
void
PSOut::direct (const char *s)
{
	fprintf (fp, "%s", s);
}

/* finish up with any boiler plate and close the file */
bool
PSOut::close (const std::string &title)
{
	/* write the title at the top, if any */
	if (!title.empty()) {
	    fprintf (fp, "\n");
	    fprintf (fp, "%% Title\n");
	    fprintf (fp, "(%s) 306 %d cstr\n", title.c_str(), 720 + ANNOT_PTSZ + 10);
	}

	/* add some closing boiler plate */
	fprintf (fp, "\n");
	fprintf (fp, "%% Boiler plate:\n");
	fprintf (fp, "newpath 234 %d moveto 144 0 rlineto stroke\n", AROWY(4));
	fprintf (fp, "(Created by XEphem Version %s %s) 306 %d cstr\n",
					    PATCHLEVEL, PATCHDATE, AROWY(3));
	fprintf (fp, "(%s) 306 %d cstr\n", COPYRIGHT, AROWY(2));
	fprintf (fp, "(%s) 306 %d cstr\n", "http://www.xephem.com", AROWY(1));
	printTime (306, AROWY(0));

	/* file is complete */
	fprintf (fp, "\n%% All finished\nshowpage\n");
	bool ok = !ferror (fp);
	if (fclose (fp) != 0)
	    ok = false;
	fp = NULL;
	return (ok);
}

/* the pen's line style: emit "solid" or "dashed" macro.
 * also set line width.
 * TODO: check dash details.
 */
void
PSOut::setLineStyle (const PSPen &p)
{
	double lw;

	fprintf (fp, "%s ", p.dashed ? "dashed" : "solid");
	lw = p.width + (thick ? 0.5 : 0.0);
	fprintf (fp, "%g setlinewidth ", lw);
}

/* set postscript value for the pen's color. */
void
PSOut::setColor (const PSPen &p)
{
	const PSColor &xc = p.c;

	if (p.paper) {
	    fprintf (fp, "1 setgray\n");		/* draw as "paper" */
	} else if (color) {
	    double r, g, b;

	    r = (double)xc.red/65535.0;
	    g = (double)xc.green/65535.0;
	    b = (double)xc.blue/65535.0;
	    if (!overimg) {
		/* enrich colors when drawing on white paper */
		double h, s, v;
		ps_toHSV (r, g, b, &h, &s, &v);
		s = sqrt(s);
		v = .5*sqrt(v);
		ps_toRGB (h, s, v, &r, &g, &b);
	    }
	    fprintf (fp, "%g %g %g setrgbcolor\n", r, g, b);
	} else if (!overimg || black) {
	    fprintf (fp, "0 setgray\n");		/* draw black */
	} else {
	    fprintf (fp, "%g setgray\n", SMPTE(xc)/65535.0);
	}
}

void
PSOut::line (const PSPen &p, int x1, int y1, int x2, int y2)
{
	setColor (p);
	setLineStyle (p);
	fprintf (fp, "newpath");
	seg (x1, y1, x2, y2);
	fprintf (fp, "stroke\n");
}

void
PSOut::lines (const PSPen &p, const int *xy, int n, int mode)
{
	if (n < 2)
	    return;
	setColor (p);
	setLineStyle (p);
	poly (xy, n, mode, 0);
}

void
PSOut::segments (const PSPen &p, const int *xyxy, int n)
{
	if (n == 0)
	    return;
	setColor (p);
	setLineStyle (p);
	fprintf (fp, "newpath");
	for (int i = 0; i < n; i++, xyxy += 4) {
	    if (!(i & 1))
		fprintf (fp, "\n  ");
	    seg (xyxy[0], xyxy[1], xyxy[2], xyxy[3]);
	}
	fprintf (fp, "\nstroke\n");
}

void
PSOut::points (const PSPen &p, const int *xy, int n)
{
	if (n == 0)
	    return;
	setColor (p);
	setLineStyle (p);
	for (int i = 0; i < n; i++)
	    arc (xy[2*i], xy[2*i+1], 1, 1, 0, 360*64, 1);
}

void
PSOut::arcs (const PSPen &p, const int *a, int n, bool fill)
{
	setColor (p);
	setLineStyle (p);
	for (int i = 0; i < n; i++, a += 6)
	    arc (a[0], a[1], a[2], a[3], a[4], a[5], fill);
}

void
PSOut::star (const PSPen &p, int x, int y, int d)
{
	setColor (p);
	setLineStyle (p);
	arc (x, y, d, d, 0, 360*64, 1);
}

/* a rotated ellipse.
 * all angles are 64ths degree, 0 is 3oclock, positive ccw (all like in X).
@param x, y;	 bounding box upper left corner 
@param a0;		 axis rotation 
@param w, h;	 bounding box width, height 
@param a1, a2;	 initial angle, additional extent 
 */
void
PSOut::ellipse (const PSPen &p, int x, int y, int a0, unsigned w, unsigned h, int a1, int a2, bool fill)
{
	double a = (double)w/2.0;	/* semi-major axis */
	double b = (double)h/2.0;	/* semi-minor axis */

	/* ellipse can't handle the thin cases */
	setColor (p);
	setLineStyle (p);
	if ((int)w == 0 || (int)h == 0)
	    seg (x, y, x+(int)w, y+(int)h);
	else {
	    fprintf (fp, "newpath %g %g %g %g %g %g %g ellipse ", x + a,
			y + b, -a0/64.0, a, b, 360-(a1 + a2)/64.0, 360-a1/64.0);
	    fprintf (fp, "%s\n", fill ? "fill" : "stroke");
	}
}

void
PSOut::rects (const PSPen &p, const int *r, int n, bool fill)
{
	setColor (p);
	setLineStyle (p);
	for (int i = 0; i < n; i++, r += 4) {
	    if (fill)
		rect (r[0], r[1], r[2], r[3], 1);
	    else
		rect (r[0], r[1], r[2]+1, r[3]+1, 0);	/* X'S DrawRect is one bigger than asked */
	}
}

void
PSOut::fillPoly (const PSPen &p, const int *xy, int n, int mode)
{
	fprintf (fp, "gsave ");
	if (color)
	    setColor (p);
	else
	    fprintf (fp, "0.5 setgray\n");
	setLineStyle (p);
	poly (xy, n, mode, 1);
	fprintf (fp, "grestore\n");
}

void
PSOut::string (const PSPen &p, const char *psfont, int pixsz, int x, int y, const char *s, int l)
{
	/* load desired font and take care not to scale the text */
	fprintf (fp, "newpath %d %d moveto gsave\n", x, y);
	setColor (p);
	setLineStyle (p);
	fprintf (fp, "  %g %g scale /%s findfont %g scalefont setfont\n",
	    1.0/scale, -1.0/scale, psfont, pixsz*scale);

	/* show the string -- beware a few special characters */
	fprintf (fp, "  (%s)\n", clean(s,l).c_str());
	fprintf (fp, "show grestore\n");
}

/* a rotated string.
 * align tells where [x,y] is with respect to the string then angle tells
 *   degrees ccw to rotate about x,y.
 * mag is factor of how much larger than basic fs to draw.
 */
void
PSOut::turned (const PSPen &p, const char *psfont, int pixsz, double angle, double mag, int x, int y,
							const char *s, int align)
{
	std::string c = clean (s);

	fprintf (fp, "newpath %d %d moveto gsave\n", x, y);
	setColor (p);
	setLineStyle (p);
	fprintf (fp, "  %g %g scale /%s findfont %g scalefont setfont\n",
					1.0/scale, -1.0/scale, psfont, pixsz*scale*mag);

	/* [x,y] is the location of the `align' position of the string and
	 * is the location about which we are to appear to rotate. Since PS
	 * always rotates about the lower left corner of string we need to 
	 * move the corner to where it will be after the rotation, then let
	 * PS rotate from there. Remember PS +Y is up.
	 */
	switch (align) {
	case PSOut::AT_MLEFT:
	    fprintf (fp, "  (%s) dup strsz\n", c.c_str());
	    fprintf (fp, "  exch pop 2 div dup %g sin mul\n", angle);
	    fprintf (fp, "  exch %g cos mul neg rmoveto\n", angle);
	    break;

	case PSOut::AT_MRIGHT:
	    fprintf (fp, "  (%s) dup strsz\n", c.c_str());
	    fprintf (fp, "  2 div dup %g sin mul 2 index %g cos mul sub\n",
								angle, angle);
	    fprintf (fp, "  3 1 roll %g cos mul exch %g sin mul add neg\n",
								angle, angle);
	    fprintf (fp, "  rmoveto\n");
	    break;

	case PSOut::AT_BLEFT:
	    fprintf (fp, "  (%s)\n", c.c_str());
	    break;

	case PSOut::AT_BCENTRE:
	    fprintf (fp, "  (%s) dup strsz\n", c.c_str());
	    fprintf (fp, "  pop 2 div dup %g cos mul neg\n", angle);
	    fprintf (fp, "  exch %g sin mul neg rmoveto\n", angle);
	    break;

	case PSOut::AT_TLEFT:
	    fprintf (fp, "  (%s) dup strsz\n", c.c_str());
	    fprintf (fp, "  exch pop dup %g sin mul\n", angle);
	    fprintf (fp, "  exch %g cos mul neg rmoveto\n", angle);
	    break;

	case PSOut::AT_TCENTRE:
	    fprintf (fp, "  (%s) dup strsz\n", c.c_str());
	    fprintf (fp, "  dup dup mul 3 2 roll 2 div dup dup mul\n");
	    fprintf (fp, "  exch 4 1 roll add sqrt 3 1 roll atan\n");
	    fprintf (fp, "  %g sub dup cos exch sin\n", angle);
	    fprintf (fp, "  3 2 roll dup 4 1 roll mul neg 3 1 roll mul neg\n");
	    fprintf (fp, "  rmoveto\n");
	    break;

	default:
	    printf ("PSOut::turned: unsupported align: %d\n", align);
	    abort();
	}

	fprintf (fp, "%g rotate show grestore\n", angle);
}

void
PSOut::image (int wid, int hei, bool blk, const std::function<PSColor(int, int)> &at)
{
	int x, y;
	int n;

	overimg = true;
	black = blk;

	/* set up postscript */
	fprintf (fp, "gsave /imgw %d def /imgh %d def\n", wid, hei);
	fprintf (fp, "  %d %d translate\n", 0, 0);
	fprintf (fp, "  imgw imgh scale\n");
	fprintf (fp, "  imgw imgh 8 [imgw 0 0 imgh neg 0 imgh]\n");
	fprintf (fp, "  { currentfile imgw string readhexstring pop }");

	/* if color use 8 bits per pixel, RGB format, else 8 bit gray */
	if (color)
	    fprintf (fp, " false 3 colorimage\n");
	else
	    fprintf (fp, " image\n");

	/* postscript draws bottom-to-top so draw bottom up */
	n = 0;
	for (y = hei-1; y >= 0; --y) {
	    for (x = 0; x < wid; x++) {
		PSColor xc = at (x, y);
		if (color) {
		    fprintf (fp, "%02x%02x%02x", xc.red>>8, xc.green>>8,
								xc.blue>>8);
		    if (((++n)%12) == 0)
			fprintf (fp, "\n");
		} else {
		    fprintf (fp, "%02x", SMPTE(xc)>>8);
		    if (((++n)%36) == 0)
			fprintf (fp, "\n");
		}
	    }
	}

	fprintf (fp, "\ngrestore\n");
}

/* XFill and XDraw arc. same goofyness with whether it includes outter edge.
 */
void
PSOut::arc (int x, int y, int w, int h, int a1, int a2, int fill)
{
	/* seems ellipse can't handle the thin cases */
	if (w == 0 && h == 0)
	    return;
	if (w == 0 || h == 0)
	    seg (x, y, x+w, y+h);
	else {
	    double hp = (w&1) ? 0 : 0.5; /* add half pixel for even widths */
	    fprintf (fp, "newpath %g %g 0 %g %g %g %g ellipse %s\n",
			    x+(w-fill)/2.0+hp, y+(h-fill)/2.0+hp, w/2.0, h/2.0,
			    360-(a1 + a2)/64.0,
			    360-a1/64.0,
			    fill ? "fill" : "stroke");
	}
}

void
PSOut::poly (const int *xy, int nxp, int mode, int fill)
{
	int i;

	if (nxp < 1)
	    return;

	if (nxp < 3 || mode == 1) {
	    const char *lt = mode == 0 ? "lineto" : "rlineto";

	    fprintf (fp, "newpath %d %d moveto\n", xy[0], xy[1]);
	    for (i = 1; i < nxp; i++)
		fprintf (fp, "  %d %d %s\n", xy[2*i], xy[2*i+1], lt);
	    fprintf (fp, "%s\n", fill ? "fill" : "stroke");
	} else if (nxp < 8) {
	    /* not enough points for a sensible spline */
	    fprintf (fp, "newpath %d %d moveto", xy[0], xy[1]);
	    for (i = 1; i < nxp; i++)
		fprintf (fp, " %d %d lineto", xy[2*i], xy[2*i+1]);
	    fprintf (fp, " %s\n", fill ? "fill" : "stroke");
	} else {
	    /* Spline requires at least 3 absolute points */
	    fprintf (fp, "newpath\n  [");
	    for (i = 0; i < nxp; i++)
		fprintf (fp, " %d %d ", xy[2*i], xy[2*i+1]);
	    fprintf (fp, "]\nSpline %s\n", fill ? "fill" : "stroke");
	}
}

void
PSOut::rect (int x, int y, int w, int h, int fill)
{
	fprintf (fp, "newpath %d %d moveto %d %d lineto %d %d lineto\n",
				    x, y,   x+w, y,   x+w, y+h);
	fprintf (fp, "%d %d lineto %d %d lineto", x, y+h, x, y);
	fprintf (fp, " %s\n", fill ? "fill" : "stroke");
}

/* draw a line from [x1,y1] to [x2,y2] */
void
PSOut::seg (int x1, int y1, int x2, int y2)
{
	fprintf (fp, " %4d %4d moveto %4d %4d lineto ", x1, y1, x2, y2);
}

void
PSOut::printTime (int x, int y)
{
	char *ct;
	int ctl;

#if defined(__STDC__) || defined(__cplusplus)	/* [patched] 11: MSVC defines __STDC__ only for C, not C++ (requested by Forrest Cowcat) */
	struct tm *tmp;
	time_t t;

	(void) time (&t);
	tmp = gmtime (&t);
	if (tmp) {
	    static char mons[12][4] = {
		"Jan", "Feb", "Mar", "Apr", "May", "Jun",
		"Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
	    };
	    static char days[7][4] = {
		"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
	    };
	    char buf[128];

	    (void) sprintf (buf, "%s %s %2d %02d:%02d:%02d %d",
	    	days[tmp->tm_wday], mons[tmp->tm_mon], tmp->tm_mday,
		tmp->tm_hour, tmp->tm_min, tmp->tm_sec, tmp->tm_year+1900);
	    fprintf (fp, "(Generated %s UTC) %d %d cstr\n", buf , x, y);
	    return;
	}
#else
	long t;

	time (&t);
#endif

	/* use local time if not standard C or no gmtime() */
	ct = ctime (&t);
	ctl = (int)(strlen (ct)-1);	/* chop trailing '\n' */

	fprintf (fp, "(Generated %.*s Local Time) %d %d cstr\n", ctl, ct, x, y);
}

/* given a string to draw in postscript, look it over for characters to be
 * escaped. */
std::string
PSOut::clean (const char *s, int l)
{
	std::string o;

	if (l < 0)
	    l = (int)strlen (s);
	for (int i = 0; i < l; i++) {
	    char c = s[i];
	    if (c == '(' || c == ')' || c == '\\')
		o += '\\';
	    o += c;
	}
	return (o);
}

std::string
PSOut::fontName (const char *fam, bool bold, bool ital)
{
#define	PSDEFFAM	4		/* psmaps[] when no match found */
	typedef struct {
	    const char *famkey;		/* lowercase FONT family key string */
	    const char *psfam;		/* ps family */
	    const char *pslight;		/* ps light suffix, if any */
	    const char *psbold;		/* ps bold suffix, if any */
	    const char *psital;		/* ps italic suffix, if any */
	} PSMap;
	static const PSMap psmaps[] = {
	    {"avantgarde", "AvantGarde",       "Book",  "Demi", "Oblique"},
	    {"bookman",    "Bookman",          "Light", "Demi", "Italic"},
	    {"century",    "NewCenturySchlbk", 0,       "Bold", "Italic"},
	    {"lucidatypewriter", "Courier",    0,       "Bold", "Oblique"},
	    {"courier",    "Courier",          0,       "Bold", "Oblique"},
	    {"helvetica",  "Helvetica",        0,       "Bold", "Oblique"},
	    {"palatino",   "Palatino",         0,       "Bold", "Italic"},
	    {"symbol",     "Symbol",           0,       0,      0},
	    {"times",      "Times",            0,       "Bold", "Italic"},
	};
	char psname[64];
	const PSMap *psm;
	int i;

	/* find psmaps[] that matches family, or use default */
	for (i = 0; i < (int)std::size(psmaps); i++)
	    if (strstr (fam, psmaps[i].famkey))
		break;
	if (i == (int)std::size(psmaps))
	    i = PSDEFFAM;
	psm = &psmaps[i];

	/* assemble ps name */
	strcpy (psname, psm->psfam);
	if (bold) {
	    if (psm->psbold) {
		strcat (psname, "-");
		strcat (psname, psm->psbold);
	    }
	} else {
	    if (psm->pslight) {
		strcat (psname, "-");
		strcat (psname, psm->pslight);
	    }
	}
	if (ital) {
	    if (psm->psital) {
		if (!strchr (psname, '-'))
		    strcat (psname, "-");
		strcat (psname, psm->psital);
	    }
	}

	return (psname);
}

/* RGB -> HSV, all [0..1) */
void
ps_toHSV (double r, double g, double b, double *hp, double *sp, double *vp)
{
	double min, max, diff;
	double h, s, v;

	max = MYMAX (MYMAX (r, g), b);
	min = MYMIN (MYMIN (r, g), b);
	diff = max - min;
	v = max;
	s = max != 0 ? diff/max : 0;
	if (s == 0)
	    h = 0;
	else {
	    double rc = (max - r)/diff;
	    double gc = (max - g)/diff;
	    double bc = (max - b)/diff;
	    if (r == max)
		h = bc - gc;
	    else if (g == max)
		h = 2 + rc - bc;
	    else
		h = 4 + gc - rc;
	    if (h < 0)
		h += 6;
	    h /= 6;
	}

	*hp = h;
	*sp = s;
	*vp = v;
}

/* HSV -> RGB, all [0..1) */
void
ps_toRGB (double h, double s, double v, double *rp, double *gp, double *bp)
{
	double r, g, b;
	double f, p, q, t;
	int i;

	if (v == 0) 
	    r = g = b = 0.0;
	else if (s == 0)
	    r = g = b = v;
	else {
	    h *= 6;
	    i = (int)floor(h);
	    f = h - i;
	    p = v * (1.0 - s);
	    q = v * (1.0 - s * f);
	    t = v * (1.0 - s * (1.0 - f));

	    switch (i) {
	    default: /* FALLTHRU */
	    case 0: r = v; g = t; b = p; break;
	    case 1: r = q; g = v; b = p; break;
	    case 2: r = p; g = v; b = t; break;
	    case 3: r = p; g = q; b = v; break;
	    case 4: r = t; g = p; b = v; break;
	    case 5: r = v; g = p; b = q; break;
	    }
	}

	*rp = r;
	*gp = g;
	*bp = b;
}
