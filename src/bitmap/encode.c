/* Pick an encoder and write the file. */
#include "bitmap/encode.h"

#include <stdlib.h>

#include "bitmap/quantize.h"
#include "util/buf.h"
#include "util/fileio.h"

/* Return the file ending for a format. */
const char* encode_extension(int format) {
    switch (format) {
        case LS_FORMAT_PNG:
            return ".png";
        case LS_FORMAT_GIF:
            return ".gif";
        case LS_FORMAT_JPEG:
            return ".jpg";
        default:
            return ".bmp";
    }
}

/* Quantize the image and write a GIF or a palette BMP. */
static int write_palette_image(struct ls_buf* buf, const struct ls_image* img,
                               const struct ls_settings* s, int format,
                               int bmp_depth) {
    struct ls_palette pal;
    unsigned char* idx;
    int colors;
    int ok;

    if (format == LS_FORMAT_BMP) {
        colors = 1 << bmp_depth;
    } else {
        colors = 256;
    }
    if (!quantize_build(img, colors, &pal)) {
        return 0;
    }
    idx = (unsigned char*)malloc((unsigned long long)img->width *
                                 (unsigned long long)img->height);
    if (idx == NULL) {
        return 0;
    }
    if (!quantize_map(img, &pal, s->dither, idx)) {
        free(idx);
        return 0;
    }
    if (format == LS_FORMAT_BMP) {
        ok = bmp_encode(buf, img, bmp_depth, idx, &pal.rgb[0][0], pal.count);
    } else if (format == LS_FORMAT_GIF) {
        ok = gif_encode(buf, idx, img->width, img->height, &pal.rgb[0][0],
                        pal.count);
    } else {
        ok = png_encode_pal(buf, idx, img->width, img->height, &pal.rgb[0][0],
                            pal.count, s->png_level);
    }
    free(idx);
    return ok;
}

/* Encode the image and write the file. */
int encode_image(const struct ls_image* img, const struct ls_settings* s,
                 const char* path) {
    struct ls_buf buf;
    int ok;

    buf_init(&buf);
    switch (s->format) {
        case LS_FORMAT_PNG:
            if (s->png_depth >= 24) {
                ok = png_encode(&buf, (const unsigned char*)img->bits,
                                img->width, img->height, img->stride,
                                s->png_level);
            } else {
                ok = write_palette_image(&buf, img, s, LS_FORMAT_PNG, 8);
            }
            break;
        case LS_FORMAT_GIF:
            ok = write_palette_image(&buf, img, s, LS_FORMAT_GIF, 8);
            break;
        case LS_FORMAT_JPEG:
            /* No gray buffer: when the gray flag is on, the encoder makes
               the luma from the colour rows. */
            ok = jpeg_encode(&buf, (const unsigned char*)img->bits, NULL,
                             img->width, img->height, img->stride,
                             s->jpeg_quality, s->jpeg_gray);
            break;
        default:
            if (s->bmp_depth >= 24) {
                ok = bmp_encode(&buf, img, 24, NULL, NULL, 0);
            } else {
                ok = write_palette_image(&buf, img, s, LS_FORMAT_BMP,
                                         s->bmp_depth);
            }
            break;
    }
    if (ok) {
        ok = file_write_all(path, buf.data, buf.len);
    }
    buf_free(&buf);
    return ok;
}
