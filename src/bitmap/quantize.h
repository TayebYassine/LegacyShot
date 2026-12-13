/* Color reduction to a palette. */
#ifndef LS_QUANTIZE_H
#define LS_QUANTIZE_H

#include "bitmap/image.h"

struct ls_palette {
    int count;
    unsigned char rgb[256][3];
};

/* Build a palette with at most max_colors entries. Return 1 on success. */
int quantize_build(const struct ls_image* img, int max_colors,
                   struct ls_palette* pal);

/* Map pixels to palette indexes. Caller owns out (width * height bytes). */
int quantize_map(const struct ls_image* img, const struct ls_palette* pal,
                 int dither, unsigned char* out);

#endif
