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
/* jpegread.cpp: read a JPEG file into a palette and its indices.  [patched] 53, requested by Forrest
 * Cowcat: jpegRead() moved here from jpeg2pm.cpp unchanged, so the Windows interface can use it too.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>

extern "C" {
#include "jpeglib.h"
}
#include "jpegread.h"


/* lib jpeg's error scheme */
struct my_error_mgr {
    struct jpeg_error_mgr pub;	/* "public" fields */
    jmp_buf setjmp_buffer;	/* for return to caller */
};
typedef struct my_error_mgr *my_error_ptr;
static void
my_error_exit (j_common_ptr cinfo)
{
	my_error_ptr myerr = (my_error_ptr) cinfo->err;
	longjmp(myerr->setjmp_buffer, 1);
}

unsigned char *
jpegRead(FILE *infile, int *width, int *height, unsigned char r[256],
unsigned char g[256], unsigned char b[256], char why[])
{
	struct jpeg_decompress_struct cinfo;
	struct my_error_mgr jerr;
	unsigned char *retBuffer=NULL;
	unsigned char *rb;
	JSAMPARRAY buffer;		/* Output row buffer */
	int row_stride;			/* physical row in output buffer */
	int i;

	/* set up the normal JPEG error routines, then override error_exit */
	cinfo.err = jpeg_std_error(&jerr.pub);
	jerr.pub.error_exit = my_error_exit;

	/* Establish the setjmp return context for my_error_exit to use. */
	if (setjmp(jerr.setjmp_buffer)) {
	    /* If we get here, the JPEG code has signaled an error. */
	    jpeg_destroy_decompress(&cinfo);
	    if (retBuffer)
		free(retBuffer);
	    strcpy (why, "jpeg reports error during decompression");
	    return (NULL);
	}

	/* init decompression.
	 * We can ignore the return value from jpeg_read_header since
	 *   (a) suspension is not possible with the stdio data source, and
	 *   (b) we passed TRUE to reject a tables-only JPEG file as an error.
	 * See libjpeg.doc for more info.
	 */
	jpeg_create_decompress(&cinfo);
	jpeg_stdio_src(&cinfo, infile);
	(void) jpeg_read_header(&cinfo, TRUE);

	/* start decompression, 1-byte pixels, 256 colors */
  	cinfo.quantize_colors = TRUE; 
	cinfo.desired_number_of_colors = 256;
	cinfo.two_pass_quantize = TRUE;
	cinfo.out_color_space = JCS_RGB;
	jpeg_start_decompress(&cinfo);

	/* get image memory */
	if (!(retBuffer = (unsigned char *) malloc(cinfo.output_width 
			* cinfo.output_height * cinfo.output_components))) {
	    jpeg_destroy_decompress(&cinfo);
	    strcpy (why, "Couldn't create space for JPEG read");
	    return(NULL);
	}

	/* Make a one-row-high sample array that will go away when done */
	row_stride = cinfo.output_width * cinfo.output_components;
	buffer = (*cinfo.mem->alloc_sarray)
			    ((j_common_ptr) &cinfo, JPOOL_IMAGE, row_stride, 1);

	/* loop through file, creating image array */
	rb = retBuffer;
	row_stride = cinfo.output_width * cinfo.output_components;
	while (cinfo.output_scanline < cinfo.output_height) {
	    (void) jpeg_read_scanlines(&cinfo, buffer, 1);
	    memcpy(rb,buffer[0],row_stride);
	    rb += row_stride;
	}

	/* report back size */
	*width =  cinfo.output_width;
	*height =  cinfo.output_height;

	/* set up X colormap */
	if (cinfo.out_color_components  == 3) {
	    for (i=0; i < cinfo.actual_number_of_colors; i++) {
		r[i] = (unsigned char)cinfo.colormap[0][i];
		g[i] = (unsigned char)cinfo.colormap[1][i];
		b[i] = (unsigned char)cinfo.colormap[2][i];
	    }
	} else {
	    for (i=0; i < cinfo.actual_number_of_colors; i++) {
		r[i] = g[i] = b[i] = (unsigned char)cinfo.colormap[0][i];
	    }
	}

	/* clean up and done */
	(void) jpeg_finish_decompress(&cinfo);
	jpeg_destroy_decompress(&cinfo);
	return (retBuffer);
}
