/* Baseline JPEG writer. No C runtime helpers, no math library. */
#include <string.h>

#include "bitmap/encode.h"
#include "util/buf.h"

/* Cosine table: first index is frequency. */
static const float ls_cos[8][8] = {
    {0.35355339f, 0.35355339f, 0.35355339f, 0.35355339f, 0.35355339f,
     0.35355339f, 0.35355339f, 0.35355339f},
    {0.49039264f, 0.41573481f, 0.27778512f, 0.09754516f, -0.09754516f,
     -0.27778512f, -0.41573481f, -0.49039264f},
    {0.46193977f, 0.19134172f, -0.19134172f, -0.46193977f, -0.46193977f,
     -0.19134172f, 0.19134172f, 0.46193977f},
    {0.41573481f, -0.09754516f, -0.49039264f, -0.27778512f, 0.27778512f,
     0.49039264f, 0.09754516f, -0.41573481f},
    {0.35355339f, -0.35355339f, -0.35355339f, 0.35355339f, 0.35355339f,
     -0.35355339f, -0.35355339f, 0.35355339f},
    {0.27778512f, -0.49039264f, 0.09754516f, 0.41573481f, -0.41573481f,
     -0.09754516f, 0.49039264f, -0.27778512f},
    {0.19134172f, -0.46193977f, 0.46193977f, -0.19134172f, -0.19134172f,
     0.46193977f, -0.46193977f, 0.19134172f},
    {0.09754516f, -0.27778512f, 0.41573481f, -0.49039264f, 0.49039264f,
     -0.41573481f, 0.27778512f, -0.09754516f}};

/* Natural order tables. */
static const unsigned char ls_qt_lum[64] = {
    16, 11, 10, 16, 24,  40,  51,  61,  12, 12, 14, 19, 26,  58,  60,  55,
    14, 13, 16, 24, 40,  57,  69,  56,  14, 17, 22, 29, 51,  87,  80,  62,
    18, 22, 37, 56, 68,  109, 103, 77,  24, 35, 55, 64, 81,  104, 113, 92,
    49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99};

static const unsigned char ls_qt_chr[64] = {
    17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99,
    24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99};

static const unsigned char ls_zigzag[64] = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

struct ls_huff {
    unsigned short code[256];
    unsigned char size[256];
};

/* Natural position to zigzag position. */
static int ls_zig_inv(int nat) {
    int i;

    for (i = 0; i < 64; ++i) {
        if (ls_zigzag[i] == nat) {
            return i;
        }
    }
    return 0;
}

/* Standard Huffman tables from the JPEG spec, Annex K. */
static const unsigned char ls_dc_lum_bits[17] = {0, 0, 1, 5, 1, 1, 1, 1, 1,
                                                 1, 0, 0, 0, 0, 0, 0, 0};
static const unsigned char ls_dc_lum_val[12] = {0, 1, 2, 3, 4,  5,
                                                6, 7, 8, 9, 10, 11};
static const unsigned char ls_dc_chr_bits[17] = {0, 0, 3, 1, 1, 1, 1, 1, 1,
                                                 1, 1, 1, 0, 0, 0, 0, 0};
static const unsigned char ls_dc_chr_val[12] = {0, 1, 2, 3, 4,  5,
                                                6, 7, 8, 9, 10, 11};

static const unsigned char ls_ac_lum_bits[17] = {0, 0, 2, 1, 3, 3, 2, 4,   3,
                                                 5, 5, 4, 4, 0, 0, 1, 0x7D};
static const unsigned char ls_ac_lum_val[162] = {
    0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06,
    0x13, 0x51, 0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xA1, 0x08,
    0x23, 0x42, 0xB1, 0xC1, 0x15, 0x52, 0xD1, 0xF0, 0x24, 0x33, 0x62, 0x72,
    0x82, 0x09, 0x0A, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x25, 0x26, 0x27, 0x28,
    0x29, 0x2A, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45,
    0x46, 0x47, 0x48, 0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59,
    0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x73, 0x74, 0x75,
    0x76, 0x77, 0x78, 0x79, 0x7A, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89,
    0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3,
    0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6,
    0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9,
    0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xE1, 0xE2,
    0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF1, 0xF2, 0xF3, 0xF4,
    0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA};

static const unsigned char ls_ac_chr_bits[17] = {0, 0, 2, 1, 2, 4, 4, 3,   4,
                                                 7, 5, 4, 4, 0, 1, 2, 0x77};
static const unsigned char ls_ac_chr_val[162] = {
    0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41,
    0x51, 0x07, 0x61, 0x71, 0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91,
    0xA1, 0xB1, 0xC1, 0x09, 0x23, 0x33, 0x52, 0xF0, 0x15, 0x62, 0x72, 0xD1,
    0x0A, 0x16, 0x24, 0x34, 0xE1, 0x25, 0xF1, 0x17, 0x18, 0x19, 0x1A, 0x26,
    0x27, 0x28, 0x29, 0x2A, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44,
    0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58,
    0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x73, 0x74,
    0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,
    0x88, 0x89, 0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A,
    0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4,
    0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7,
    0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA,
    0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF2, 0xF3, 0xF4,
    0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA};

struct ls_jpeg {
    struct ls_buf* out;
    unsigned long acc;
    int nbits;
    int ok;
    struct ls_huff dc_l;
    struct ls_huff ac_l;
    struct ls_huff dc_c;
    struct ls_huff ac_c;
    unsigned char q_l[64];
    unsigned char q_c[64];
};

/* Build a Huffman table from its code lengths. */
static void build_huff(struct ls_huff* h, const unsigned char* bits,
                       const unsigned char* vals) {
    int len;
    int i;
    int k;
    int code;

    code = 0;
    k = 0;
    for (len = 1; len <= 16; ++len) {
        for (i = 0; i < bits[len]; ++i) {
            h->code[vals[k]] = (unsigned short)code;
            h->size[vals[k]] = (unsigned char)len;
            ++code;
            ++k;
        }
        code <<= 1;
    }
}

/* Write bits into the JPEG byte stream. */
static void put_bits(struct ls_jpeg* j, unsigned int code, int len) {
    int i;

    for (i = len - 1; i >= 0 && j->ok; --i) {
        j->acc = (j->acc << 1) | ((code >> i) & 1);
        j->nbits++;
        if (j->nbits == 8) {
            if (!buf_put_u8(j->out, (int)(j->acc & 0xFF))) {
                j->ok = 0;
                return;
            }
            if ((j->acc & 0xFF) == 0xFF) {
                if (!buf_put_u8(j->out, 0)) {
                    j->ok = 0;
                    return;
                }
            }
            j->acc = 0;
            j->nbits = 0;
        }
    }
}

/* Write the bits that still wait. Stop when the output buffer fails, or
   put_bits() writes nothing and the loop never ends. */
static void flush_bits(struct ls_jpeg* j) {
    while (j->nbits != 0 && j->ok) {
        put_bits(j, 1, 1);
    }
}

/* Return the number of bits needed for a value. */
static int category(int v) {
    int a;
    int c;

    a = v < 0 ? -v : v;
    c = 0;
    while (a != 0) {
        ++c;
        a >>= 1;
    }
    return c;
}

/* Write the value bits of a coefficient. */
static void put_value(struct ls_jpeg* j, int v, int cat) {
    if (cat == 0) {
        return;
    }
    if (v < 0) {
        v += (1 << cat) - 1;
    }
    put_bits(j, (unsigned int)v, cat);
}

/* Transform and encode one 8 by 8 block. */
static void encode_block(struct ls_jpeg* j, const int* zz, int* prev_dc,
                         const struct ls_huff* dc, const struct ls_huff* ac) {
    int diff;
    int cat;
    int k;
    int run;

    diff = zz[0] - *prev_dc;
    *prev_dc = zz[0];
    cat = category(diff);
    if (cat > 11) {
        /* The DC tables stop at 11. A big step at the highest quality must
           not read past them, or the block comes out corrupt. */
        cat = 11;
        diff = diff > 0 ? 2047 : -2047;
    }
    put_bits(j, dc->code[cat], dc->size[cat]);
    put_value(j, diff, cat);

    run = 0;
    for (k = 1; k < 64; ++k) {
        if (zz[k] == 0) {
            run++;
            continue;
        }
        while (run > 15) {
            put_bits(j, ac->code[0xF0], ac->size[0xF0]);
            run -= 16;
        }
        cat = category(zz[k]);
        put_bits(j, ac->code[(run << 4) | cat], ac->size[(run << 4) | cat]);
        put_value(j, zz[k], cat);
        run = 0;
    }
    if (run > 0) {
        put_bits(j, ac->code[0], ac->size[0]);
    }
}

/* Scale a quantization table for the quality. */
static void scale_qt(unsigned char* out, const unsigned char* base,
                     int quality) {
    int i;
    long scale;

    if (quality < 1) {
        quality = 1;
    }
    if (quality > 100) {
        quality = 100;
    }
    if (quality < 50) {
        scale = 5000 / quality;
    } else {
        scale = 200 - quality * 2;
    }
    for (i = 0; i < 64; ++i) {
        long v;

        v = ((long)base[i] * scale + 50) / 100;
        if (v < 1) {
            v = 1;
        }
        if (v > 255) {
            v = 255;
        }
        out[i] = (unsigned char)v;
    }
}

/* Limit a value to 0 to 255. */
static int ls_clamp(int v) {
    if (v < 0) {
        return 0;
    }
    if (v > 255) {
        return 255;
    }
    return v;
}

/* Transform a block and quantize it. */
static void dct_quant(const unsigned char* block, const unsigned char* qt,
                      int* zz) {
    float s[64];
    float t[64];
    float f[64];
    int x;
    int y;
    int u;
    int v;

    for (y = 0; y < 8; ++y) {
        for (x = 0; x < 8; ++x) {
            s[y * 8 + x] = (float)block[y * 8 + x] - 128.0f;
        }
    }
    for (y = 0; y < 8; ++y) {
        for (u = 0; u < 8; ++u) {
            float sum;

            sum = 0.0f;
            for (x = 0; x < 8; ++x) {
                sum += ls_cos[u][x] * s[y * 8 + x];
            }
            t[y * 8 + u] = sum;
        }
    }
    for (v = 0; v < 8; ++v) {
        for (u = 0; u < 8; ++u) {
            float sum;

            sum = 0.0f;
            for (y = 0; y < 8; ++y) {
                sum += ls_cos[v][y] * t[y * 8 + u];
            }
            f[v * 8 + u] = sum;
        }
    }
    for (v = 0; v < 8; ++v) {
        for (u = 0; u < 8; ++u) {
            float q;
            float val;

            q = (float)qt[v * 8 + u];
            val = f[v * 8 + u] / q;
            zz[ls_zig_inv(v * 8 + u)] = (int)(val + (val >= 0 ? 0.5f : -0.5f));
        }
    }
}

/* Write a JPEG marker. */
static void marker(struct ls_buf* out, int m) {
    buf_put_u8(out, 0xFF);
    buf_put_u8(out, m);
}

/* Write the length of a segment. */
static void put_seg_len(struct ls_buf* out, int len) {
    buf_put_u16be(out, (unsigned int)(len + 2));
}

/* Write the quantization table. */
static void write_dqt(struct ls_buf* out, int id, const unsigned char* qt) {
    int i;

    marker(out, 0xDB);
    put_seg_len(out, 65);
    buf_put_u8(out, id);
    for (i = 0; i < 64; ++i) {
        buf_put_u8(out, qt[ls_zigzag[i]]);
    }
}

/* Write the Huffman tables. */
static void write_dht(struct ls_buf* out, int cls, int id,
                      const unsigned char* bits, const unsigned char* vals,
                      int nvals) {
    int i;

    marker(out, 0xC4);
    put_seg_len(out, 1 + 16 + nvals);
    buf_put_u8(out, (cls << 4) | id);
    for (i = 1; i <= 16; ++i) {
        buf_put_u8(out, bits[i]);
    }
    buf_put(out, vals, (unsigned long long)nvals);
}

/* Encode a JPEG in memory. gray may be NULL: the luma then comes from rgb. */
int jpeg_encode(struct ls_buf* out, const unsigned char* rgb,
                const unsigned char* gray, int w, int h, int stride,
                int quality, int use_gray) {
    struct ls_jpeg j;
    unsigned char block[64];
    int zz[64];
    int prev_dc[3];
    int bx;
    int by;
    int x;
    int y;
    int i;
    int ncomp;

    memset(&j, 0, sizeof(j));
    j.out = out;
    j.ok = 1;
    scale_qt(j.q_l, ls_qt_lum, quality);
    scale_qt(j.q_c, ls_qt_chr, quality);
    build_huff(&j.dc_l, ls_dc_lum_bits, ls_dc_lum_val);
    build_huff(&j.ac_l, ls_ac_lum_bits, ls_ac_lum_val);
    build_huff(&j.dc_c, ls_dc_chr_bits, ls_dc_chr_val);
    build_huff(&j.ac_c, ls_ac_chr_bits, ls_ac_chr_val);

    ncomp = use_gray ? 1 : 3;
    /* No pixels to read: fail before the header goes out. */
    if (rgb == NULL && gray == NULL) {
        return 0;
    }
    prev_dc[0] = 0;
    prev_dc[1] = 0;
    prev_dc[2] = 0;

    marker(out, 0xD8);
    marker(out, 0xE0);
    put_seg_len(out, 14);
    buf_put(out, "JFIF", 5);
    buf_put_u8(out, 1);
    buf_put_u8(out, 1);
    buf_put_u8(out, 0);
    buf_put_u16be(out, 1);
    buf_put_u16be(out, 1);
    buf_put_u8(out, 0);
    buf_put_u8(out, 0);

    write_dqt(out, 0, j.q_l);
    if (ncomp == 3) {
        write_dqt(out, 1, j.q_c);
    }

    marker(out, 0xC0);
    put_seg_len(out, 6 + 3 * ncomp);
    buf_put_u8(out, 8);
    buf_put_u16be(out, (unsigned int)h);
    buf_put_u16be(out, (unsigned int)w);
    buf_put_u8(out, ncomp);
    for (i = 0; i < ncomp; ++i) {
        buf_put_u8(out, i + 1);
        buf_put_u8(out, 0x11);
        buf_put_u8(out, i == 0 ? 0 : 1);
    }

    write_dht(out, 0, 0, ls_dc_lum_bits, ls_dc_lum_val, 12);
    write_dht(out, 1, 0, ls_ac_lum_bits, ls_ac_lum_val, 162);
    if (ncomp == 3) {
        write_dht(out, 0, 1, ls_dc_chr_bits, ls_dc_chr_val, 12);
        write_dht(out, 1, 1, ls_ac_chr_bits, ls_ac_chr_val, 162);
    }

    marker(out, 0xDA);
    put_seg_len(out, 4 + 2 * ncomp);
    buf_put_u8(out, ncomp);
    for (i = 0; i < ncomp; ++i) {
        buf_put_u8(out, i + 1);
        buf_put_u8(out, i == 0 ? 0x00 : 0x11);
    }
    buf_put_u8(out, 0);
    buf_put_u8(out, 63);
    buf_put_u8(out, 0);

    for (by = 0; by < h; by += 8) {
        for (bx = 0; bx < w; bx += 8) {
            const unsigned char* p;
            int sy;
            int sx;

            if (ncomp == 1) {
                for (sy = 0; sy < 8; ++sy) {
                    y = by + sy;
                    if (y >= h) {
                        y = h - 1;
                    }
                    for (sx = 0; sx < 8; ++sx) {
                        x = bx + sx;
                        if (x >= w) {
                            x = w - 1;
                        }
                        if (gray != NULL) {
                            block[sy * 8 + sx] = gray[(long)y * w + x];
                        } else {
                            /* Make the luma from the colour rows. */
                            p = rgb + (long)y * stride + (long)x * 3;
                            block[sy * 8 + sx] =
                                (unsigned char)((19595 * (int)p[2] +
                                                 38470 * (int)p[1] +
                                                 7471 * (int)p[0] + 32768) >>
                                                16);
                        }
                    }
                }
                dct_quant(block, j.q_l, zz);
                encode_block(&j, zz, &prev_dc[0], &j.dc_l, &j.ac_l);
            } else {
                int comp;

                for (comp = 0; comp < 3; ++comp) {
                    for (sy = 0; sy < 8; ++sy) {
                        y = by + sy;
                        if (y >= h) {
                            y = h - 1;
                        }
                        for (sx = 0; sx < 8; ++sx) {
                            int r;
                            int g;
                            int b;

                            x = bx + sx;
                            if (x >= w) {
                                x = w - 1;
                            }
                            p = rgb + (long)y * stride + (long)x * 3;
                            b = p[0];
                            g = p[1];
                            r = p[2];
                            if (comp == 0) {
                                block[sy * 8 + sx] =
                                    (unsigned char)((19595 * r + 38470 * g +
                                                     7471 * b + 32768) >>
                                                    16);
                            } else if (comp == 1) {
                                block[sy * 8 + sx] = (unsigned char)ls_clamp(
                                    (8388608 - 11059 * r - 21709 * g +
                                     32768 * b) >>
                                    16);
                            } else {
                                block[sy * 8 + sx] = (unsigned char)ls_clamp(
                                    (8388608 + 32768 * r - 27439 * g -
                                     5329 * b) >>
                                    16);
                            }
                        }
                    }
                    dct_quant(block, comp == 0 ? j.q_l : j.q_c, zz);
                    encode_block(&j, zz, &prev_dc[comp],
                                 comp == 0 ? &j.dc_l : &j.dc_c,
                                 comp == 0 ? &j.ac_l : &j.ac_c);
                }
            }
            if (!j.ok) {
                return 0;
            }
        }
    }

    flush_bits(&j);
    marker(out, 0xD9);
    return j.ok;
}
