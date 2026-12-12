/* Screen image in a 24-bit DIB. */
#ifndef LS_IMAGE_H
#define LS_IMAGE_H

#include <windows.h>

struct ls_image {
    HBITMAP bmp;
    HDC dc;
    void* bits;
    int width;
    int height;
    int stride;
};

/* Make an empty 24-bit image. Return 1 on success. */
int image_create(struct ls_image* img, int w, int h);

/* Copy a screen area into a new image. Return 1 on success. */
int image_capture(struct ls_image* img, int x, int y, int w, int h,
                  int layered);

/* Copy a part of one image into another. Return 1 on success. */
int image_crop(const struct ls_image* src, struct ls_image* dst, int x, int y,
               int w, int h);

/* Release the bitmap and DC. */
void image_free(struct ls_image* img);

#endif
