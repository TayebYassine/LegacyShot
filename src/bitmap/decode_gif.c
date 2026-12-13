/* GIF reader. The first frame only. */
#include "bitmap/decode.h"

#include <stdlib.h>
#include <string.h>

/* Read a 16-bit little-endian value. */
static unsigned int rd16(const unsigned char* p) {
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

/* Codes are packed low bit first. Return -1 at the end of the data. */
static int lzw_bits(const unsigned char* in, unsigned long in_len,
                    unsigned long* bit, int n) {
    unsigned long bp;
    int i;
    int v;

    v = 0;
    for (i = 0; i < n; ++i) {
        bp = *bit + (unsigned long)i;
        if (bp / 8 >= in_len) {
            return -1;
        }
        v |= (int)((in[bp / 8] >> (bp % 8)) & 1) << i;
    }
    *bit += (unsigned long)n;
    return v;
}

/* Decode the LZW data of one GIF image. */
static int lzw_decode(const unsigned char* in, unsigned long in_len,
                      int min_size, unsigned char* out, unsigned long out_len) {
    short prefix[4096];
    unsigned char suffix[4096];
    unsigned char stack[4096];
    unsigned long bit;
    unsigned long written;
    int bits;
    int clear;
    int end;
    int next;
    int code;
    int last;
    int sp;
    int c;
    int first;
    int extra;
    int i;

    for (i = 0; i < 4096; ++i) {
        prefix[i] = -1;
        suffix[i] = 0;
    }
    if (min_size < 2 || min_size > 8) {
        return 0;
    }
    bits = min_size + 1;
    clear = 1 << min_size;
    end = clear + 1;
    next = end + 1;
    bit = 0;
    written = 0;
    last = -1;

    while (written < out_len) {
        code = lzw_bits(in, in_len, &bit, bits);
        if (code < 0) {
            break;
        }
        if (code == clear) {
            bits = min_size + 1;
            next = end + 1;
            last = -1;
            continue;
        }
        if (code == end) {
            break;
        }
        sp = 0;
        extra = 0;
        if (last < 0) {
            if (code >= clear) {
                break;
            }
            out[written++] = (unsigned char)code;
            last = code;
            continue;
        }
        if (code < next) {
            c = code;
            while (c >= clear + 2) {
                if (sp >= 4095) {
                    return 0;
                }
                stack[sp++] = suffix[c];
                c = prefix[c];
                if (c < 0) {
                    return 0;
                }
            }
            first = c;
            stack[sp++] = (unsigned char)c;
        } else if (code == next) {
            c = last;
            while (c >= clear + 2) {
                if (sp >= 4095) {
                    return 0;
                }
                stack[sp++] = suffix[c];
                c = prefix[c];
                if (c < 0) {
                    return 0;
                }
            }
            first = c;
            stack[sp++] = (unsigned char)c;
            extra = 1;
        } else {
            break;
        }
        while (sp > 0 && written < out_len) {
            out[written++] = stack[--sp];
        }
        if (extra && written < out_len) {
            out[written++] = (unsigned char)first;
        }
        if (next < 4096 && last >= 0) {
            prefix[next] = (short)last;
            suffix[next] = (unsigned char)first;
            ++next;
            if (next == (1 << bits) && bits < 12) {
                ++bits;
            }
        }
        last = code;
    }
    return 1;
}

/* Skip the data blocks of a GIF file. */
static unsigned long skip_blocks(const unsigned char* d, unsigned long len,
                                 unsigned long pos) {
    while (pos < len) {
        unsigned long size;

        size = d[pos++];
        if (size == 0) {
            return pos;
        }
        if (pos + size > len) {
            return len;
        }
        pos += size;
    }
    return len;
}

/* Copy one decoded index row into the picture. Unknown pixels stay black. */
static void put_row(const unsigned char* idx, int iw, int dx, int dy,
                    const unsigned char* pal, int pal_count, int transparent,
                    struct ls_image* out) {
    unsigned char* dst;
    int x;
    int i;

    if (dy < 0 || dy >= out->height) {
        return;
    }
    dst = (unsigned char*)out->bits + (unsigned long)dy * out->stride;
    for (x = 0; x < iw; ++x) {
        int px;

        px = dx + x;
        if (px < 0 || px >= out->width) {
            continue;
        }
        i = idx[x];
        if (i >= pal_count) {
            continue;
        }
        if (i == transparent) {
            continue;
        }
        dst[px * 3] = pal[i * 3 + 2];
        dst[px * 3 + 1] = pal[i * 3 + 1];
        dst[px * 3 + 2] = pal[i * 3];
    }
}

/* Decode a GIF file into an image. */
int gif_decode(const unsigned char* d, unsigned long len,
               struct ls_image* out) {
    unsigned char* idx;
    unsigned char* packed_data;
    const unsigned char* gct;
    const unsigned char* act;
    unsigned long pos;
    unsigned long need;
    unsigned long used;
    int w;
    int h;
    int gct_size;
    int pal_count;
    int transparent;
    int ok;
    int iw;
    int ih;
    int il;
    int it;
    int ipacked;
    int min_size;
    int interlace;
    int y;
    int row;

    if (len < 13 || d[0] != 'G' || d[1] != 'I' || d[2] != 'F') {
        return 0;
    }
    w = (int)rd16(d + 6);
    h = (int)rd16(d + 8);
    if (w <= 0 || h <= 0 || w > 20000 || h > 20000) {
        return 0;
    }
    gct = NULL;
    gct_size = 0;
    pos = 13;
    if ((d[10] & 0x80) != 0) {
        gct_size = 2 << (d[10] & 7);
        if (pos + (unsigned long)gct_size * 3 > len) {
            return 0;
        }
        gct = d + pos;
        pos += (unsigned long)gct_size * 3;
    }
    pal_count = gct_size;
    transparent = -1;

    while (pos < len) {
        int tag;

        tag = d[pos++];
        if (tag == 0x3B) {
            break;
        }
        if (tag == 0x21) {
            int label;

            if (pos >= len) {
                break;
            }
            label = d[pos++];
            if (label == 0xF9 && pos + 4 < len && d[pos] >= 4) {
                int flags;

                flags = d[pos + 1];
                if ((flags & 1) != 0) {
                    transparent = d[pos + 4];
                }
            }
            pos = skip_blocks(d, len, pos);
            continue;
        }
        if (tag != 0x2C) {
            break;
        }
        if (pos + 10 > len) {
            return 0;
        }
        il = (int)rd16(d + pos);
        it = (int)rd16(d + pos + 2);
        iw = (int)rd16(d + pos + 4);
        ih = (int)rd16(d + pos + 6);
        ipacked = d[pos + 8];
        pos += 9;
        if (iw <= 0 || ih <= 0) {
            return 0;
        }
        act = gct;
        if ((ipacked & 0x80) != 0) {
            int n;

            n = 2 << (ipacked & 7);
            if (pos + (unsigned long)n * 3 > len) {
                return 0;
            }
            act = d + pos;
            pal_count = n;
            pos += (unsigned long)n * 3;
        } else if (gct == NULL) {
            return 0;
        }
        if (pos >= len) {
            return 0;
        }
        min_size = d[pos++];

        /* Join the LZW sub-blocks into one buffer. */
        need = 0;
        used = pos;
        while (used < len) {
            unsigned long bs;

            bs = d[used];
            if (bs == 0) {
                ++used;
                break;
            }
            if (used + 1 + bs > len) {
                return 0;
            }
            need += bs;
            used += 1 + bs;
        }
        if (need == 0) {
            return 0;
        }
        packed_data = (unsigned char*)malloc(need);
        if (packed_data == NULL) {
            return 0;
        }
        used = pos;
        need = 0;
        while (used < len) {
            unsigned long bs;

            bs = d[used];
            if (bs == 0) {
                break;
            }
            memcpy(packed_data + need, d + used + 1, bs);
            need += bs;
            used += 1 + bs;
        }
        idx = (unsigned char*)malloc((unsigned long)iw * (unsigned long)ih);
        if (idx == NULL) {
            free(packed_data);
            return 0;
        }
        memset(idx, 0, (unsigned long)iw * (unsigned long)ih);
        ok = lzw_decode(packed_data, need, min_size, idx,
                        (unsigned long)iw * (unsigned long)ih);
        free(packed_data);
        if (!ok) {
            free(idx);
            return 0;
        }

        ok = image_create(out, w, h);
        if (!ok) {
            free(idx);
            return 0;
        }
        interlace = (ipacked & 0x40) != 0;
        row = 0;
        if (interlace) {
            int pass;
            int step;
            int start;

            for (pass = 0; pass < 4; ++pass) {
                if (pass == 0) {
                    start = 0;
                    step = 8;
                } else if (pass == 1) {
                    start = 4;
                    step = 8;
                } else if (pass == 2) {
                    start = 2;
                    step = 4;
                } else {
                    start = 1;
                    step = 2;
                }
                for (y = start; y < ih; y += step) {
                    if (row >= ih) {
                        break;
                    }
                    put_row(idx + (unsigned long)row * iw, iw, il, it + y, act,
                            pal_count, transparent, out);
                    ++row;
                }
            }
        } else {
            for (y = 0; y < ih; ++y) {
                put_row(idx + (unsigned long)y * iw, iw, il, it + y, act,
                        pal_count, transparent, out);
            }
        }
        free(idx);
        return 1;
    }
    return 0;
}
