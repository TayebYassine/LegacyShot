/* Baseline JPEG reader. No progressive files. */
#include "bitmap/decode.h"

#include <stdlib.h>
#include <string.h>

#define LS_JPEG_MAXCOMPS 4

/* 0.5 * c(u) * cos((2x + 1) * u * pi / 16). Two passes give the 2D IDCT. */
static const double jcos[8][8] = {
    {0.3535533906, 0.3535533906, 0.3535533906, 0.3535533906, 0.3535533906,
     0.3535533906, 0.3535533906, 0.3535533906},
    {0.4903926402, 0.4157348062, 0.2777851165, 0.0975451610, -0.0975451610,
     -0.2777851165, -0.4157348062, -0.4903926402},
    {0.4619397663, 0.1913417162, -0.1913417162, -0.4619397663, -0.4619397663,
     -0.1913417162, 0.1913417162, 0.4619397663},
    {0.4157348062, -0.0975451610, -0.4903926402, -0.2777851165, 0.2777851165,
     0.4903926402, 0.0975451610, -0.4157348062},
    {0.3535533906, -0.3535533906, -0.3535533906, 0.3535533906, 0.3535533906,
     -0.3535533906, -0.3535533906, 0.3535533906},
    {0.2777851165, -0.4903926402, 0.0975451610, 0.4157348062, -0.4157348062,
     -0.0975451610, 0.4903926402, -0.2777851165},
    {0.1913417162, -0.4619397663, 0.4619397663, -0.1913417162, -0.1913417162,
     0.4619397663, -0.4619397663, 0.1913417162},
    {0.0975451610, -0.2777851165, 0.4157348062, -0.4903926402, 0.4903926402,
     -0.4157348062, 0.2777851165, -0.0975451610}};

static const int jzigzag[64] = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

struct jpeg_huff {
    int mincode[17];
    int maxcode[18];
    int valptr[17];
    unsigned char vals[256];
    int nvals;
};

struct jpeg_comp {
    int id;
    int hs;
    int vs;
    int tq;
    int td;
    int ta;
    int dc;
    int pw;
    int ph;
};

struct jpeg_reader {
    const unsigned char* d;
    unsigned long len;
    unsigned long pos;
    unsigned long bits;
    int nbits;
    int err;
    int width;
    int height;
    int ncomp;
    int hmax;
    int vmax;
    int restart;
    int qt[4][64];
    int qt_ok[4];
    int dc_ok[4];
    int ac_ok[4];
    struct jpeg_huff dc[4];
    struct jpeg_huff ac[4];
    struct jpeg_comp comp[LS_JPEG_MAXCOMPS];
};

/* Read a 16-bit big-endian value. */
static unsigned int rd16(const unsigned char* p) {
    return ((unsigned int)p[0] << 8) | (unsigned int)p[1];
}

/* Read one bit from the compressed stream. */
static int jget_bit(struct jpeg_reader* f) {
    if (f->nbits == 0) {
        if (f->pos >= f->len) {
            f->err = 1;
            return 0;
        }
        f->bits = f->d[f->pos++];
        if (f->bits == 0xFF) {
            while (f->pos < f->len && f->d[f->pos] == 0xFF) {
                ++f->pos;
            }
            if (f->pos >= f->len) {
                f->err = 1;
                return 0;
            }
            if (f->d[f->pos] != 0x00) {
                f->err = 1;
                return 0;
            }
            ++f->pos;
        }
        f->nbits = 8;
    }
    --f->nbits;
    return (int)((f->bits >> f->nbits) & 1UL);
}

/* Read n bits from the compressed stream. */
static int jget_bits(struct jpeg_reader* f, int n) {
    int v;

    v = 0;
    while (n-- > 0) {
        v = (v << 1) | jget_bit(f);
        if (f->err) {
            return 0;
        }
    }
    return v;
}

/* Decode one Huffman code. */
static int jhuff(struct jpeg_reader* f, const struct jpeg_huff* h) {
    int code;
    int len;

    code = 0;
    for (len = 1; len <= 16; ++len) {
        code = (code << 1) | jget_bit(f);
        if (f->err) {
            return 0;
        }
        if (code <= h->maxcode[len]) {
            return h->vals[h->valptr[len] + code - h->mincode[len]];
        }
    }
    f->err = 1;
    return 0;
}

/* Sign-extend a value of n bits. */
static int jextend(int v, int t) {
    if (v < (1 << (t - 1))) {
        v -= (1 << t) - 1;
    }
    return v;
}

/* Build a Huffman table from its code lengths. */
static void jbuild(struct jpeg_huff* h, const unsigned char* counts,
                   const unsigned char* vals, int total) {
    int code;
    int k;
    int i;

    code = 0;
    k = 0;
    h->nvals = total;
    memcpy(h->vals, vals, (unsigned long)total);
    for (i = 1; i <= 16; ++i) {
        h->valptr[i] = k;
        h->mincode[i] = code;
        code += counts[i - 1];
        k += counts[i - 1];
        h->maxcode[i] = counts[i - 1] ? code - 1 : -1;
        code <<= 1;
    }
    h->maxcode[17] = 0x7FFF;
}

/* Change one 8 by 8 block from the DCT to pixels. */
static void idct(const int* in, unsigned char* out) {
    double tmp[64];
    int u;
    int v;
    int x;
    int y;

    for (y = 0; y < 8; ++y) {
        for (x = 0; x < 8; ++x) {
            double sum;

            sum = 0.0;
            for (u = 0; u < 8; ++u) {
                sum += (double)in[y * 8 + u] * jcos[u][x];
            }
            tmp[y * 8 + x] = sum;
        }
    }
    for (x = 0; x < 8; ++x) {
        for (y = 0; y < 8; ++y) {
            double sum;

            sum = 0.0;
            for (v = 0; v < 8; ++v) {
                sum += tmp[v * 8 + x] * jcos[v][y];
            }
            sum += 128.5;
            if (sum < 0.0) {
                sum = 0.0;
            }
            if (sum > 255.0) {
                sum = 255.0;
            }
            out[y * 8 + x] = (unsigned char)(int)sum;
        }
    }
}

/* Decode one 8 by 8 block. */
static void jblock(struct jpeg_reader* f, struct jpeg_comp* c,
                   const struct jpeg_huff* dct, const struct jpeg_huff* act,
                   const int* q, unsigned char* plane, int px, int py) {
    int coef[64];
    unsigned char block[64];
    int t;
    int v;
    int k;
    int rs;
    int s;
    int r;
    int x;
    int y;

    memset(coef, 0, sizeof(coef));
    t = jhuff(f, dct);
    if (f->err) {
        return;
    }
    v = t != 0 ? jextend(jget_bits(f, t), t) : 0;
    if (f->err) {
        return;
    }
    c->dc += v;
    coef[0] = c->dc * q[0];
    for (k = 1; k < 64; ++k) {
        rs = jhuff(f, act);
        if (f->err) {
            return;
        }
        s = rs & 15;
        r = rs >> 4;
        if (s == 0) {
            if (r != 15) {
                break;
            }
            k += 15;
            continue;
        }
        k += r;
        if (k > 63) {
            break;
        }
        v = jextend(jget_bits(f, s), s);
        if (f->err) {
            return;
        }
        coef[jzigzag[k]] = v * q[k];
    }
    idct(coef, block);
    for (y = 0; y < 8; ++y) {
        int dy;

        dy = py + y;
        if (dy >= c->ph) {
            continue;
        }
        for (x = 0; x < 8; ++x) {
            int dx;

            dx = px + x;
            if (dx >= c->pw) {
                continue;
            }
            plane[(unsigned long)dy * (unsigned long)c->pw + dx] =
                block[y * 8 + x];
        }
    }
}

/* Reset the bit stream at a restart marker. */
static int jrestart(struct jpeg_reader* f) {
    int b;

    f->nbits = 0;
    while (f->pos + 1 < f->len && f->d[f->pos] == 0xFF &&
           f->d[f->pos + 1] == 0xFF) {
        ++f->pos;
    }
    if (f->pos + 1 >= f->len) {
        return 0;
    }
    if (f->d[f->pos] != 0xFF) {
        return 0;
    }
    b = f->d[f->pos + 1];
    if (b < 0xD0 || b > 0xD7) {
        return 0;
    }
    f->pos += 2;
    return 1;
}

/* Decode one scan of the picture. */
static int jscan(struct jpeg_reader* f, struct ls_image* out) {
    unsigned char* planes[LS_JPEG_MAXCOMPS];
    int mcux;
    int mcuy;
    int mx;
    int my;
    int i;
    int count;
    int ok;

    for (i = 0; i < LS_JPEG_MAXCOMPS; ++i) {
        planes[i] = NULL;
    }
    ok = 0;
    if (f->width <= 0 || f->height <= 0 || f->ncomp < 1 ||
        f->ncomp > LS_JPEG_MAXCOMPS) {
        return 0;
    }
    if (f->ncomp != 1 && f->ncomp != 3) {
        return 0;
    }
    mcux = (f->width + 8 * f->hmax - 1) / (8 * f->hmax);
    mcuy = (f->height + 8 * f->vmax - 1) / (8 * f->vmax);
    for (i = 0; i < f->ncomp; ++i) {
        struct jpeg_comp* c;

        c = &f->comp[i];
        if (!f->qt_ok[c->tq] || !f->dc_ok[c->td] || !f->ac_ok[c->ta]) {
            ok = 0;
            goto done;
        }
        c->pw = mcux * 8 * c->hs;
        c->ph = mcuy * 8 * c->vs;
        planes[i] =
            (unsigned char*)malloc((unsigned long)c->pw * (unsigned long)c->ph);
        if (planes[i] == NULL) {
            ok = 0;
            goto done;
        }
        memset(planes[i], 0, (unsigned long)c->pw * (unsigned long)c->ph);
    }

    count = 0;
    for (my = 0; my < mcuy; ++my) {
        for (mx = 0; mx < mcux; ++mx) {
            for (i = 0; i < f->ncomp; ++i) {
                struct jpeg_comp* c;
                int hh;
                int vv;

                c = &f->comp[i];
                for (vv = 0; vv < c->vs; ++vv) {
                    for (hh = 0; hh < c->hs; ++hh) {
                        jblock(f, c, &f->dc[c->td], &f->ac[c->ta], f->qt[c->tq],
                               planes[i], (mx * c->hs + hh) * 8,
                               (my * c->vs + vv) * 8);
                        if (f->err) {
                            ok = 0;
                            goto done;
                        }
                    }
                }
            }
            if (f->restart > 0 && ++count == f->restart) {
                count = 0;
                for (i = 0; i < f->ncomp; ++i) {
                    f->comp[i].dc = 0;
                }
                if (!jrestart(f)) {
                    ok = 0;
                    goto done;
                }
            }
        }
    }

    ok = image_create(out, f->width, f->height);
    if (!ok) {
        goto done;
    }
    {
        int x;
        int y;

        for (y = 0; y < f->height; ++y) {
            unsigned char* dst;

            dst = (unsigned char*)out->bits + (unsigned long)y * out->stride;
            for (x = 0; x < f->width; ++x) {
                int val[LS_JPEG_MAXCOMPS];

                for (i = 0; i < f->ncomp; ++i) {
                    struct jpeg_comp* c;
                    int sx;
                    int sy;

                    c = &f->comp[i];
                    sx = x * c->hs / f->hmax;
                    sy = y * c->vs / f->vmax;
                    val[i] =
                        planes[i][(unsigned long)sy * (unsigned long)c->pw +
                                  (unsigned long)sx];
                }
                if (f->ncomp == 1) {
                    dst[x * 3] = (unsigned char)val[0];
                    dst[x * 3 + 1] = (unsigned char)val[0];
                    dst[x * 3 + 2] = (unsigned char)val[0];
                } else {
                    int yy;
                    int cb;
                    int cr;
                    int r;
                    int g;
                    int b;

                    yy = val[0];
                    cb = val[1] - 128;
                    cr = val[2] - 128;
                    r = yy + ((91881 * cr) >> 16);
                    g = yy - ((22554 * cb + 46802 * cr) >> 16);
                    b = yy + ((116130 * cb) >> 16);
                    if (r < 0) r = 0;
                    if (r > 255) r = 255;
                    if (g < 0) g = 0;
                    if (g > 255) g = 255;
                    if (b < 0) b = 0;
                    if (b > 255) b = 255;
                    dst[x * 3] = (unsigned char)b;
                    dst[x * 3 + 1] = (unsigned char)g;
                    dst[x * 3 + 2] = (unsigned char)r;
                }
            }
        }
    }

done:
    for (i = 0; i < LS_JPEG_MAXCOMPS; ++i) {
        if (planes[i] != NULL) {
            free(planes[i]);
        }
    }
    return ok;
}

/* Decode a JPEG file into an image. */
int jpeg_decode(const unsigned char* d, unsigned long len,
                struct ls_image* out) {
    struct jpeg_reader f;
    unsigned long pos;
    int ok;
    int i;

    if (len < 4 || d[0] != 0xFF || d[1] != 0xD8) {
        return 0;
    }
    memset(&f, 0, sizeof(f));
    f.d = d;
    f.len = len;
    pos = 2;
    ok = 0;

    while (pos + 1 < len) {
        int marker;
        unsigned long seg;
        unsigned long end;

        while (pos < len && d[pos] == 0xFF) {
            ++pos;
        }
        if (pos >= len) {
            break;
        }
        marker = d[pos++];
        if (marker == 0xD8 || marker == 0xD9) {
            continue;
        }
        if (marker >= 0xD0 && marker <= 0xD7) {
            continue;
        }
        if (marker == 0x01) {
            continue;
        }
        if (pos + 2 > len) {
            break;
        }
        seg = rd16(d + pos);
        if (seg < 2 || pos + seg > len) {
            break;
        }
        end = pos + seg;
        switch (marker) {
            case 0xC0:
            case 0xC1: {
                int precision;
                int nc;

                if (f.ncomp != 0) {
                    break;
                }
                if (seg < 8) {
                    return 0;
                }
                precision = d[pos + 2];
                f.height = (int)rd16(d + pos + 3);
                f.width = (int)rd16(d + pos + 5);
                nc = d[pos + 7];
                if (precision != 8 || nc < 1 || nc > LS_JPEG_MAXCOMPS) {
                    return 0;
                }
                if (seg < 8 + (unsigned long)nc * 3) {
                    return 0;
                }
                f.ncomp = nc;
                f.hmax = 1;
                f.vmax = 1;
                for (i = 0; i < nc; ++i) {
                    int hv;

                    f.comp[i].id = d[pos + 8 + i * 3];
                    hv = d[pos + 9 + i * 3];
                    f.comp[i].hs = hv >> 4;
                    f.comp[i].vs = hv & 15;
                    f.comp[i].tq = d[pos + 10 + i * 3];
                    if (f.comp[i].hs < 1 || f.comp[i].hs > 4 ||
                        f.comp[i].vs < 1 || f.comp[i].vs > 4 ||
                        f.comp[i].tq > 3) {
                        return 0;
                    }
                    if (f.comp[i].hs > f.hmax) {
                        f.hmax = f.comp[i].hs;
                    }
                    if (f.comp[i].vs > f.vmax) {
                        f.vmax = f.comp[i].vs;
                    }
                }
                break;
            }
            case 0xC2:
                /* Progressive files are not supported. */
                return 0;
            case 0xC4: {
                unsigned long p;

                p = pos + 2;
                while (p < end) {
                    unsigned char counts[16];
                    int tc;
                    int th;
                    int total;

                    tc = d[p] >> 4;
                    th = d[p] & 15;
                    if (th > 3 || p + 17 > end) {
                        break;
                    }
                    memcpy(counts, d + p + 1, 16);
                    total = 0;
                    for (i = 0; i < 16; ++i) {
                        total += counts[i];
                    }
                    if (total > 256 || p + 17 + (unsigned long)total > end) {
                        break;
                    }
                    if (tc == 0) {
                        jbuild(&f.dc[th], counts, d + p + 17, total);
                        f.dc_ok[th] = 1;
                    } else {
                        jbuild(&f.ac[th], counts, d + p + 17, total);
                        f.ac_ok[th] = 1;
                    }
                    p += 17 + (unsigned long)total;
                }
                break;
            }
            case 0xDB: {
                unsigned long p;

                p = pos + 2;
                while (p < end) {
                    int pq;
                    int tq;
                    int k;

                    pq = d[p] >> 4;
                    tq = d[p] & 15;
                    if (pq > 1) {
                        break;
                    }
                    ++p;
                    if (tq > 3 || p + (pq ? 128UL : 64UL) > end) {
                        break;
                    }
                    for (k = 0; k < 64; ++k) {
                        if (pq != 0) {
                            f.qt[tq][k] = (int)rd16(d + p + k * 2);
                        } else {
                            f.qt[tq][k] = d[p + k];
                        }
                    }
                    f.qt_ok[tq] = 1;
                    p += pq ? 128UL : 64UL;
                }
                break;
            }
            case 0xDD:
                f.restart = (int)rd16(d + pos + 2);
                break;
            case 0xDA: {
                int ns;

                ns = d[pos + 2];
                if (ns < 1 || ns > f.ncomp) {
                    return 0;
                }
                if (seg < 3 + (unsigned long)ns * 2) {
                    return 0;
                }
                for (i = 0; i < ns; ++i) {
                    int cs;
                    int tbl;
                    int j;

                    cs = d[pos + 3 + i * 2];
                    tbl = d[pos + 4 + i * 2];
                    for (j = 0; j < f.ncomp; ++j) {
                        if (f.comp[j].id == cs) {
                            f.comp[j].td = tbl >> 4;
                            f.comp[j].ta = tbl & 15;
                            f.comp[j].dc = 0;
                        }
                    }
                }
                f.pos = end;
                f.nbits = 0;
                ok = jscan(&f, out);
                if (!ok) {
                    return 0;
                }
                return 1;
            }
            default:
                break;
        }
        pos = end;
    }
    return ok;
}
