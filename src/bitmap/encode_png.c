/* PNG writer. Uses the vendored zlib for compression. */
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#include "bitmap/encode.h"
#include "util/buf.h"

/* Write one PNG chunk with its CRC. */
static int put_chunk(struct ls_buf* out, const char* type,
                     const unsigned char* data, unsigned long len) {
    unsigned long crc;
    unsigned char t[4];

    if (!buf_put_u32be(out, len)) {
        return 0;
    }
    if (!buf_put(out, type, 4)) {
        return 0;
    }
    if (len > 0 && !buf_put(out, data, len)) {
        return 0;
    }
    crc = crc32(0L, Z_NULL, 0);
    crc = crc32(crc, (const unsigned char*)type, 4);
    if (len > 0) {
        crc = crc32(crc, data, len);
    }
    t[0] = (unsigned char)(crc >> 24);
    t[1] = (unsigned char)(crc >> 16);
    t[2] = (unsigned char)(crc >> 8);
    t[3] = (unsigned char)crc;
    return buf_put(out, t, 4);
}

/* Compress the filtered rows with zlib. */
static int deflate_rows(const unsigned char* raw, unsigned long long raw_len,
                        int level, struct ls_buf* out) {
    z_stream zs;
    unsigned char chunk[16384];
    int rc;
    int ok;

    memset(&zs, 0, sizeof(zs));
    rc = deflateInit2_(&zs, level, Z_DEFLATED, 15, 8, Z_DEFAULT_STRATEGY,
                       ZLIB_VERSION, (int)sizeof(z_stream));
    if (rc != Z_OK) {
        return 0;
    }
    zs.next_in = (Bytef*)raw;
    zs.avail_in = (uInt)raw_len;
    ok = 1;
    do {
        zs.next_out = chunk;
        zs.avail_out = sizeof(chunk);
        rc = deflate(&zs, Z_FINISH);
        if (rc != Z_OK && rc != Z_STREAM_END && rc != Z_BUF_ERROR) {
            ok = 0;
            break;
        }
        if (!buf_put(out, chunk, sizeof(chunk) - zs.avail_out)) {
            ok = 0;
            break;
        }
    } while (rc != Z_STREAM_END);
    deflateEnd(&zs);
    return ok;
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

/* Score one filter type for a row. */
static long filter_score(const unsigned char* row, int len) {
    long score;
    int i;

    score = 0;
    for (i = 0; i < len; ++i) {
        int v;

        v = (signed char)row[i];
        score += v < 0 ? -v : v;
    }
    return score;
}

/* Write one row with the best of the four common filters. */
static void filter_row(const unsigned char* row, const unsigned char* prev,
                       int len, int bpp, unsigned char* out) {
    unsigned char* best;
    unsigned char* work;
    long best_score;
    int type;
    int i;

    best = out + 1;
    work = (unsigned char*)malloc((unsigned long long)len);
    if (work == NULL) {
        out[0] = 0;
        memcpy(out + 1, row, (unsigned long long)len);
        return;
    }
    out[0] = 0;
    memcpy(best, row, (unsigned long long)len);
    best_score = filter_score(best, len);
    for (type = 1; type <= 4; ++type) {
        for (i = 0; i < len; ++i) {
            int a;
            int b;
            int c;
            int v;

            a = i >= bpp ? row[i - bpp] : 0;
            b = prev != NULL ? prev[i] : 0;
            c = (i >= bpp && prev != NULL) ? prev[i - bpp] : 0;
            switch (type) {
                case 1:
                    v = a;
                    break;
                case 2:
                    v = b;
                    break;
                case 3:
                    v = (a + b) / 2;
                    break;
                default:
                    v = paeth(a, b, c);
                    break;
            }
            work[i] = (unsigned char)(row[i] - v);
        }
        if (filter_score(work, len) < best_score) {
            best_score = filter_score(work, len);
            out[0] = (unsigned char)type;
            memcpy(best, work, (unsigned long long)len);
        }
    }
    free(work);
}

/* Write a true color PNG. */
static int write_png(struct ls_buf* out, int w, int h, int color_type,
                     const unsigned char* pal, int pal_count, int level,
                     const unsigned char* raw, unsigned long long raw_len) {
    unsigned char ihdr[13];
    static const unsigned char sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    struct ls_buf comp;

    buf_init(&comp);
    if (!deflate_rows(raw, raw_len, level, &comp)) {
        buf_free(&comp);
        return 0;
    }
    ihdr[0] = (unsigned char)(w >> 24);
    ihdr[1] = (unsigned char)(w >> 16);
    ihdr[2] = (unsigned char)(w >> 8);
    ihdr[3] = (unsigned char)w;
    ihdr[4] = (unsigned char)(h >> 24);
    ihdr[5] = (unsigned char)(h >> 16);
    ihdr[6] = (unsigned char)(h >> 8);
    ihdr[7] = (unsigned char)h;
    ihdr[8] = 8;
    ihdr[9] = (unsigned char)color_type;
    ihdr[10] = 0;
    ihdr[11] = 0;
    ihdr[12] = 0;

    if (!buf_put(out, sig, 8) || !put_chunk(out, "IHDR", ihdr, 13)) {
        buf_free(&comp);
        return 0;
    }
    if (color_type == 3) {
        if (!put_chunk(out, "PLTE", pal, (unsigned long)pal_count * 3)) {
            buf_free(&comp);
            return 0;
        }
    }
    if (!put_chunk(out, "IDAT", comp.data, comp.len)) {
        buf_free(&comp);
        return 0;
    }
    buf_free(&comp);
    return put_chunk(out, "IEND", NULL, 0);
}

/* Encode a 24-bit image as PNG. */
int png_encode(struct ls_buf* out, const unsigned char* rgb, int w, int h,
               int stride, int level) {
    unsigned char* raw;
    unsigned char* row;
    unsigned char* prev_row;
    int row_len;
    unsigned long long raw_len;
    int y;
    int x;
    int ok;

    if (level < 0) {
        level = 0;
    }
    if (level > 9) {
        level = 9;
    }
    row_len = w * 3;
    raw_len = (unsigned long long)h * (1ULL + (unsigned long long)row_len);
    raw = (unsigned char*)malloc((unsigned long long)raw_len);
    row = (unsigned char*)malloc((unsigned long long)row_len);
    prev_row = (unsigned char*)malloc((unsigned long long)row_len);
    if (raw == NULL || row == NULL || prev_row == NULL) {
        free(raw);
        free(row);
        free(prev_row);
        return 0;
    }
    for (y = 0; y < h; ++y) {
        const unsigned char* src;

        src = rgb + (unsigned long long)y * stride;
        /* Source is BGR, PNG wants RGB. */
        for (x = 0; x < w; ++x) {
            row[x * 3] = src[x * 3 + 2];
            row[x * 3 + 1] = src[x * 3 + 1];
            row[x * 3 + 2] = src[x * 3];
        }
        filter_row(row, y > 0 ? prev_row : NULL, row_len, 3,
                   raw + y * (1 + row_len));
        memcpy(prev_row, row, (unsigned long long)row_len);
    }
    ok = write_png(out, w, h, 2, NULL, 0, level, raw, raw_len);
    free(raw);
    free(row);
    free(prev_row);
    return ok;
}

/* Encode a palette image as PNG. */
int png_encode_pal(struct ls_buf* out, const unsigned char* idx, int w, int h,
                   const unsigned char* pal, int pal_count, int level) {
    unsigned char* raw;
    unsigned long long raw_len;
    int y;
    int ok;

    if (level < 0) {
        level = 0;
    }
    if (level > 9) {
        level = 9;
    }
    raw_len = (unsigned long long)h * (1ULL + (unsigned long long)w);
    raw = (unsigned char*)malloc((unsigned long long)raw_len);
    if (raw == NULL) {
        return 0;
    }
    for (y = 0; y < h; ++y) {
        filter_row(idx + (unsigned long long)y * w,
                   y > 0 ? idx + (unsigned long long)(y - 1) * w : NULL, w, 1,
                   raw + y * (1 + w));
    }
    ok = write_png(out, w, h, 3, pal, pal_count, level, raw, raw_len);
    free(raw);
    return ok;
}
