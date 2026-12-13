/* AVI 1.0 writer. One video stream, an index, and a size limit. */
#include "media/avi.h"

#include <stdlib.h>
#include <string.h>

#include <windows.h>

#define LS_AVI_HEAD 56
#define LS_AVI_ENTRY 16
#define LS_AVI_HASINDEX 0x10
#define LS_AVI_KEYFRAME 0x10
#define LS_AVI_INDEX_START 4096

/* Write a 32-bit value in little-endian order. */
static void put32(unsigned char* p, DWORD v) {
    p[0] = (unsigned char)(v & 0xFF);
    p[1] = (unsigned char)((v >> 8) & 0xFF);
    p[2] = (unsigned char)((v >> 16) & 0xFF);
    p[3] = (unsigned char)((v >> 24) & 0xFF);
}

/* Write a 16-bit value in little-endian order. */
static void put16(unsigned char* p, unsigned int v) {
    p[0] = (unsigned char)(v & 0xFF);
    p[1] = (unsigned char)((v >> 8) & 0xFF);
}

/* Write bytes to the file. Mark the file as failed on error. */
static int wr(struct ls_avi* a, const void* data, DWORD len) {
    DWORD done;

    if (a->failed) {
        return 0;
    }
    done = 0;
    if (!WriteFile(a->file, data, len, &done, NULL) || done != len) {
        a->failed = 1;
        return 0;
    }
    return 1;
}

/* Write a four character chunk tag. */
static int wr_tag(struct ls_avi* a, const char* tag) {
    return wr(a, tag, 4);
}

/* Write a 32-bit value. */
static int wr_u32(struct ls_avi* a, DWORD value) {
    unsigned char b[4];

    put32(b, value);
    return wr(a, b, 4);
}

/* Return the current file position. */
static DWORD here(struct ls_avi* a) {
    return (DWORD)SetFilePointer(a->file, 0, NULL, FILE_CURRENT);
}

/* Write a 32-bit value at an earlier position. */
static int patch_u32(struct ls_avi* a, DWORD pos, DWORD value) {
    unsigned char b[4];
    DWORD back;

    if (a->failed) {
        return 0;
    }
    back = here(a);
    put32(b, value);
    if (SetFilePointer(a->file, (LONG)pos, NULL, FILE_BEGIN) ==
        INVALID_SET_FILE_POINTER) {
        a->failed = 1;
        return 0;
    }
    if (!wr(a, b, 4)) {
        return 0;
    }
    SetFilePointer(a->file, (LONG)back, NULL, FILE_BEGIN);
    return 1;
}

/* Write bytes at an earlier position. */
static int write_at(struct ls_avi* a, DWORD pos, const void* data, DWORD len) {
    DWORD back;

    if (a->failed) {
        return 0;
    }
    back = here(a);
    if (SetFilePointer(a->file, (LONG)pos, NULL, FILE_BEGIN) ==
        INVALID_SET_FILE_POINTER) {
        a->failed = 1;
        return 0;
    }
    if (!wr(a, data, len)) {
        return 0;
    }
    SetFilePointer(a->file, (LONG)back, NULL, FILE_BEGIN);
    return 1;
}

/* Add one entry to the index. */
static int index_add(struct ls_avi* a, const char* tag, DWORD offset, DWORD len,
                     int keyframe) {
    unsigned char* grown;
    unsigned char* p;
    DWORD need;
    DWORD cap;

    need = a->index_len + LS_AVI_ENTRY;
    if (need > a->index_cap) {
        cap = a->index_cap == 0 ? LS_AVI_INDEX_START : a->index_cap;
        while (cap < need) {
            cap *= 2;
        }
        grown = (unsigned char*)malloc(cap);
        if (grown == NULL) {
            return 0;
        }
        if (a->index != NULL) {
            memcpy(grown, a->index, a->index_len);
            free(a->index);
        }
        a->index = grown;
        a->index_cap = cap;
    }
    p = a->index + a->index_len;
    memcpy(p, tag, 4);
    put32(p + 4, keyframe ? LS_AVI_KEYFRAME : 0);
    put32(p + 8, offset);
    put32(p + 12, len);
    a->index_len = need;
    return 1;
}

/* Create a file and write its headers. */
int avi_open(struct ls_avi* a, const char* path, int w, int h, int fps,
             DWORD fourcc, const BITMAPINFOHEADER* fmt, const void* pal,
             int pal_bytes, DWORD split_bytes, const WAVEFORMATEX* wf) {
    unsigned char head[LS_AVI_HEAD];
    unsigned char* strf;
    int strf_len;

    memset(a, 0, sizeof(*a));
    a->width = w;
    a->height = h;
    a->fps = fps;
    a->fourcc = fourcc;
    a->split_bytes = split_bytes;
    if (wf != NULL) {
        a->has_audio = 1;
        a->wfx = *wf;
    }

    a->file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                          FILE_ATTRIBUTE_NORMAL, NULL);
    if (a->file == INVALID_HANDLE_VALUE) {
        a->file = NULL;
        goto fail;
    }

    if (!wr_tag(a, "RIFF") || !wr_u32(a, 0) || !wr_tag(a, "AVI ")) {
        goto fail;
    }
    a->riff_pos = here(a) - 8;

    if (!wr_tag(a, "LIST") || !wr_u32(a, 0) || !wr_tag(a, "hdrl")) {
        goto fail;
    }
    a->hdrl_pos = here(a) - 8;

    memset(head, 0, sizeof(head));
    put32(head + 0, (DWORD)(1000000L / (fps > 0 ? fps : 10)));
    put32(head + 24, wf != NULL ? 2 : 1);
    put32(head + 32, (DWORD)w);
    put32(head + 36, (DWORD)h);
    if (!wr_tag(a, "avih") || !wr_u32(a, LS_AVI_HEAD)) {
        goto fail;
    }
    a->avih_pos = here(a);
    if (!wr(a, head, LS_AVI_HEAD)) {
        goto fail;
    }

    if (!wr_tag(a, "LIST") || !wr_u32(a, 0) || !wr_tag(a, "strl")) {
        goto fail;
    }
    a->strl_pos = here(a) - 8;

    memset(head, 0, sizeof(head));
    memcpy(head, "vids", 4);
    put32(head + 4, fourcc);
    put16(head + 12, 0);
    put16(head + 14, 0);
    put32(head + 20, 1);
    put32(head + 24, (DWORD)fps);
    put32(head + 40, 0xFFFFFFFFUL);
    put16(head + 48, 0);
    put16(head + 50, 0);
    put16(head + 52, (unsigned int)(w & 0xFFFF));
    put16(head + 54, (unsigned int)(h & 0xFFFF));
    if (!wr_tag(a, "strh") || !wr_u32(a, LS_AVI_HEAD)) {
        goto fail;
    }
    a->strh_pos = here(a);
    if (!wr(a, head, LS_AVI_HEAD)) {
        goto fail;
    }

    strf_len = (int)sizeof(BITMAPINFOHEADER) + pal_bytes;
    strf = (unsigned char*)malloc((unsigned long long)strf_len);
    if (strf == NULL) {
        goto fail;
    }
    memcpy(strf, fmt, sizeof(BITMAPINFOHEADER));
    if (pal_bytes > 0 && pal != NULL) {
        memcpy(strf + sizeof(BITMAPINFOHEADER), pal, pal_bytes);
    }
    if (!wr_tag(a, "strf") || !wr_u32(a, (DWORD)strf_len) ||
        !wr(a, strf, (DWORD)strf_len)) {
        free(strf);
        goto fail;
    }
    free(strf);

    /* Second stream: the sound. */
    if (wf != NULL) {
        if (!wr_tag(a, "LIST") || !wr_u32(a, 0) || !wr_tag(a, "strl")) {
            goto fail;
        }
        a->astrl_pos = here(a) - 8;

        memset(head, 0, sizeof(head));
        memcpy(head, "auds", 4);
        put16(head + 12, 0);
        put16(head + 14, 0);
        put32(head + 20, (DWORD)wf->nBlockAlign);
        put32(head + 24, (DWORD)wf->nAvgBytesPerSec);
        put32(head + 40, 0xFFFFFFFFUL);
        put32(head + 44, (DWORD)wf->nBlockAlign);
        if (!wr_tag(a, "strh") || !wr_u32(a, LS_AVI_HEAD)) {
            goto fail;
        }
        a->astrh_pos = here(a);
        if (!wr(a, head, LS_AVI_HEAD)) {
            goto fail;
        }
        if (!wr_tag(a, "strf") || !wr_u32(a, 18) || !wr(a, wf, 18)) {
            goto fail;
        }
    }

    if (!wr_tag(a, "LIST") || !wr_u32(a, 0) || !wr_tag(a, "movi")) {
        goto fail;
    }
    a->movi_pos = here(a) - 8;
    a->movi_start = a->movi_pos + 4;
    return 1;

fail:
    if (a->index != NULL) {
        free(a->index);
        a->index = NULL;
        a->index_len = 0;
        a->index_cap = 0;
    }
    if (a->file != NULL) {
        CloseHandle(a->file);
        a->file = NULL;
    }
    return 0;
}

/* Write one video frame. Return 1 when the file must be split. */
int avi_frame(struct ls_avi* a, const void* data, DWORD len, int keyframe) {
    const char* tag;
    DWORD pad;
    DWORD pos;
    unsigned char zero;

    if (a->failed) {
        return -1;
    }
    tag = a->compressed ? "00dc" : "00db";
    pad = len & 1;
    pos = here(a);
    if (a->split_bytes > 0 && a->frames > 0 &&
        pos + 8 + len + pad + 16384UL > a->split_bytes) {
        return 1;
    }
    if (!wr_tag(a, tag) || !wr_u32(a, len) || !wr(a, data, len)) {
        return -1;
    }
    if (pad != 0) {
        zero = 0;
        if (!wr(a, &zero, 1)) {
            return -1;
        }
    }
    if (!index_add(a, tag, pos - a->movi_start, len, keyframe)) {
        a->failed = 1;
        return -1;
    }
    a->movi_bytes += 8 + len + pad;
    a->data_bytes += len;
    if (len > a->max_chunk) {
        a->max_chunk = len;
    }
    ++a->frames;
    return 0;
}

/* Write one sound chunk. */
int avi_audio(struct ls_avi* a, const void* data, DWORD len) {
    DWORD pad;
    DWORD pos;
    unsigned char zero;

    if (a->failed) {
        return -1;
    }
    if (!a->has_audio || data == NULL || len == 0) {
        return 0;
    }
    pad = len & 1;
    pos = here(a);
    if (!wr_tag(a, "01wb") || !wr_u32(a, len) || !wr(a, data, len)) {
        return -1;
    }
    if (pad != 0) {
        zero = 0;
        if (!wr(a, &zero, 1)) {
            return -1;
        }
    }
    if (!index_add(a, "01wb", pos - a->movi_start, len, 0)) {
        a->failed = 1;
        return -1;
    }
    a->movi_bytes += 8 + len + pad;
    a->audio_bytes += len;
    if (len > a->max_audio_chunk) {
        a->max_audio_chunk = len;
    }
    return 0;
}

/* Write the index and the final sizes. */
int avi_close(struct ls_avi* a) {
    unsigned char head[LS_AVI_HEAD];
    DWORD end;
    DWORD rate;
    int ok;

    if (a->file == NULL) {
        return 0;
    }
    ok = !a->failed;

    if ((a->movi_bytes & 1) != 0) {
        unsigned char zero;

        zero = 0;
        if (!wr(a, &zero, 1)) {
            ok = 0;
        }
        ++a->movi_bytes;
    }

    memset(head, 0, sizeof(head));
    put32(head + 0, (DWORD)(1000000L / (a->fps > 0 ? a->fps : 10)));
    if (a->frames > 0) {
        rate = (a->data_bytes / (DWORD)a->frames) *
               (DWORD)(a->fps > 0 ? a->fps : 10);
        put32(head + 4, rate);
    }
    put32(head + 12, LS_AVI_HASINDEX);
    put32(head + 16, (DWORD)a->frames);
    put32(head + 24, a->has_audio ? 2 : 1);
    put32(head + 28, a->max_audio_chunk > a->max_chunk ? a->max_audio_chunk
                                                       : a->max_chunk);
    put32(head + 32, (DWORD)a->width);
    put32(head + 36, (DWORD)a->height);
    if (!write_at(a, a->avih_pos, head, LS_AVI_HEAD)) {
        ok = 0;
    }

    memset(head, 0, sizeof(head));
    memcpy(head, "vids", 4);
    put32(head + 4, a->fourcc);
    put32(head + 20, 1);
    put32(head + 24, (DWORD)(a->fps > 0 ? a->fps : 10));
    put32(head + 32, (DWORD)a->frames);
    put32(head + 36, a->max_chunk);
    put32(head + 40, 0xFFFFFFFFUL);
    put16(head + 52, (unsigned int)(a->width & 0xFFFF));
    put16(head + 54, (unsigned int)(a->height & 0xFFFF));
    if (!write_at(a, a->strh_pos, head, LS_AVI_HEAD)) {
        ok = 0;
    }

    if (a->has_audio) {
        memset(head, 0, sizeof(head));
        memcpy(head, "auds", 4);
        put32(head + 20, (DWORD)a->wfx.nBlockAlign);
        put32(head + 24, (DWORD)a->wfx.nAvgBytesPerSec);
        put32(head + 32, a->audio_bytes / (DWORD)a->wfx.nBlockAlign);
        put32(head + 36, a->max_audio_chunk);
        put32(head + 40, 0xFFFFFFFFUL);
        put32(head + 44, (DWORD)a->wfx.nBlockAlign);
        if (!write_at(a, a->astrh_pos, head, LS_AVI_HEAD)) {
            ok = 0;
        }
        if (!patch_u32(a, a->astrl_pos, a->movi_pos - a->astrl_pos - 8)) {
            ok = 0;
        }
    }

    if (!patch_u32(a, a->movi_pos, 4 + a->movi_bytes)) {
        ok = 0;
    }
    end = here(a);
    if (!patch_u32(a, a->hdrl_pos, a->movi_pos - a->hdrl_pos - 8)) {
        ok = 0;
    }
    if (!patch_u32(a, a->strl_pos, a->movi_pos - a->strl_pos - 8)) {
        ok = 0;
    }

    if (ok && a->index_len > 0) {
        if (!wr_tag(a, "idx1") || !wr_u32(a, a->index_len) ||
            !wr(a, a->index, a->index_len)) {
            ok = 0;
        }
    }
    end = here(a);
    if (!patch_u32(a, a->riff_pos, end - 8)) {
        ok = 0;
    }

    CloseHandle(a->file);
    a->file = NULL;
    if (a->index != NULL) {
        free(a->index);
        a->index = NULL;
    }
    return ok;
}
