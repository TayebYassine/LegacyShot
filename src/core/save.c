/* Save a screenshot as a BMP file. */
#include "core/save.h"

#include <windows.h>

#include "util/paths.h"

#define LS_NAME_MAX 300
#define LS_PATH_MAX 400
#define LS_EXT ".bmp"

/* The BMP headers must have their file layout sizes. */
typedef char ls_check_file_header[(sizeof(BITMAPFILEHEADER) == 14) ? 1 : -1];
typedef char ls_check_info_header[(sizeof(BITMAPINFOHEADER) == 40) ? 1 : -1];

static void make_base_name(const struct ls_settings* s, char* buf, int size) {
    SYSTEMTIME st;

    GetLocalTime(&st);
    wsprintfA(buf, "%s_%04d-%02d-%02d_%02d-%02d-%02d", s->name_pattern,
              (int)st.wYear, (int)st.wMonth, (int)st.wDay, (int)st.wHour,
              (int)st.wMinute, (int)st.wSecond);
    buf[size - 1] = 0;
}

static int write_bmp(const struct ls_image* img, const char* path) {
    BITMAPFILEHEADER fh = {0};
    BITMAPINFOHEADER ih = {0};
    HANDLE file;
    DWORD written;
    DWORD size;
    int ok;

    size = (DWORD)(img->stride * img->height);
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
    fh.bfSize = fh.bfOffBits + size;

    ih.biSize = sizeof(BITMAPINFOHEADER);
    ih.biWidth = img->width;
    ih.biHeight = -img->height;
    ih.biPlanes = 1;
    ih.biBitCount = 24;
    ih.biCompression = BI_RGB;
    ih.biSizeImage = size;

    file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return 0;
    }
    ok = 1;
    written = 0;
    if (!WriteFile(file, &fh, sizeof(fh), &written, NULL) ||
        written != sizeof(fh)) {
        ok = 0;
    }
    written = 0;
    if (ok && (!WriteFile(file, &ih, sizeof(ih), &written, NULL) ||
               written != sizeof(ih))) {
        ok = 0;
    }
    written = 0;
    if (ok && (!WriteFile(file, img->bits, size, &written, NULL) ||
               written != size)) {
        ok = 0;
    }
    CloseHandle(file);
    if (!ok) {
        DeleteFileA(path);
    }
    return ok;
}

int save_screenshot(const struct ls_image* img, const struct ls_settings* s,
                    char* out_path, int out_size) {
    char base[LS_NAME_MAX];
    char name[LS_NAME_MAX];
    char path[LS_PATH_MAX];
    int i;

    make_base_name(s, base, (int)sizeof(base));

    for (i = 0; i < 1000; ++i) {
        if (i == 0) {
            wsprintfA(name, "%s%s", base, LS_EXT);
        } else {
            wsprintfA(name, "%s-%d%s", base, i, LS_EXT);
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
    if (!write_bmp(img, path)) {
        return 0;
    }
    if (out_path != NULL) {
        lstrcpynA(out_path, path, out_size);
    }
    return 1;
}
