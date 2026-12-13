/* PNG reader. It reads plain (not interlaced) pictures. */
#include "bitmap/decode.h"

#include <stdlib.h>
#include <string.h>

#include "bitmap/inflate.h"
#include "util/buf.h"

/* Read a 32-bit big-endian value. */
static unsigned long rd32(const unsigned char* p) {
    return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) |
           ((unsigned long)p[2] << 8) | (unsigned long)p[3];
}

/* Return the number of channels of a PNG color type. */
static int channels_for(int ctype) {
    switch (ctype) {
        case 0:
            return 1;
        case 2:
            return 3;
        case 3:
            return 1;
        case 4:
            return 2;
        case 6:
            return 4;
        default:
            return 0;
    }
}

/* Predict a byte with the PNG Paeth filter. */
static int paeth(int a, int b, int c) {
    int p;
    int pa;
    int pb;
    int pc;

    p = a + b - c;
    pa = p - a;
    pb = p - b;
    pc = p - c;
    if (pa < 0) pa = -pa;
    if (pb < 0) pb = -pb;
    if (pc < 0) pc = -pc;
    if (pa <= pb && pa <= pc) {
        return a;
    }
    if (pb <= pc) {
        return b;
    }
    return c;
}

/* Undo the PNG row filters. */
static void unfilter(unsigned char* raw, int h, unsigned long rowbytes,
                     int bpp) {
    unsigned char* row;
    unsigned char* prev;
    int type;
    int y;
    unsigned long i;

    for (y = 0; y < h; ++y) {
        row = raw + (unsigned long)y * (rowbytes + 1UL);
        type = row[0];
        prev = y > 0 ? row - rowbytes : NULL;
        row += 1;
        for (i = 0; i < rowbytes; ++i) {
            int a;
            int b;
            int c;

            a = i >= (unsigned long)bpp ? row[i - (unsigned long)bpp] : 0;
            b = prev != NULL ? prev[i] : 0;
            c = (prev != NULL && i >= (unsigned long)bpp)
                    ? prev[i - (unsigned long)bpp]
                    : 0;
            switch (type) {
                case 1:
                    row[i] = (unsigned char)(row[i] + a);
                    break;
                case 2:
                    row[i] = (unsigned char)(row[i] + b);
                    break;
                case 3:
                    row[i] = (unsigned char)(row[i] + (a + b) / 2);
                    break;
                case 4:
                    row[i] = (unsigned char)(row[i] + paeth(a, b, c));
                    break;
                default:
                    break;
            }
        }
    }
}

/* One sample, scaled to 0..255. */
static int sample(const unsigned char* row, int index, int depth) {
    unsigned long bitpos;
    int maxv;

    if (depth == 8) {
        return row[index];
    }
    if (depth == 16) {
        return (((int)row[index * 2] << 8) | row[index * 2 + 1]) >> 8;
    }
    bitpos = (unsigned long)index * (unsigned long)depth;
    maxv = (1 << depth) - 1;
    return ((row[bitpos >> 3] >> (8 - depth - (int)(bitpos & 7))) & maxv) *
           255 / maxv;
}

/* One palette index, not scaled. */
static int pal_index(const unsigned char* row, int index, int depth) {
    unsigned long bitpos;

    if (depth == 8) {
        return row[index];
    }
    bitpos = (unsigned long)index * (unsigned long)depth;
    return (row[bitpos >> 3] >> (8 - depth - (int)(bitpos & 7))) &
           ((1 << depth) - 1);
}

/* Decode a PNG file into an image. */
int png_decode(const unsigned char* d, unsigned long len,
               struct ls_image* out) {
    struct ls_buf idat;
    unsigned char* raw;
    unsigned long raw_len;
    unsigned long pos;
    unsigned long rowbytes;
    int w;
    int h;
    int depth;
    int ctype;
    int interlace;
    int ch;
    int bpp;
    int pal_count;
    unsigned char pal[768];
    int have_pal;
    int ok;
    int x;
    int y;

    if (len < 33 || d[0] != 137 || d[1] != 'P' || d[2] != 'N' || d[3] != 'G') {
        return 0;
    }
    buf_init(&idat);
    raw = NULL;
    raw_len = 0;
    w = 0;
    h = 0;
    depth = 0;
    ctype = -1;
    interlace = 0;
    pal_count = 0;
    have_pal = 0;
    ok = 0;

    pos = 8;
    while (pos + 12 <= len) {
        unsigned long clen;
        const char* type;
        const unsigned char* body;

        clen = rd32(d + pos);
        type = (const char*)(d + pos + 4);
        body = d + pos + 8;
        if (clen > len || pos + 12 + clen > len) {
            break;
        }
        if (memcmp(type, "IHDR", 4) == 0 && clen >= 13) {
            w = (int)rd32(body);
            h = (int)rd32(body + 4);
            depth = body[8];
            ctype = body[9];
            interlace = body[12];
            if (w <= 0 || h <= 0 || w > 20000 || h > 20000) {
                break;
            }
            if (body[10] != 0 || body[11] != 0) {
                break;
            }
        } else if (memcmp(type, "PLTE", 4) == 0 && clen >= 3) {
            pal_count = (int)(clen / 3);
            if (pal_count > 256) {
                pal_count = 256;
            }
            memcpy(pal, body, (unsigned long)pal_count * 3);
            have_pal = 1;
        } else if (memcmp(type, "IDAT", 4) == 0) {
            if (!buf_put(&idat, body, clen)) {
                break;
            }
        } else if (memcmp(type, "IEND", 4) == 0) {
            break;
        }
        pos += 12 + clen;
    }

    ch = channels_for(ctype);
    if (ch == 0 || interlace != 0 || idat.len == 0) {
        buf_free(&idat);
        return 0;
    }
    if (ctype == 3 && !have_pal) {
        buf_free(&idat);
        return 0;
    }
    if (depth != 1 && depth != 2 && depth != 4 && depth != 8 && depth != 16) {
        buf_free(&idat);
        return 0;
    }
    if (ctype != 0 && ctype != 3 && depth < 8) {
        buf_free(&idat);
        return 0;
    }
    /* A palette has 8 bits at most, so the index shift below is in range. */
    if (ctype == 3 && depth > 8) {
        buf_free(&idat);
        return 0;
    }

    rowbytes =
        ((unsigned long)w * (unsigned long)ch * (unsigned long)depth + 7UL) /
        8UL;
    if (!ls_inflate(idat.data, (unsigned long)idat.len, &raw, &raw_len)) {
        buf_free(&idat);
        return 0;
    }
    buf_free(&idat);
    if (raw_len < (unsigned long)h * (rowbytes + 1UL)) {
        free(raw);
        return 0;
    }
    bpp = (ch * depth + 7) / 8;
    if (bpp < 1) {
        bpp = 1;
    }
    unfilter(raw, h, rowbytes, bpp);

    ok = image_create(out, w, h);
    if (!ok) {
        free(raw);
        return 0;
    }
    for (y = 0; y < h; ++y) {
        const unsigned char* row;
        unsigned char* dst;

        row = raw + (unsigned long)y * (rowbytes + 1UL) + 1;
        dst = (unsigned char*)out->bits + (unsigned long)y * out->stride;
        for (x = 0; x < w; ++x) {
            int r;
            int g;
            int b;

            if (ctype == 3) {
                int i;

                i = pal_index(row, x, depth);
                if (i >= pal_count) {
                    i = 0;
                }
                r = pal[i * 3];
                g = pal[i * 3 + 1];
                b = pal[i * 3 + 2];
            } else if (ctype == 0 || ctype == 4) {
                r = sample(row, x * ch, depth);
                g = r;
                b = r;
            } else {
                r = sample(row, x * ch, depth);
                g = sample(row, x * ch + 1, depth);
                b = sample(row, x * ch + 2, depth);
            }
            dst[x * 3] = (unsigned char)b;
            dst[x * 3 + 1] = (unsigned char)g;
            dst[x * 3 + 2] = (unsigned char)r;
        }
    }
    free(raw);
    return 1;
}
