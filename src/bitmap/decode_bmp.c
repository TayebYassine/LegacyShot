/* BMP reader. GDI does the palette and depth conversion for us. */
#include "bitmap/decode.h"

#include <windows.h>

/* Read a 32-bit little-endian value. */
static unsigned long rd32(const unsigned char* p) {
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
           ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

/* Decode a BMP file into an image. */
int bmp_decode(const unsigned char* data, unsigned long len,
               struct ls_image* out) {
    const BITMAPINFO* bi;
    const BITMAPINFOHEADER* hdr;
    unsigned long off;
    unsigned long need;
    HDC screen;
    HDC mem;
    HBITMAP bmp;
    HGDIOBJ old;
    void* bits;
    int w;
    int h;
    int bpp;
    int ok;

    if (len < 54) {
        return 0;
    }
    off = rd32(data + 10);
    hdr = (const BITMAPINFOHEADER*)(data + 14);
    if (rd32(data + 14) < 40 || rd32(data + 14) > len - 14) {
        return 0;
    }
    w = (int)hdr->biWidth;
    h = (int)hdr->biHeight;
    bpp = (int)hdr->biBitCount;
    if (w <= 0 || h == 0 || w > 20000) {
        return 0;
    }
    if (h < 0) {
        h = -h;
    }
    if (h > 20000) {
        return 0;
    }
    if (bpp != 1 && bpp != 4 && bpp != 8 && bpp != 16 && bpp != 24 &&
        bpp != 32) {
        return 0;
    }
    /* GDI reads the pixels as plain rows. RLE files and 16/32-bit files with
       bit masks need a decoder we do not have, so say no instead of showing
       a black picture. */
    if (hdr->biCompression != BI_RGB) {
        return 0;
    }
    /* GDI reads 2^bpp palette entries when biClrUsed is 0. Keep them in
       the file, or the read goes past the buffer. */
    if (bpp <= 8) {
        unsigned long used;

        used = hdr->biClrUsed;
        if (used == 0) {
            used = 1UL << bpp;
        }
        if (used > 256) {
            used = 256;
        }
        if (14UL + 40UL + used * 4UL > len) {
            return 0;
        }
    }
    need = ((unsigned long)w * (unsigned long)bpp + 31UL) / 32UL * 4UL *
           (unsigned long)h;
    if (off >= len || need > len - off) {
        return 0;
    }
    bi = (const BITMAPINFO*)hdr;

    screen = GetDC(NULL);
    if (screen == NULL) {
        return 0;
    }
    bits = NULL;
    bmp = CreateDIBSection(screen, bi, DIB_RGB_COLORS, &bits, NULL, 0);
    mem = CreateCompatibleDC(screen);
    ReleaseDC(NULL, screen);
    if (bmp == NULL || mem == NULL) {
        if (bmp != NULL) {
            DeleteObject(bmp);
        }
        if (mem != NULL) {
            DeleteDC(mem);
        }
        return 0;
    }
    old = SelectObject(mem, bmp);
    ok = SetDIBits(mem, bmp, 0, (UINT)h, data + off, bi, DIB_RGB_COLORS) != 0;
    if (ok) {
        ok = image_create(out, w, h);
    }
    if (ok) {
        ok = BitBlt(out->dc, 0, 0, w, h, mem, 0, 0, SRCCOPY) ? 1 : 0;
    }
    SelectObject(mem, old);
    DeleteDC(mem);
    DeleteObject(bmp);
    return ok;
}
