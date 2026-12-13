/* BMP writer. Supports 1, 4, 8 and 24 bits per pixel. */
#include <stdlib.h>
#include <string.h>

#include "bitmap/encode.h"
#include "util/buf.h"

/* Write a 32-bit little-endian value. */
static void put_u32le(struct ls_buf* out, unsigned long v) {
    unsigned char t[4];

    t[0] = (unsigned char)v;
    t[1] = (unsigned char)(v >> 8);
    t[2] = (unsigned char)(v >> 16);
    t[3] = (unsigned char)(v >> 24);
    buf_put(out, t, 4);
}

/* Write a 16-bit little-endian value. */
static void put_u16le(struct ls_buf* out, unsigned int v) {
    unsigned char t[2];

    t[0] = (unsigned char)v;
    t[1] = (unsigned char)(v >> 8);
    buf_put(out, t, 2);
}

/* Write the BMP file and info headers. */
static int put_header(struct ls_buf* out, int w, int h, int depth,
                      int pal_count, unsigned long image_size) {
    unsigned long offset;

    offset = 14 + 40;
    if (pal_count > 0) {
        offset += (unsigned long)pal_count * 4;
    }
    if (!buf_put(out, "BM", 2)) {
        return 0;
    }
    put_u32le(out, offset + image_size);
    put_u32le(out, 0);
    put_u32le(out, offset);
    put_u32le(out, 40);
    put_u32le(out, (unsigned long)w);
    put_u32le(out, (unsigned long)(-h));
    put_u16le(out, 1);
    put_u16le(out, (unsigned int)depth);
    put_u32le(out, 0);
    put_u32le(out, image_size);
    put_u32le(out, 2835);
    put_u32le(out, 2835);
    put_u32le(out, (unsigned long)pal_count);
    put_u32le(out, 0);
    return 1;
}

/* Write a 1, 4 or 8 bit BMP with a palette. */
static int write_packed(struct ls_buf* out, const unsigned char* idx, int w,
                        int h, int depth) {
    int stride;
    int y;
    int x;
    int ok;
    unsigned char* row;

    stride = ((w * depth + 31) / 32) * 4;
    row = (unsigned char*)malloc((unsigned long long)stride);
    if (row == NULL) {
        return 0;
    }
    ok = 1;
    for (y = 0; y < h && ok; ++y) {
        const unsigned char* src;

        memset(row, 0, (size_t)stride);
        src = idx + (long)y * w;
        if (depth == 8) {
            for (x = 0; x < w; ++x) {
                row[x] = src[x];
            }
        } else if (depth == 4) {
            for (x = 0; x < w; ++x) {
                if (x & 1) {
                    row[x >> 1] |= (unsigned char)(src[x] & 0x0F);
                } else {
                    row[x >> 1] |= (unsigned char)((src[x] & 0x0F) << 4);
                }
            }
        } else {
            for (x = 0; x < w; ++x) {
                if (src[x] != 0) {
                    row[x >> 3] |= (unsigned char)(0x80 >> (x & 7));
                }
            }
        }
        if (!buf_put(out, row, (unsigned long long)stride)) {
            ok = 0;
        }
    }
    free(row);
    return ok;
}

/* Encode a BMP in memory. */
int bmp_encode(struct ls_buf* out, const struct ls_image* img, int depth,
               const unsigned char* idx, const unsigned char* pal,
               int pal_count) {
    int i;
    int pal_entries;
    unsigned long image_size;

    if (depth == 24) {
        image_size = (unsigned long)img->stride * (unsigned long)img->height;
        if (!put_header(out, img->width, img->height, 24, 0, image_size)) {
            return 0;
        }
        return buf_put(out, img->bits, image_size);
    }

    if (depth != 1 && depth != 4 && depth != 8) {
        return 0;
    }
    pal_entries = 1 << depth;
    if (pal_count > pal_entries) {
        pal_count = pal_entries;
    }
    image_size =
        (unsigned long)(((img->width * depth + 31) / 32) * 4) * img->height;
    if (!put_header(out, img->width, img->height, depth, pal_entries,
                    image_size)) {
        return 0;
    }
    for (i = 0; i < pal_entries; ++i) {
        unsigned char entry[4];
        const unsigned char* c;

        entry[0] = 0;
        entry[1] = 0;
        entry[2] = 0;
        entry[3] = 0;
        if (pal != NULL && i < pal_count) {
            c = pal + i * 3;
            entry[0] = c[2];
            entry[1] = c[1];
            entry[2] = c[0];
        }
        if (!buf_put(out, entry, 4)) {
            return 0;
        }
    }
    return write_packed(out, idx, img->width, img->height, depth);
}
