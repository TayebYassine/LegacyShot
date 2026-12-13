/* Color reduction: median cut plus optional error diffusion. */
#include "bitmap/quantize.h"

#include <stdlib.h>
#include <string.h>

#define LS_BINS 32768
#define LS_MAX_BOX 256

struct ls_box {
    int first;
    int last;
    unsigned long long total;
};

/* Input is BGR (DIB order). */
static int bin_of(const unsigned char* p) {
    return ((p[2] >> 3) << 10) | ((p[1] >> 3) << 5) | (p[0] >> 3);
}

/* Find the color bin of one pixel. */
static void bin_rgb(int bin, int* r, int* g, int* b) {
    *r = (bin >> 10) & 31;
    *g = (bin >> 5) & 31;
    *b = bin & 31;
}

/* Reduce a color to 8 bits for the bin. */
static int to8(int v5) {
    return (v5 * 255 + 15) / 31;
}

/* Count and choose the colors of the image. */
int quantize_build(const struct ls_image* img, int max_colors,
                   struct ls_palette* pal) {
    unsigned int* counts;
    int* order;
    int total;
    int i;
    int x;
    int y;
    unsigned char* row;
    struct ls_box boxes[LS_MAX_BOX];
    int nbox;
    int boxes_done;

    if (max_colors > 256) {
        max_colors = 256;
    }
    if (max_colors < 2) {
        max_colors = 2;
    }
    counts = (unsigned int*)calloc(LS_BINS, sizeof(unsigned int));
    order = (int*)malloc(LS_BINS * sizeof(int));
    if (counts == NULL || order == NULL) {
        free(counts);
        free(order);
        return 0;
    }

    for (y = 0; y < img->height; ++y) {
        row = (unsigned char*)img->bits + (unsigned long long)y * img->stride;
        for (x = 0; x < img->width; ++x) {
            counts[bin_of(row + x * 3)]++;
        }
    }

    total = 0;
    for (i = 0; i < LS_BINS; ++i) {
        if (counts[i] != 0) {
            order[total++] = i;
        }
    }
    if (total == 0) {
        free(counts);
        free(order);
        return 0;
    }

    nbox = 1;
    boxes[0].first = 0;
    boxes[0].last = total;
    boxes[0].total = 0;
    for (i = 0; i < total; ++i) {
        boxes[0].total += counts[order[i]];
    }

    boxes_done = 0;
    while (nbox < max_colors && !boxes_done) {
        int best;
        int best_size;
        struct ls_box* b;
        int cr;
        int cg;
        int cb;
        int lo[3];
        int hi[3];
        int axis;
        int range;
        int split;
        int mid;
        unsigned long long half;
        unsigned long long acc;

        best = -1;
        best_size = 1;
        for (i = 0; i < nbox; ++i) {
            int size;

            size = boxes[i].last - boxes[i].first;
            if (boxes[i].total > 1 && size > best_size) {
                best = i;
                best_size = size;
            }
        }
        if (best < 0) {
            boxes_done = 1;
            break;
        }
        b = &boxes[best];
        lo[0] = lo[1] = lo[2] = 32;
        hi[0] = hi[1] = hi[2] = -1;
        for (i = b->first; i < b->last; ++i) {
            bin_rgb(order[i], &cr, &cg, &cb);
            if (cr < lo[0]) lo[0] = cr;
            if (cr > hi[0]) hi[0] = cr;
            if (cg < lo[1]) lo[1] = cg;
            if (cg > hi[1]) hi[1] = cg;
            if (cb < lo[2]) lo[2] = cb;
            if (cb > hi[2]) hi[2] = cb;
        }
        axis = 0;
        range = hi[0] - lo[0];
        if (hi[1] - lo[1] > range) {
            axis = 1;
            range = hi[1] - lo[1];
        }
        if (hi[2] - lo[2] > range) {
            axis = 2;
            range = hi[2] - lo[2];
        }
        half = b->total / 2;
        acc = 0;
        mid = lo[axis];
        for (i = lo[axis]; i <= hi[axis]; ++i) {
            int j;
            unsigned long long sum;

            sum = 0;
            for (j = b->first; j < b->last; ++j) {
                int r;
                int g;
                int bl;

                bin_rgb(order[j], &r, &g, &bl);
                if ((axis == 0 ? r : axis == 1 ? g : bl) == i) {
                    sum += counts[order[j]];
                }
            }
            acc += sum;
            mid = i;
            if (acc >= half) {
                break;
            }
        }
        split = b->first;
        for (i = b->first; i < b->last; ++i) {
            int r;
            int g;
            int bl;
            int v;

            bin_rgb(order[i], &r, &g, &bl);
            v = axis == 0 ? r : axis == 1 ? g : bl;
            if (v <= mid) {
                int t;

                t = order[i];
                order[i] = order[split];
                order[split] = t;
                split++;
            }
        }
        if (split == b->first || split == b->last) {
            split = b->first + (b->last - b->first) / 2;
        }
        boxes[nbox].first = split;
        boxes[nbox].last = b->last;
        b->last = split;
        boxes[nbox].total = 0;
        b->total = 0;
        for (i = boxes[nbox].first; i < boxes[nbox].last; ++i) {
            boxes[nbox].total += counts[order[i]];
        }
        for (i = b->first; i < b->last; ++i) {
            b->total += counts[order[i]];
        }
        nbox++;
    }

    pal->count = nbox;
    for (i = 0; i < nbox; ++i) {
        unsigned long long sum[3] = {0, 0, 0};
        int j;

        for (j = boxes[i].first; j < boxes[i].last; ++j) {
            int r;
            int g;
            int b;

            bin_rgb(order[j], &r, &g, &b);
            sum[0] += (unsigned long long)r * counts[order[j]];
            sum[1] += (unsigned long long)g * counts[order[j]];
            sum[2] += (unsigned long long)b * counts[order[j]];
        }
        if (boxes[i].total == 0) {
            boxes[i].total = 1;
        }
        pal->rgb[i][0] = (unsigned char)to8(
            (int)((sum[0] + boxes[i].total / 2) / boxes[i].total));
        pal->rgb[i][1] = (unsigned char)to8(
            (int)((sum[1] + boxes[i].total / 2) / boxes[i].total));
        pal->rgb[i][2] = (unsigned char)to8(
            (int)((sum[2] + boxes[i].total / 2) / boxes[i].total));
    }

    free(counts);
    free(order);
    return 1;
}

/* Nearest palette index for each 5-5-5 color. */
static void build_lut(const struct ls_palette* pal, unsigned char* lut) {
    int bin;
    int i;

    for (bin = 0; bin < LS_BINS; ++bin) {
        int r;
        int g;
        int b;
        int best;
        long best_d;

        bin_rgb(bin, &r, &g, &b);
        r = to8(r);
        g = to8(g);
        b = to8(b);
        best = 0;
        best_d = -1;
        for (i = 0; i < pal->count; ++i) {
            long dr;
            long dg;
            long db;
            long d;

            dr = r - pal->rgb[i][0];
            dg = g - pal->rgb[i][1];
            db = b - pal->rgb[i][2];
            d = dr * dr + dg * dg + db * db;
            if (best_d < 0 || d < best_d) {
                best_d = d;
                best = i;
            }
        }
        lut[bin] = (unsigned char)best;
    }
}

/* Limit a value to 0 to 255. */
static int clamp255(int v) {
    if (v < 0) {
        return 0;
    }
    if (v > 255) {
        return 255;
    }
    return v;
}

/* Map the pixels to the chosen palette. */
int quantize_map(const struct ls_image* img, const struct ls_palette* pal,
                 int dither, unsigned char* out) {
    unsigned char* lut;
    unsigned char* rgb;
    int x;
    int y;

    lut = (unsigned char*)malloc(LS_BINS);
    if (lut == NULL) {
        return 0;
    }
    build_lut(pal, lut);

    if (!dither) {
        for (y = 0; y < img->height; ++y) {
            rgb =
                (unsigned char*)img->bits + (unsigned long long)y * img->stride;
            for (x = 0; x < img->width; ++x) {
                out[y * img->width + x] = lut[bin_of(rgb + x * 3)];
            }
        }
        free(lut);
        return 1;
    }

    {
        int* err_cur;
        int* err_next;
        int w;
        int c;

        w = img->width;
        err_cur = (int*)calloc((unsigned long long)w * 3 + 3, sizeof(int));
        err_next = (int*)calloc((unsigned long long)w * 3 + 3, sizeof(int));
        if (err_cur == NULL || err_next == NULL) {
            free(err_cur);
            free(err_next);
            free(lut);
            return 0;
        }
        for (y = 0; y < img->height; ++y) {
            rgb =
                (unsigned char*)img->bits + (unsigned long long)y * img->stride;
            memset(err_next, 0, ((unsigned long long)w * 3 + 3) * sizeof(int));
            for (x = 0; x < w; ++x) {
                int px[3];
                int pi;
                int idx;
                int er[3];

                /* px holds RGB, the DIB row holds BGR. */
                for (c = 0; c < 3; ++c) {
                    px[c] = clamp255(rgb[x * 3 + (2 - c)] +
                                     err_cur[x * 3 + c] / 16);
                }
                pi = ((px[0] >> 3) << 10) | ((px[1] >> 3) << 5) | (px[2] >> 3);
                idx = lut[pi];
                out[y * w + x] = (unsigned char)idx;
                for (c = 0; c < 3; ++c) {
                    er[c] = px[c] - pal->rgb[idx][c];
                    if (x + 1 < w) {
                        err_cur[(x + 1) * 3 + c] += er[c] * 7;
                    }
                    if (y + 1 < img->height) {
                        if (x > 0) {
                            err_next[(x - 1) * 3 + c] += er[c] * 3;
                        }
                        err_next[x * 3 + c] += er[c] * 5;
                        if (x + 1 < w) {
                            err_next[(x + 1) * 3 + c] += er[c];
                        }
                    }
                }
            }
            {
                int* t;

                t = err_cur;
                err_cur = err_next;
                err_next = t;
            }
        }
        free(err_cur);
        free(err_next);
    }

    free(lut);
    return 1;
}
