#include <stdio.h>
#include <stdlib.h>

#include <Xm/Xm.h>

#include "xephem.h"

/* [patched] 53: jpegRead() is in jpegread.cpp */

/* read an open jpeg file and return a new pixmap and its size.
 * return 0 if ok, else fill why[] and return -1.
 */
int
jpeg2pm (Display *dsp,
Colormap cm,
FILE *jpegfp,
int *wp, int *hp,
Pixmap *pmp,
XColor xcols[256],
char why[])
{
	Window win = RootWindow(dsp, DefaultScreen(dsp));
	unsigned char *jpegpix;
	unsigned char r[256], g[256], b[256];
	XImage *xip;
	Pixmap pm;
	GC gc;
	int x, y;
	int w, h;
	int i;

	/* read the image */
	jpegpix = jpegRead (jpegfp, &w, &h, r, g, b, why);
	if (!jpegpix) {
	    strcpy (why, "Could not read jpeg image\n");
	    return (-1);
	}

	/* allocate colors -- don't be too fussy */
	for (i = 0; i < 256; i++) {
	    XColor *xcp = xcols+i;
	    xcp->red   = ((short)(r[i] & 0xf8) << 8) | 0x7ff;
	    xcp->green = ((short)(g[i] & 0xf8) << 8) | 0x7ff;
	    xcp->blue  = ((short)(b[i] & 0xf8) << 8) | 0x7ff;
	    if (!XAllocColor (dsp, cm, xcp)) {
		strcpy (why, "Can not get all image map colors");
		free ((void *)(jpegpix));
		if (i > 0)
		    freeXColors (dsp, cm, xcols, i);
		return (-1);
	    }
	}

	/* create XImage */
	xip = create_xim (w, h);
	if (!xip) {
	    freeXColors (dsp, cm, xcols, 256);
	    free ((void *)jpegpix);
	    strcpy (why, "No memory for image");
	    return (-1);
	}

	/* N.B. now obligued to free xip */

	/* fill XImage with image */
	for (y = 0; y < h; y++) {
	    int yrow = y*w;
	    for (x = 0; x < w; x++) {
		int gp = (int)jpegpix[x + yrow];
		unsigned long p = xcols[gp].pixel;
		XPutPixel (xip, x, y, p);
	    }
	}

	/* create pixmap and fill with image */
	pm = XCreatePixmap (dsp, win, w, h, xip->depth);
	gc = DefaultGC (dsp, DefaultScreen(dsp));
	XPutImage (dsp, pm, gc, xip, 0, 0, 0, 0, w, h);

	/* free jpegpix and xip */
	free ((void *)jpegpix);
	free ((void *)xip->data);
	xip->data = NULL;
	XDestroyImage (xip);

	/* that's it! */
	*wp = w;
	*hp = h;
	*pmp = pm;
	return (0);
}

