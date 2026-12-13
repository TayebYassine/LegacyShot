/* Image file encoders. */
#ifndef LS_ENCODE_H
#define LS_ENCODE_H

#include "bitmap/image.h"
#include "app/settings.h"

/* File extension for a format, with the dot. */
const char* encode_extension(int format);

/* Encode the image and write the file. Return 1 on success. */
int encode_image(const struct ls_image* img, const struct ls_settings* s,
                 const char* path);

/* Raw encoders. They keep the data in memory. */
struct ls_buf;
struct ls_palette;

int png_encode(struct ls_buf* out, const unsigned char* rgb, int w, int h,
               int stride, int level);
int png_encode_pal(struct ls_buf* out, const unsigned char* idx, int w, int h,
                   const unsigned char* pal, int pal_count, int level);
int gif_encode(struct ls_buf* out, const unsigned char* idx, int w, int h,
               const unsigned char* pal, int pal_count);
int jpeg_encode(struct ls_buf* out, const unsigned char* rgb,
                const unsigned char* gray, int w, int h, int stride,
                int quality, int use_gray);
int bmp_encode(struct ls_buf* out, const struct ls_image* img, int depth,
               const unsigned char* idx, const unsigned char* pal,
               int pal_count);

#endif
