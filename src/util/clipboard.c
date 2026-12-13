/* Clipboard helpers. */
#include "util/clipboard.h"

#include <windows.h>

#include "bitmap/image.h"

/* DROPFILES is missing from the old Watcom headers. The layout is fixed. */
struct ls_dropfiles {
    DWORD pFiles;
    POINT pt;
    BOOL fNC;
    BOOL fWide;
};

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

/* Put one file on the clipboard as a file list. Explorer then pastes the
   file into the open folder. */
int clipboard_set_file(HWND owner, const char* path) {
    struct ls_dropfiles* drop;
    HGLOBAL mem;
    char* text;
    DWORD size;
    int ok;

    size = (DWORD)sizeof(struct ls_dropfiles) + (DWORD)lstrlenA(path) + 2;
    if (!OpenClipboard(owner)) {
        return 0;
    }
    EmptyClipboard();
    mem = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, size);
    if (mem == NULL) {
        CloseClipboard();
        return 0;
    }
    drop = (struct ls_dropfiles*)GlobalLock(mem);
    if (drop == NULL) {
        GlobalFree(mem);
        CloseClipboard();
        return 0;
    }
    drop->pFiles = (DWORD)sizeof(struct ls_dropfiles);
    drop->fWide = FALSE;
    text = (char*)drop + sizeof(struct ls_dropfiles);
    lstrcpynA(text, path, (int)(size - (DWORD)sizeof(struct ls_dropfiles)));
    GlobalUnlock(mem);
    ok = SetClipboardData(CF_HDROP, mem) != NULL;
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
