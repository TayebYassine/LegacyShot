/* AVI reader for the player and a frame drawer on top of DrawDib. */
#include "media/avip.h"

#include <stdlib.h>
#include <string.h>

#include <windows.h>

#define LS_AVIP_STEP 512

typedef void*(WINAPI* ls_dd_open)(void);
typedef BOOL(WINAPI* ls_dd_close)(void*);
typedef BOOL(WINAPI* ls_dd_draw)(void*, HDC, int, int, int, int,
                                 LPBITMAPINFOHEADER, LPVOID, int, int, int, int,
                                 UINT);

static HMODULE g_lib;
static int g_state;
static void* g_hdd;
static ls_dd_open g_open;
static ls_dd_close g_close;
static ls_dd_draw g_draw;

/* Read a 32-bit little-endian value. */
static DWORD le32(const unsigned char* p) {
    return (DWORD)p[0] | ((DWORD)p[1] << 8) | ((DWORD)p[2] << 16) |
           ((DWORD)p[3] << 24);
}

/* Load the video for Windows library. Return 1 on success. */
static int vfw_ready(void) {
    FARPROC proc;

    if (g_state != 0) {
        return g_state > 0;
    }
    g_state = -1;
    g_lib = LoadLibraryA("msvfw32.dll");
    if (g_lib == NULL) {
        return 0;
    }
    proc = GetProcAddress(g_lib, "DrawDibOpen");
    if (proc != NULL) {
        memcpy(&g_open, &proc, sizeof(g_open));
    }
    proc = GetProcAddress(g_lib, "DrawDibClose");
    if (proc != NULL) {
        memcpy(&g_close, &proc, sizeof(g_close));
    }
    proc = GetProcAddress(g_lib, "DrawDibDraw");
    if (proc != NULL) {
        memcpy(&g_draw, &proc, sizeof(g_draw));
    }
    if (g_open == NULL || g_draw == NULL) {
        return 0;
    }
    g_hdd = g_open();
    if (g_hdd == NULL) {
        return 0;
    }
    g_state = 1;
    return 1;
}

/* Read bytes at a file position. */
static int rd_at(HANDLE file, DWORD pos, void* buf, DWORD len) {
    DWORD got;

    if (SetFilePointer(file, (LONG)pos, NULL, FILE_BEGIN) ==
        INVALID_SET_FILE_POINTER) {
        return 0;
    }
    got = 0;
    if (!ReadFile(file, buf, len, &got, NULL) || got != len) {
        return 0;
    }
    return 1;
}

/* Add one frame to the index. */
static int add_frame(struct ls_avip* a, DWORD off, DWORD size) {
    struct ls_avip_frame* grown;
    int cap;

    if (a->frames >= a->index_cap) {
        cap = a->index_cap == 0 ? LS_AVIP_STEP : a->index_cap * 2;
        grown = (struct ls_avip_frame*)malloc((unsigned long)cap *
                                              sizeof(struct ls_avip_frame));
        if (grown == NULL) {
            return 0;
        }
        if (a->index != NULL) {
            memcpy(grown, a->index,
                   (unsigned long)a->frames * sizeof(struct ls_avip_frame));
            free(a->index);
        }
        a->index = grown;
        a->index_cap = cap;
    }
    a->index[a->frames].off = off;
    a->index[a->frames].size = size;
    ++a->frames;
    return 1;
}

/* Read one stream list and keep the video stream. */
static void parse_strl(struct ls_avip* a, DWORD from, DWORD to) {
    unsigned char buf[1096];
    DWORD pos;
    DWORD size;
    unsigned int scale;
    unsigned int rate;

    pos = from;
    while (pos + 8 <= to) {
        if (!rd_at(a->file, pos, buf, 8)) {
            return;
        }
        size = le32(buf + 4);
        if (pos + 8 + size > to) {
            return;
        }
        if (memcmp(buf, "strh", 4) == 0 && size >= 56 && size <= 1096) {
            if (rd_at(a->file, pos + 8, buf, 56)) {
                scale = (unsigned int)le32(buf + 20);
                rate = (unsigned int)le32(buf + 24);
                if (scale > 0 && rate > 0) {
                    a->fps = (int)((rate + scale / 2) / scale);
                }
            }
        } else if (memcmp(buf, "strf", 4) == 0 && size >= 40 &&
                   size <= sizeof(a->fmt)) {
            if (rd_at(a->file, pos + 8, a->fmt, size)) {
                a->fmt_size = size;
            }
        }
        pos += 8 + size + (size & 1);
    }
}

/* Walk the header and count the streams. */
static void parse_hdrl(struct ls_avip* a, DWORD from, DWORD to) {
    unsigned char buf[1096];
    DWORD pos;
    DWORD size;
    DWORD usec;

    pos = from;
    while (pos + 8 <= to) {
        if (!rd_at(a->file, pos, buf, 8)) {
            return;
        }
        size = le32(buf + 4);
        if (pos + 8 + size > to) {
            return;
        }
        if (memcmp(buf, "LIST", 4) == 0 && size >= 4) {
            if (rd_at(a->file, pos + 8, buf, 4) &&
                memcmp(buf, "strl", 4) == 0) {
                parse_strl(a, pos + 12, pos + 8 + size);
            }
        } else if (memcmp(buf, "avih", 4) == 0 && size >= 40) {
            if (rd_at(a->file, pos + 8, buf, size > 1096 ? 1096 : size)) {
                usec = le32(buf);
                if (usec > 0) {
                    a->fps = (int)(1000000UL / usec);
                }
                a->width = (int)le32(buf + 32);
                a->height = (int)le32(buf + 36);
            }
        }
        pos += 8 + size + (size & 1);
    }
}

/* Open an AVI file and read its index. */
int avip_open(struct ls_avip* a, const char* path) {
    unsigned char buf[64];
    BITMAPINFOHEADER* fmt;
    DWORD pos;
    DWORD size;
    DWORD movi_start;
    DWORD movi_end;
    DWORD off;
    DWORD len;
    int ok;

    memset(a, 0, sizeof(*a));
    a->file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL,
                          OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (a->file == INVALID_HANDLE_VALUE) {
        a->file = NULL;
        return 0;
    }
    a->file_size = GetFileSize(a->file, NULL);
    if (a->file_size < 16 || !rd_at(a->file, 0, buf, 12)) {
        avip_close(a);
        return 0;
    }
    if (memcmp(buf, "RIFF", 4) != 0 || memcmp(buf + 8, "AVI ", 4) != 0) {
        avip_close(a);
        return 0;
    }

    movi_start = 0;
    movi_end = 0;
    pos = 12;
    while (pos + 8 <= a->file_size) {
        if (!rd_at(a->file, pos, buf, 8)) {
            break;
        }
        size = le32(buf + 4);
        if (size > a->file_size || pos + 8 + size > a->file_size) {
            break;
        }
        if (memcmp(buf, "LIST", 4) == 0 && size >= 4) {
            if (rd_at(a->file, pos + 8, buf, 4)) {
                if (memcmp(buf, "hdrl", 4) == 0) {
                    parse_hdrl(a, pos + 12, pos + 8 + size);
                } else if (memcmp(buf, "movi", 4) == 0) {
                    movi_start = pos + 12;
                    movi_end = pos + 8 + size;
                }
            }
        }
        pos += 8 + size + (size & 1);
    }

    if (a->fmt_size < 40) {
        avip_close(a);
        return 0;
    }
    fmt = (BITMAPINFOHEADER*)a->fmt;
    if (fmt->biWidth <= 0 || fmt->biHeight == 0) {
        avip_close(a);
        return 0;
    }
    if (a->width <= 0) {
        a->width = (int)fmt->biWidth;
    }
    if (a->height <= 0) {
        a->height = (int)fmt->biHeight;
        if (a->height < 0) {
            a->height = -a->height;
        }
    }
    if (a->width > 4000 || a->height > 4000) {
        avip_close(a);
        return 0;
    }
    if (a->fps <= 0 || a->fps > 100) {
        a->fps = 10;
    }
    if (movi_start == 0) {
        avip_close(a);
        return 0;
    }
    if (movi_end > a->file_size) {
        movi_end = a->file_size;
    }

    ok = 1;
    pos = movi_start;
    while (pos + 8 <= movi_end) {
        if (!rd_at(a->file, pos, buf, 8)) {
            break;
        }
        off = pos + 8;
        len = le32(buf + 4);
        if (len > a->file_size || off + len > a->file_size) {
            break;
        }
        if (buf[0] >= '0' && buf[0] <= '9' && buf[2] == 'd') {
            if (!add_frame(a, off, len)) {
                ok = 0;
                break;
            }
            if (len > a->max_frame) {
                a->max_frame = len;
            }
        }
        pos = off + len + (len & 1);
    }
    if (!ok || a->frames == 0) {
        avip_close(a);
        return 0;
    }
    a->data = (unsigned char*)malloc(a->max_frame);
    if (a->data == NULL) {
        avip_close(a);
        return 0;
    }
    a->data_cap = a->max_frame;
    a->cur = 0;
    if (!avip_read(a, 0)) {
        avip_close(a);
        return 0;
    }
    return 1;
}

/* Close the file and free the memory. */
void avip_close(struct ls_avip* a) {
    if (a->file != NULL) {
        CloseHandle(a->file);
        a->file = NULL;
    }
    if (a->index != NULL) {
        free(a->index);
        a->index = NULL;
    }
    if (a->data != NULL) {
        free(a->data);
        a->data = NULL;
    }
    a->frames = 0;
    a->index_cap = 0;
    a->data_cap = 0;
}

/* Read one frame into the frame buffer. */
int avip_read(struct ls_avip* a, int frame) {
    DWORD got;

    if (a->file == NULL || frame < 0 || frame >= a->frames) {
        return 0;
    }
    if (a->index[frame].size > a->data_cap) {
        unsigned char* grown;

        grown = (unsigned char*)malloc(a->index[frame].size);
        if (grown == NULL) {
            return 0;
        }
        free(a->data);
        a->data = grown;
        a->data_cap = a->index[frame].size;
    }
    if (!rd_at(a->file, a->index[frame].off, a->data, a->index[frame].size)) {
        return 0;
    }
    got = a->index[frame].size;
    a->cur = frame;
    return got > 0;
}

/* Decompress and draw the frame into a device context. */
int avip_draw(struct ls_avip* a, HDC hdc, int x, int y, int w, int h) {
    BITMAPINFOHEADER* fmt;

    if (a->data == NULL || !vfw_ready()) {
        return 0;
    }
    fmt = (BITMAPINFOHEADER*)a->fmt;
    if (!g_draw(g_hdd, hdc, x, y, w, h, fmt, a->data, 0, 0, a->width, a->height,
                0)) {
        return 0;
    }
    (void)g_close;
    return 1;
}
