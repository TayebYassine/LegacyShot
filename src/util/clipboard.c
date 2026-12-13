/* Clipboard helpers. */
#include "util/clipboard.h"

#include <windows.h>

#include "bitmap/image.h"

/* Put ANSI text on the clipboard. */
int clipboard_set_text(HWND owner, const char* text) {
    int len;
    HGLOBAL mem;
    char* dst;
    int ok;

    len = lstrlenA(text) + 1;
    if (!OpenClipboard(owner)) {
        return 0;
    }
    EmptyClipboard();
    mem = GlobalAlloc(GMEM_MOVEABLE, (DWORD)len);
    if (mem == NULL) {
        CloseClipboard();
        return 0;
    }
    dst = (char*)GlobalLock(mem);
    if (dst == NULL) {
        GlobalFree(mem);
        CloseClipboard();
        return 0;
    }
    lstrcpynA(dst, text, len);
    GlobalUnlock(mem);
    ok = SetClipboardData(CF_TEXT, mem) != NULL;
    if (!ok) {
        GlobalFree(mem);
    }
    CloseClipboard();
    return ok;
}

/* Put the image on the clipboard as a DIB. */
int clipboard_set_dib(HWND owner, const struct ls_image* img) {
    BITMAPINFOHEADER* hdr;
    HGLOBAL mem;
    unsigned char* p;
    unsigned long size;
    int y;
    int ok;

    size = sizeof(BITMAPINFOHEADER) +
           (unsigned long)img->stride * (unsigned long)img->height;
    if (!OpenClipboard(owner)) {
        return 0;
    }
    EmptyClipboard();
    mem = GlobalAlloc(GMEM_MOVEABLE, size);
    if (mem == NULL) {
        CloseClipboard();
        return 0;
    }
    hdr = (BITMAPINFOHEADER*)GlobalLock(mem);
    if (hdr == NULL) {
        GlobalFree(mem);
        CloseClipboard();
        return 0;
    }
    hdr->biSize = sizeof(BITMAPINFOHEADER);
    hdr->biWidth = img->width;
    hdr->biHeight = img->height;
    hdr->biPlanes = 1;
    hdr->biBitCount = 24;
    hdr->biCompression = BI_RGB;
    hdr->biSizeImage = (DWORD)img->stride * (DWORD)img->height;
    hdr->biXPelsPerMeter = 2835;
    hdr->biYPelsPerMeter = 2835;
    hdr->biClrUsed = 0;
    hdr->biClrImportant = 0;

    p = (unsigned char*)hdr + sizeof(BITMAPINFOHEADER);
    for (y = img->height - 1; y >= 0; --y) {
        const unsigned char* row;

        row = (const unsigned char*)img->bits +
              (unsigned long)y * (unsigned long)img->stride;
        memcpy(p, row, (size_t)img->stride);
        p += img->stride;
    }
    GlobalUnlock(mem);
    ok = SetClipboardData(CF_DIB, mem) != NULL;
    if (!ok) {
        GlobalFree(mem);
    }
    CloseClipboard();
    return ok;
}
