/* Small inflate for the PNG reader. One output buffer, no window. */
#include "bitmap/inflate.h"

#include <stdlib.h>
#include <string.h>

#define LS_INF_MAXBITS 15
#define LS_INF_MAXLCODES 286
#define LS_INF_MAXDCODES 30
#define LS_INF_MAXCODES 19
#define LS_INF_START 16384UL

struct inf_huff {
    short count[LS_INF_MAXBITS + 1];
    short symbol[288];
};

struct inf_state {
    const unsigned char* in;
    unsigned long in_len;
    unsigned long in_pos;
    unsigned long bits;
    int count;
    unsigned char* out;
    unsigned long out_len;
    unsigned long out_cap;
    int err;
};

static const short inf_lbase[29] = {3,  4,  5,  6,   7,   8,   9,   10,  11, 13,
                                    15, 17, 19, 23,  27,  31,  35,  43,  51, 59,
                                    67, 83, 99, 115, 131, 163, 195, 227, 258};
static const short inf_lext[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                   2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
static const short inf_dbase[30] = {
    1,    2,    3,    4,    5,    7,    9,    13,    17,    25,
    33,   49,   65,   97,   129,  193,  257,  385,   513,   769,
    1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
static const short inf_dext[30] = {0, 0, 0,  0,  1,  1,  2,  2,  3,  3,
                                   4, 4, 5,  5,  6,  6,  7,  7,  8,  8,
                                   9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

/* Read n bits from the compressed stream. */
static int inf_bits(struct inf_state* s, int n) {
    unsigned long v;

    while (s->count < n) {
        if (s->in_pos >= s->in_len) {
            s->err = 1;
            return 0;
        }
        s->bits |= (unsigned long)s->in[s->in_pos++] << s->count;
        s->count += 8;
    }
    v = s->bits & ((1UL << n) - 1UL);
    s->bits >>= n;
    s->count -= n;
    return (int)v;
}

/* Write one byte to the output. */
static int inf_put(struct inf_state* s, int byte) {
    unsigned char* grown;
    unsigned long cap;

    if (s->out_len >= s->out_cap) {
        cap = s->out_cap == 0 ? LS_INF_START : s->out_cap * 2UL;
        grown = (unsigned char*)malloc(cap);
        if (grown == NULL) {
            s->err = 1;
            return 0;
        }
        if (s->out != NULL) {
            memcpy(grown, s->out, s->out_len);
            free(s->out);
        }
        s->out = grown;
        s->out_cap = cap;
    }
    s->out[s->out_len++] = (unsigned char)byte;
    return 1;
}

/* Build a Huffman table from code lengths. */
static void inf_build(struct inf_huff* h, const unsigned char* lens, int n) {
    short offs[LS_INF_MAXBITS + 1];
    int i;
    int sum;

    for (i = 0; i <= LS_INF_MAXBITS; ++i) {
        h->count[i] = 0;
    }
    for (i = 0; i < n; ++i) {
        ++h->count[lens[i]];
    }
    offs[0] = 0;
    offs[1] = 0;
    for (i = 1; i < LS_INF_MAXBITS; ++i) {
        offs[i + 1] = (short)(offs[i] + h->count[i]);
    }
    for (i = 0; i < n; ++i) {
        if (lens[i] != 0) {
            h->symbol[offs[lens[i]]++] = (short)i;
        }
    }
    sum = 0;
    for (i = 1; i <= LS_INF_MAXBITS; ++i) {
        sum += h->count[i];
    }
    if (sum != n) {
        /* Not all lengths are used. That is fine for an empty table. */
    }
}

/* Decode one Huffman symbol. */
static int inf_decode(struct inf_state* s, const struct inf_huff* h) {
    int code;
    int first;
    int index;
    int len;
    int count;

    code = 0;
    first = 0;
    index = 0;
    for (len = 1; len <= LS_INF_MAXBITS; ++len) {
        code |= inf_bits(s, 1);
        if (s->err) {
            return -1;
        }
        count = h->count[len];
        if (code - count < first) {
            return h->symbol[index + (code - first)];
        }
        index += count;
        first += count;
        first <<= 1;
        code <<= 1;
    }
    return -1;
}

/* Decode the compressed data of one block. */
static int inf_block(struct inf_state* s, const struct inf_huff* lc,
                     const struct inf_huff* dc) {
    int symbol;
    int len;
    int dist;
    int i;
    unsigned long from;

    for (;;) {
        symbol = inf_decode(s, lc);
        if (symbol < 0) {
            s->err = 1;
            return 0;
        }
        if (symbol < 256) {
            if (!inf_put(s, symbol)) {
                return 0;
            }
            continue;
        }
        if (symbol == 256) {
            return 1;
        }
        symbol -= 257;
        if (symbol >= 29) {
            s->err = 1;
            return 0;
        }
        len = inf_lbase[symbol] + inf_bits(s, inf_lext[symbol]);
        symbol = inf_decode(s, dc);
        if (symbol < 0 || symbol >= 30) {
            s->err = 1;
            return 0;
        }
        dist = inf_dbase[symbol] + inf_bits(s, inf_dext[symbol]);
        if (s->err || (unsigned long)dist > s->out_len) {
            s->err = 1;
            return 0;
        }
        from = s->out_len - (unsigned long)dist;
        for (i = 0; i < len; ++i) {
            if (!inf_put(s, s->out[from + (unsigned long)i])) {
                return 0;
            }
        }
    }
}

/* Copy a stored block. */
static int inf_stored(struct inf_state* s) {
    unsigned long len;
    unsigned long nlen;

    s->bits = 0;
    s->count = 0;
    if (s->in_pos + 4 > s->in_len) {
        s->err = 1;
        return 0;
    }
    len = (unsigned long)s->in[s->in_pos] |
          ((unsigned long)s->in[s->in_pos + 1] << 8);
    nlen = (unsigned long)s->in[s->in_pos + 2] |
           ((unsigned long)s->in[s->in_pos + 3] << 8);
    s->in_pos += 4;
    if ((len ^ 0xFFFFUL) != nlen) {
        s->err = 1;
        return 0;
    }
    if (s->in_pos + len > s->in_len) {
        s->err = 1;
        return 0;
    }
    while (len > 0) {
        if (!inf_put(s, s->in[s->in_pos])) {
            return 0;
        }
        ++s->in_pos;
        --len;
    }
    return 1;
}

/* Read the tables of a dynamic block. */
static int inf_dynamic(struct inf_state* s, struct inf_huff* lc,
                       struct inf_huff* dc) {
    static const short order[19] = {16, 17, 18, 0, 8,  7, 9,  6, 10, 5,
                                    11, 4,  12, 3, 13, 2, 14, 1, 15};
    unsigned char lens[286 + 30];
    struct inf_huff cc;
    int nlen;
    int ndist;
    int ncode;
    int i;
    int index;
    int symbol;
    int repeat;

    nlen = inf_bits(s, 5) + 257;
    ndist = inf_bits(s, 5) + 1;
    ncode = inf_bits(s, 4) + 4;
    if (s->err || nlen > 286 || ndist > 30) {
        s->err = 1;
        return 0;
    }
    memset(lens, 0, sizeof(lens));
    for (i = 0; i < ncode; ++i) {
        lens[order[i]] = (unsigned char)inf_bits(s, 3);
    }
    inf_build(&cc, lens, 19);
    memset(lens, 0, sizeof(lens));
    index = 0;
    while (index < nlen + ndist) {
        symbol = inf_decode(s, &cc);
        if (symbol < 0) {
            s->err = 1;
            return 0;
        }
        if (symbol < 16) {
            lens[index++] = (unsigned char)symbol;
        } else {
            repeat = 0;
            if (symbol == 16) {
                if (index == 0) {
                    s->err = 1;
                    return 0;
                }
                repeat = lens[index - 1];
                symbol = 3 + inf_bits(s, 2);
            } else if (symbol == 17) {
                symbol = 3 + inf_bits(s, 3);
            } else {
                symbol = 11 + inf_bits(s, 7);
            }
            if (s->err || index + symbol > nlen + ndist) {
                s->err = 1;
                return 0;
            }
            while (symbol-- > 0) {
                lens[index++] = (unsigned char)repeat;
            }
        }
    }
    inf_build(lc, lens, nlen);
    inf_build(dc, lens + nlen, ndist);
    return 1;
}

/* Decode a block with the fixed tables. */
static void inf_fixed(struct inf_huff* lc, struct inf_huff* dc) {
    unsigned char lens[288];
    int i;

    for (i = 0; i < 144; ++i) {
        lens[i] = 8;
    }
    for (i = 144; i < 256; ++i) {
        lens[i] = 9;
    }
    for (i = 256; i < 280; ++i) {
        lens[i] = 7;
    }
    for (i = 280; i < 288; ++i) {
        lens[i] = 8;
    }
    inf_build(lc, lens, 288);
    for (i = 0; i < 30; ++i) {
        lens[i] = 5;
    }
    inf_build(dc, lens, 30);
}

/* Decompress zlib data into a buffer. */
int ls_inflate(const unsigned char* src, unsigned long src_len,
               unsigned char** out, unsigned long* out_len) {
    struct inf_state s;
    struct inf_huff lc;
    struct inf_huff dc;
    int last;
    int type;

    *out = NULL;
    *out_len = 0;
    if (src == NULL || src_len < 6) {
        return 0;
    }
    if ((src[0] & 0x0F) != 8) {
        return 0;
    }
    if ((((unsigned long)src[0] << 8) + (unsigned long)src[1]) % 31UL != 0) {
        return 0;
    }
    memset(&s, 0, sizeof(s));
    s.in = src + 2;
    s.in_len = src_len - 2;

    do {
        last = inf_bits(&s, 1);
        type = inf_bits(&s, 2);
        if (s.err) {
            break;
        }
        if (type == 0) {
            if (!inf_stored(&s)) {
                break;
            }
        } else if (type == 1) {
            inf_fixed(&lc, &dc);
            if (!inf_block(&s, &lc, &dc)) {
                break;
            }
        } else if (type == 2) {
            if (!inf_dynamic(&s, &lc, &dc)) {
                break;
            }
            if (!inf_block(&s, &lc, &dc)) {
                break;
            }
        } else {
            s.err = 1;
        }
    } while (!last && !s.err);

    if (s.err || s.out == NULL) {
        if (s.out != NULL) {
            free(s.out);
        }
        return 0;
    }
    *out = s.out;
    *out_len = s.out_len;
    return 1;
}
