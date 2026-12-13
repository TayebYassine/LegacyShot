/* Save a screenshot with the chosen format. */
#include "capture/save.h"

#include <windows.h>

#include "bitmap/encode.h"
#include "util/paths.h"

#define LS_NAME_MAX 300
#define LS_PATH_MAX 400

/* Replace the characters that a file name cannot hold. A pattern like
   "shot:1" would otherwise make a name that CreateFileA() rejects. */
static void clean_name(char* buf) {
    int i;
    char c;

    for (i = 0; buf[i] != 0; ++i) {
        c = buf[i];
        if (c == '\\' || c == '/' || c == ':' || c == '*' || c == '?' ||
            c == '"' || c == '<' || c == '>' || c == '|') {
            buf[i] = '_';
        }
    }
}

/* Build the file name from the pattern. */
static void make_base_name(const struct ls_settings* s, char* buf, int size) {
    SYSTEMTIME st;

    GetLocalTime(&st);
    wsprintfA(buf, "%s_%04d-%02d-%02d_%02d-%02d-%02d", s->name_pattern,
              (int)st.wYear, (int)st.wMonth, (int)st.wDay, (int)st.wHour,
              (int)st.wMinute, (int)st.wSecond);
    buf[size - 1] = 0;
    clean_name(buf);
}

/* Encode the image and write it to the output folder. */
int save_screenshot(const struct ls_image* img, const struct ls_settings* s,
                    char* out_path, int out_size) {
    char base[LS_NAME_MAX];
    char name[LS_NAME_MAX];
    char path[LS_PATH_MAX];
    const char* ext;
    int i;

    make_base_name(s, base, (int)sizeof(base));
    ext = encode_extension(s->format);

    for (i = 0; i < 1000; ++i) {
        if (i == 0) {
            wsprintfA(name, "%s%s", base, ext);
        } else {
            wsprintfA(name, "%s-%d%s", base, i, ext);
        }
        if (!paths_join(path, (int)sizeof(path), s->output_folder, name)) {
            return 0;
        }
        if (!paths_exists(path)) {
            break;
        }
    }
    if (i >= 1000) {
        return 0;
    }
    if (!encode_image(img, s, path)) {
        return 0;
    }
    if (out_path != NULL) {
        lstrcpynA(out_path, path, out_size);
    }
    return 1;
}
