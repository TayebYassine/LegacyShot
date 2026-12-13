/* GIF writer with LZW compression. */
#include <stdlib.h>

#include "bitmap/encode.h"
#include "util/buf.h"

#define LS_GIF_MAX_CODE 4096
#define LS_HASH_SIZE 8192

/* Write a 16-bit little-endian value. */
static int put_u16(struct ls_buf* out, int v) {
    return buf_put_u16le(out, (unsigned int)v);
}

struct ls_lzw {
    int prefix[LS_GIF_MAX_CODE];
    unsigned char suffix[LS_GIF_MAX_CODE];
    int hash[LS_HASH_SIZE];
};

/* Compress the pixels with the GIF LZW method. */
static int gif_lzw(struct ls_buf* out, const unsigned char* idx, int w, int h,
                   int min_code_size) {
    struct ls_lzw* st;
    int clear_code;
    int eoi_code;
    int next_code;
    int code_size;
    unsigned long bitbuf;
    int bitcnt;
    unsigned char block[255];
    int blocklen;
    int i;
    int n;
    int cur;
    int ok;

    st = (struct ls_lzw*)calloc(1, sizeof(struct ls_lzw));
    if (st == NULL) {
        return 0;
    }
    clear_code = 1 << min_code_size;
    eoi_code = clear_code + 1;
    next_code = eoi_code + 1;
    code_size = min_code_size + 1;
    bitbuf = 0;
    bitcnt = 0;
    blocklen = 0;
    ok = buf_put_u8(out, min_code_size);
    if (!ok) {
        free(st);
        return 0;
    }

#define LS_EMIT(code)                                                     \
    do {                                                                  \
        bitbuf |= (unsigned long)(code) << bitcnt;                        \
        bitcnt += code_size;                                              \
        while (bitcnt >= 8) {                                             \
            block[blocklen++] = (unsigned char)bitbuf;                    \
            bitbuf >>= 8;                                                 \
            bitcnt -= 8;                                                  \
            if (blocklen == 255) {                                        \
                if (!buf_put_u8(out, 255) || !buf_put(out, block, 255)) { \
                    ok = 0;                                               \
                }                                                         \
                blocklen = 0;                                             \
            }                                                             \
        }                                                                 \
    } while (0)

    LS_EMIT(clear_code);

    n = w * h;
    cur = idx[0];
    for (i = 1; i < n && ok; ++i) {
        unsigned char c;
        int key;
        int slot;
        int found;

        c = idx[i];
        key = (cur << 8) | (int)c;
        slot = key & (LS_HASH_SIZE - 1);
        found = -1;
        while (st->hash[slot] != 0) {
            int code;

            code = st->hash[slot] - 1;
            if (st->prefix[code] == cur && st->suffix[code] == c) {
                found = code;
                break;
            }
            slot = (slot + 1) & (LS_HASH_SIZE - 1);
        }
        if (found >= 0) {
            cur = found;
            continue;
        }
        LS_EMIT(cur);
        if (next_code < LS_GIF_MAX_CODE) {
            st->prefix[next_code] = cur;
            st->suffix[next_code] = c;
            st->hash[slot] = next_code + 1;
            next_code++;
            if (next_code > (1 << code_size) && code_size < 12) {
                code_size++;
            }
        } else {
            int j;

            LS_EMIT(clear_code);
            for (j = 0; j < LS_HASH_SIZE; ++j) {
                st->hash[j] = 0;
            }
            next_code = eoi_code + 1;
            code_size = min_code_size + 1;
        }
        cur = (int)c;
    }
    if (ok) {
        LS_EMIT(cur);
        LS_EMIT(eoi_code);
    }

    if (ok && bitcnt > 0) {
        block[blocklen++] = (unsigned char)bitbuf;
    }
    if (ok && blocklen > 0) {
        if (!buf_put_u8(out, blocklen) || !buf_put(out, block, blocklen)) {
            ok = 0;
        }
    }
#undef LS_EMIT

    if (ok && !buf_put_u8(out, 0)) {
        ok = 0;
    }
    free(st);
    return ok;
}

/* Encode a GIF in memory. */
int gif_encode(struct ls_buf* out, const unsigned char* idx, int w, int h,
               const unsigned char* pal, int pal_count) {
    int bits;
    int size;
    int i;
    int min_code_size;

    bits = 1;
    while ((1 << bits) < pal_count) {
        bits++;
    }
    if (bits > 8) {
        bits = 8;
    }
    size = 1 << bits;
    min_code_size = bits < 2 ? 2 : bits;

    if (!buf_put(out, "GIF89a", 6) || !put_u16(out, w) || !put_u16(out, h)) {
        return 0;
    }
    if (!buf_put_u8(out, 0x80 | 0x70 | (bits - 1)) || !buf_put_u8(out, 0) ||
        !buf_put_u8(out, 0)) {
        return 0;
    }
    for (i = 0; i < size; ++i) {
        unsigned char zero[3] = {0, 0, 0};
        const unsigned char* c;

        c = i < pal_count ? pal + i * 3 : zero;
        if (!buf_put(out, c, 3)) {
            return 0;
        }
    }
    if (!buf_put_u8(out, 0x2C) || !put_u16(out, 0) || !put_u16(out, 0) ||
        !put_u16(out, w) || !put_u16(out, h) || !buf_put_u8(out, 0)) {
        return 0;
    }
    if (!gif_lzw(out, idx, w, h, min_code_size)) {
        return 0;
    }
    return buf_put_u8(out, 0x3B);
}
