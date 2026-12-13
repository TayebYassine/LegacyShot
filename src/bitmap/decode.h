/* Picture file reader. Decoded pictures are 24-bit images. */
#ifndef LS_DECODE_H
#define LS_DECODE_H

#include "bitmap/image.h"

/* Read a picture file (BMP, GIF, PNG or JPEG). Return 1 on success. */
int decode_image_file(const char* path, struct ls_image* out);

int bmp_decode(const unsigned char* data, unsigned long len,
               struct ls_image* out);
int gif_decode(const unsigned char* data, unsigned long len,
               struct ls_image* out);
int png_decode(const unsigned char* data, unsigned long len,
               struct ls_image* out);
int jpeg_decode(const unsigned char* data, unsigned long len,
                struct ls_image* out);

#endif
