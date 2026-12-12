/* Screen capture into a 24-bit top-down DIB. */
#include "core/image.h"

#include <string.h>

#include <windows.h>

#define LS_BPP 24

/* Make a 24-bit DIB and its device context. */
static int image_alloc(struct ls_image* img, int w, int h) {
    BITMAPINFO bi;
    HDC screen;
    HBITMAP bmp;
    HDC mem;
    HGDIOBJ old;
    void* bits;

    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = LS_BPP;
    bi.bmiHeader.biCompression = BI_RGB;
    bi.bmiHeader.biSizeImage = 0;
    bi.bmiHeader.biXPelsPerMeter = 0;
    bi.bmiHeader.biYPelsPerMeter = 0;
    bi.bmiHeader.biClrUsed = 0;
    bi.bmiHeader.biClrImportant = 0;

    screen = GetDC(NULL);
    if (screen == NULL) {
        return 0;
    }
    bits = NULL;
    bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (bmp == NULL) {
        ReleaseDC(NULL, screen);
        return 0;
    }
    mem = CreateCompatibleDC(screen);
    if (mem == NULL) {
        DeleteObject(bmp);
        ReleaseDC(NULL, screen);
        return 0;
    }
    old = SelectObject(mem, bmp);
    if (old == NULL) {
        DeleteDC(mem);
        DeleteObject(bmp);
        ReleaseDC(NULL, screen);
        return 0;
    }
    ReleaseDC(NULL, screen);

    img->bmp = bmp;
    img->dc = mem;
    img->bits = bits;
    img->width = w;
    img->height = h;
    img->stride = ((w * 3) + 3) & ~3;
    return 1;
}

/* Make an empty image. */
int image_create(struct ls_image* img, int w, int h) {
    if (w <= 0 || h <= 0) {
        return 0;
    }
    if (!image_alloc(img, w, h)) {
        return 0;
    }
    memset(img->bits, 0, (unsigned long)img->stride * (unsigned long)h);
    return 1;
}

/* Copy a screen area into an image. */
int image_capture(struct ls_image* img, int x, int y, int w, int h,
                  int layered) {
    HDC screen;
    DWORD rop;

    if (w <= 0 || h <= 0) {
        return 0;
    }
    if (!image_alloc(img, w, h)) {
        return 0;
    }
    screen = GetDC(NULL);
    if (screen == NULL) {
        image_free(img);
        return 0;
    }
    rop = SRCCOPY;
    if (layered) {
        rop |= CAPTUREBLT;
    }
    BitBlt(img->dc, 0, 0, w, h, screen, x, y, rop);
    ReleaseDC(NULL, screen);
    return 1;
}

/* Copy a part of an image into another image. */
int image_crop(const struct ls_image* src, struct ls_image* dst, int x, int y,
               int w, int h) {
    if (w <= 0 || h <= 0) {
        return 0;
    }
    if (!image_alloc(dst, w, h)) {
        return 0;
    }
    BitBlt(dst->dc, 0, 0, w, h, src->dc, x, y, SRCCOPY);
    return 1;
}

/* Free the bitmap and the device context. */
void image_free(struct ls_image* img) {
    if (img->dc != NULL) {
        DeleteDC(img->dc);
        img->dc = NULL;
    }
    if (img->bmp != NULL) {
        DeleteObject(img->bmp);
        img->bmp = NULL;
    }
    img->bits = NULL;
}
