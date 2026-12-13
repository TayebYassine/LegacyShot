/* Pick the right picture decoder from the first bytes of the file. */
#include "bitmap/decode.h"

#include <stdlib.h>
#include <string.h>

#include "util/fileio.h"

/* Pick a decoder by the file ending and decode the file. */
int decode_image_file(const char* path, struct ls_image* out) {
    unsigned char* data;
    unsigned long long size;
    unsigned long len;
    int ok;

    memset(out, 0, sizeof(*out));
    data = file_read_all(path, &size);
    if (data == NULL) {
        return 0;
    }
    if (size > 0x7FFFFFFFULL) {
        free(data);
        return 0;
    }
    len = (unsigned long)size;
    ok = 0;
    if (len >= 2 && data[0] == 'B' && data[1] == 'M') {
        ok = bmp_decode(data, len, out);
    } else if (len >= 8 && data[0] == 137 && data[1] == 'P' && data[2] == 'N' &&
               data[3] == 'G') {
        ok = png_decode(data, len, out);
    } else if (len >= 6 && data[0] == 'G' && data[1] == 'I' && data[2] == 'F') {
        ok = gif_decode(data, len, out);
    } else if (len >= 3 && data[0] == 0xFF && data[1] == 0xD8 &&
               data[2] == 0xFF) {
        ok = jpeg_decode(data, len, out);
    }
    free(data);
    if (!ok) {
        memset(out, 0, sizeof(*out));
    }
    return ok;
}
