/****************************************************************************
 * NCSA Mosaic for the X Window System                                      *
 * Software Development Group                                               *
 * National Center for Supercomputing Applications                          *
 * University of Illinois at Urbana-Champaign                               *
 * 605 E. Springfield, Champaign IL 61820                                   *
 * mosaic@ncsa.uiuc.edu                                                     *
 *                                                                          *
 * Copyright (C) 1993, Board of Trustees of the University of Illinois      *
 *                                                                          *
 * NCSA Mosaic software, both binary and source (hereafter, Software) is    *
 * copyrighted by The Board of Trustees of the University of Illinois       *
 * (UI), and ownership remains with the UI.                                 *
 *                                                                          *
 * The UI grants you (hereafter, Licensee) a license to use the Software    *
 * for academic, research and internal business purposes only, without a    *
 * fee.  Licensee may distribute the binary and source code (if released)   *
 * to third parties provided that the copyright notice and this statement   *
 * appears on all copies and that no charge is associated with such         *
 * copies.                                                                  *
 *                                                                          *
 * Licensee may make derivative works.  However, if Licensee distributes    *
 * any derivative work based on or derived from the Software, then          *
 * Licensee will (1) notify NCSA regarding its distribution of the          *
 * derivative work, and (2) clearly notify users that such derivative       *
 * work is a modified version and not the original NCSA Mosaic              *
 * distributed by the UI.                                                   *
 *                                                                          *
 * Any Licensee wishing to make commercial use of the Software should       *
 * contact the UI, c/o NCSA, to negotiate an appropriate license for such   *
 * commercial use.  Commercial use includes (1) integration of all or       *
 * part of the source code into a product for sale or license by or on      *
 * behalf of Licensee to third parties, or (2) distribution of the binary   *
 * code or source code to third parties that need it to utilize a           *
 * commercial product sold or licensed by or on behalf of Licensee.         *
 *                                                                          *
 * UI MAKES NO REPRESENTATIONS ABOUT THE SUITABILITY OF THIS SOFTWARE FOR   *
 * ANY PURPOSE.  IT IS PROVIDED "AS IS" WITHOUT EXPRESS OR IMPLIED          *
 * WARRANTY.  THE UI SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY THE    *
 * USERS OF THIS SOFTWARE.                                                  *
 *                                                                          *
 * By using or copying this Software, Licensee agrees to abide by the       *
 * copyright law and all other applicable laws of the U.S. including, but   *
 * not limited to, export control laws, and the terms of this license.      *
 * UI shall have the right to terminate this license immediately by         *
 * written notice upon Licensee's breach of, or non-compliance with, any    *
 * of its terms.  Licensee may be held legally responsible for any          *
 * copyright infringement that is caused or encouraged by Licensee's        *
 * failure to abide by the terms of this license.                           *
 *                                                                          *
 * Comments and questions are welcome and can be sent to                    *
 * mosaic-x@ncsa.uiuc.edu.                                                  *
 ****************************************************************************/

/* Author: DXP 

 A lot of this is copied from the PNGLIB file example.c */


#ifdef HAVE_PNG
#include <stdio.h>
#include <X11/Intrinsic.h>

#include "mosaic.h"
#include "readPNG.h"

#include <setjmp.h>

#define MAX(x,y)  (((x) > (y)) ? (x) : (y))

#define PNG_DEBUG 0

unsigned char *
ReadPNG(FILE *infile,int *width, int *height, XColor *colrs)
{

    unsigned char *pixmap;
    unsigned char *p, *q;

    png_struct *png_ptr;
    png_info *info_ptr;

    png_byte *png_pixels, **row_pointers;
    int i, j;

    unsigned int bytesPerExpandedLine, packets;

    png_color std_color_cube[256];

        /* first check to see if its a valid PNG file. If not, return. */
        /* we assume that infile is a valid filepointer */
    {
	int ret;
	png_byte buf[8];

	ret = fread(buf, 1, 8, infile);
	
	if(ret != 8)
	    return 0;
	
	ret = png_check_sig(buf, 8);
	
	if(!ret)
	    return(0);
    }

        /* OK, it is a valid PNG file, so lets rewind it, and start 
	   decoding it */
    rewind(infile);

        /* allocate the structures */
    png_ptr = (png_struct *)malloc(sizeof(png_struct));
    if(!png_ptr)
	return 0;

    info_ptr = (png_info *)malloc(sizeof(png_info));
    if(!info_ptr) {
	free(png_ptr);
	return 0;
    }

        /* Establish the setjmp return context for png_error to use. */
    if (setjmp(png_ptr->jmpbuf)) {
	png_read_destroy(png_ptr, info_ptr, (png_info *)0); 
	fprintf(stderr, "libpng read error\n");
	
	free((char *)png_ptr);
	free((char *)info_ptr);
	
	return 0;
    }

        /* initialize the structures, info first for error handling */
    png_info_init(info_ptr);
    png_read_init(png_ptr);
    
        /* set up the input control */
    png_init_io(png_ptr, infile);
    
        /* read the file information */
    png_read_info(png_ptr, info_ptr);
    
        /* setup other stuff using the fields of png_info. */
    
    *width = (int)png_ptr->width;
    *height = (int)png_ptr->height;

#if PNG_DEBUG
    printf("\n\nbit depth = %d\n", info_ptr->bit_depth);
    printf("color type = %d\n", info_ptr->color_type);
    printf("compression type = %d\n", info_ptr->compression_type);
    printf("filter type = %d\n", info_ptr->filter_type);
    printf("interlace type = %d\n", info_ptr->interlace_type);
    printf("num colors = %d\n",info_ptr->num_palette);
#endif

        /* calculate the bytes per line (if the pixels were expanded 
	   to 1 pixel/byte */ 
    bytesPerExpandedLine=
	MAX((int) info_ptr->bit_depth >> 3,1) * info_ptr->channels * (*width);
#if PNG_DEBUG
    printf("bytesPerExpandedLine = %d\n", bytesPerExpandedLine);
#endif

        /* allocate the pixels grid which we will need to send to 
	   png_read_image(). Since Mosaic can only support 8-bit images 
	   for now, eventually most of the memory in this array will 
	   be wasted once we dither the image and the pnglib converts 
	   everything to palette indicies */
    png_pixels=(png_byte *)malloc(bytesPerExpandedLine * 
				  (*height) * sizeof(png_byte));

    row_pointers=(png_byte **) malloc((*height) * sizeof(png_byte *));
    for (i=0; i < *height; i++)
	row_pointers[i]=png_pixels+(bytesPerExpandedLine*i);


#if 0
        /* This handles alpha and transparency by replacing it with 
	   a background value. */
        /* its #if'ed out for now cause I don't have anything to 
	   test it with */
    {
	png_color_16 my_background;
	
	if (info_ptr->valid & PNG_INFO_bKGD)
	    png_set_background(png_ptr, &(info_ptr->background),
			      PNG_GAMMA_FILE, 1, 1.0);
	else
	    png_set_background(png_ptr, &my_background,
			       PNG_GAMMA_SCREEN, 0, 1.0);
    }
#endif

        /* strip 16-bit image pixels down to 8 bit */
    if (info_ptr->bit_depth == 16)
	png_set_strip_16(png_ptr);


        /* If its a color image then check if it has a palette. If it 
	   doesn't have a palette, then dither the image to 256 colors, 
	   and make up a palette - The palette it makes up usually is 
	   very bad. (Is this my fault?) */
    if (info_ptr->color_type & PNG_COLOR_MASK_COLOR) {

	if(! (info_ptr->valid & PNG_INFO_PLTE)) {
#if PNG_DEBUG
	    printf("dithering (RGB-palette)...\n");
#endif

	    for(i=0;i<256;i++) {
		std_color_cube[i].red=(i%6)*255.0/6;
		std_color_cube[i].green=((i/6)%6)*255.0/6;
		std_color_cube[i].blue=(i/36)*255.0/6;
	    }
	    info_ptr->palette=std_color_cube;
	    info_ptr->num_palette=256;
	    info_ptr->hist=NULL;

	    /* this should probably be dithering to 
	       Rdata.colors_per_inlined_image colors */
	    png_set_dither(png_ptr, std_color_cube, 
			   256, 
			   256, NULL, 1);
			   
	}
    }

        /* PNG files pack pixels of bit depths 1, 2, and 4 into bytes 
	   as small as they can. This expands pixels to 1 pixel per byte */
    if (info_ptr->bit_depth < 8)
	png_set_packing(png_ptr);


        /* Change a grayscale image to be represented as rgb. 
	   (How this is different from the png_set_expand() call above 
	   I'm not yet sure... */
    if (info_ptr->color_type == PNG_COLOR_TYPE_GRAY ||
	info_ptr->color_type == PNG_COLOR_TYPE_GRAY_ALPHA)
	png_set_gray_to_rgb(png_ptr);

        /* FINALLY - read the darn thing. */
    png_read_image(png_ptr, row_pointers);
    

        /* now that we have the (transformed to 8-bit RGB) image, we have to 
	     copy the resulting palette to our colormap. */

    if (info_ptr->valid & PNG_INFO_PLTE) {
	
	for (i=0; i < info_ptr->num_palette; i++) {
	    colrs[i].red = info_ptr->palette[i].red << 8;
	    colrs[i].green = info_ptr->palette[i].green << 8;
	    colrs[i].blue = info_ptr->palette[i].blue << 8;
	    colrs[i].pixel = i;
	    colrs[i].flags = DoRed|DoGreen|DoBlue;
	}
	
    }
    else {
	for (i=0; i < 256; i++) {
	    colrs[i].red = std_color_cube[i].red << 8;
	    colrs[i].green = std_color_cube[i].green << 8;
	    colrs[i].blue = std_color_cube[i].blue << 8;
	    colrs[i].pixel = i;
	    colrs[i].flags = DoRed|DoGreen|DoBlue;
	}	    
    }

        /* copy the pixel data from png_pixels to pixmap */

    pixmap = (png_byte *)malloc((*width) * (*height) * sizeof(png_byte));

    p = pixmap; q = png_pixels;

        /* if there is an alpha channel, we have to get rid of it in 
	   the pixmap, since I don't do anything with it yet */
    if (info_ptr->color_type & PNG_COLOR_MASK_ALPHA) {
#if DEBUG
	printf("Getting rid of alpha channel\n");
#endif
	for(i=0; i<*height; i++) {
	    q = row_pointers[i];
	    for(j=0; j<*width; j++) {
		*p++ = *q++; /*palette index*/
	    }
	}

	free((char *)png_pixels);
    }
    else {

#if DEBUG
	printf("No yucky alpha channel\n");
#endif
	for(i=0; i<*height; i++) {
	    q = row_pointers[i];
	    for(j=0; j<*width; j++) {
		*p++ = *q++; /*palette index*/
	    }
	}

	free((char *)png_pixels);

    }

        /* clean up after the read, and free any memory allocated */
    png_read_destroy(png_ptr, info_ptr, (png_info *)0);


       /* free the structures */
    free((char *)png_ptr);
    free((char *)info_ptr);
    

    return pixmap;
}


#endif
