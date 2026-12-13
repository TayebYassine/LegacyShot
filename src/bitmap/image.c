/* Screen capture into a 24-bit top-down DIB. */
#include "bitmap/image.h"

#include <stdlib.h>
#include <string.h>

#include <windows.h>

#include "platform/platform.h"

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

/* Turn the rows of an image around, top to bottom. */
static void flip_rows(struct ls_image* img) {
    unsigned char* tmp;
    unsigned char* a;
    unsigned char* b;
    int y;

    tmp = (unsigned char*)malloc((unsigned long)img->stride);
    if (tmp == NULL) {
        return;
    }
    for (y = 0; y < img->height / 2; ++y) {
        a = (unsigned char*)img->bits + (unsigned long)y * img->stride;
        b = (unsigned char*)img->bits +
            (unsigned long)(img->height - 1 - y) * img->stride;
        memcpy(tmp, a, (size_t)img->stride);
        memcpy(a, b, (size_t)img->stride);
        memcpy(b, tmp, (size_t)img->stride);
    }
    free(tmp);
}

/* Copy a screen area with a bitmap that matches the screen, then read it
   with GetDIBits. The Win9x display drivers fail a blit straight into a DIB
   section, and this way always works. */
static int capture_ddb(struct ls_image* img, int x, int y, int w, int h) {
    HDC screen;
    HDC mem;
    HBITMAP ddb;
    HGDIOBJ old;
    BITMAPINFO bi;
    int ok;

    screen = GetDC(NULL);
    if (screen == NULL) {
        return 0;
    }
    mem = CreateCompatibleDC(screen);
    ddb = CreateCompatibleBitmap(screen, w, h);
    if (mem == NULL || ddb == NULL) {
        if (ddb != NULL) {
            DeleteObject(ddb);
        }
        if (mem != NULL) {
            DeleteDC(mem);
        }
        ReleaseDC(NULL, screen);
        return 0;
    }
    old = SelectObject(mem, ddb);
    ok = BitBlt(mem, 0, 0, w, h, screen, x, y, SRCCOPY) ? 1 : 0;
    SelectObject(mem, old);

    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = LS_BPP;
    bi.bmiHeader.biCompression = BI_RGB;

    if (ok) {
        ok = image_create(img, w, h);
    }
    if (ok &&
        GetDIBits(mem, ddb, 0, (UINT)h, img->bits, &bi, DIB_RGB_COLORS) == 0) {
        /* Some old drivers only take a bottom-up request. */
        bi.bmiHeader.biHeight = h;
        if (GetDIBits(mem, ddb, 0, (UINT)h, img->bits, &bi, DIB_RGB_COLORS) ==
            0) {
            image_free(img);
            ok = 0;
        } else {
            flip_rows(img);
        }
    }
    DeleteDC(mem);
    DeleteObject(ddb);
    ReleaseDC(NULL, screen);
    return ok;
}

/* Copy a screen area into an image. */
int image_capture(struct ls_image* img, int x, int y, int w, int h,
                  int layered) {
    HDC screen;
    DWORD rop;
    int ok;

    if (w <= 0 || h <= 0) {
        return 0;
    }
    if (!platform_capture_via_dib()) {
        return capture_ddb(img, x, y, w, h);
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
    ok = BitBlt(img->dc, 0, 0, w, h, screen, x, y, rop) ? 1 : 0;
    ReleaseDC(NULL, screen);
    if (!ok) {
        /* Do not hand a black picture to the caller. Try the old way. */
        image_free(img);
        return capture_ddb(img, x, y, w, h);
    }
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
