/* App settings. */
#include "core/settings.h"

#include <windows.h>

#include "util/paths.h"
#include "util/registry.h"

#define LS_KEY "Software\\LegacyShot"
#define LS_VAL_START "StartWithWindows"
#define LS_VAL_FOLDER "OutputFolder"
#define LS_VAL_PATTERN "NamePattern"
#define LS_VAL_DELAY "CaptureDelay"
#define LS_VAL_FORMAT "ImageFormat"
#define LS_VAL_BMP_DEPTH "BmpDepth"
#define LS_VAL_PNG_DEPTH "PngDepth"
#define LS_VAL_PNG_LEVEL "PngLevel"
#define LS_VAL_JPEG_Q "JpegQuality"
#define LS_VAL_JPEG_GRAY "JpegGray"
#define LS_VAL_DITHER "Dither"

static int read_int(const char* name, int fallback) {
    DWORD value;

    if (reg_read_dword(HKEY_CURRENT_USER, LS_KEY, name, &value)) {
        return (int)value;
    }
    return fallback;
}

void settings_defaults(struct ls_settings* s) {
    s->start_with_windows = 1;
    s->output_folder[0] = 0;
    if (!paths_desktop(s->output_folder, LS_FOLDER_MAX)) {
        s->output_folder[0] = 0;
    }
    lstrcpynA(s->name_pattern, "LegacyShot", LS_PATTERN_MAX);
    s->capture_delay = 0;
    s->format = LS_FORMAT_PNG;
    s->bmp_depth = 24;
    s->png_depth = 24;
    s->png_level = 6;
    s->jpeg_quality = 85;
    s->jpeg_gray = 0;
    s->dither = 0;
}

int settings_load(struct ls_settings* s) {
    DWORD value;

    settings_defaults(s);
    if (!reg_key_exists(HKEY_CURRENT_USER, LS_KEY)) {
        return 0;
    }
    if (reg_read_dword(HKEY_CURRENT_USER, LS_KEY, LS_VAL_START, &value)) {
        s->start_with_windows = value != 0;
    }
    reg_read_string(HKEY_CURRENT_USER, LS_KEY, LS_VAL_FOLDER, s->output_folder,
                    LS_FOLDER_MAX);
    reg_read_string(HKEY_CURRENT_USER, LS_KEY, LS_VAL_PATTERN, s->name_pattern,
                    LS_PATTERN_MAX);
    s->capture_delay = read_int(LS_VAL_DELAY, s->capture_delay);
    s->format = read_int(LS_VAL_FORMAT, s->format);
    s->bmp_depth = read_int(LS_VAL_BMP_DEPTH, s->bmp_depth);
    s->png_depth = read_int(LS_VAL_PNG_DEPTH, s->png_depth);
    s->png_level = read_int(LS_VAL_PNG_LEVEL, s->png_level);
    s->jpeg_quality = read_int(LS_VAL_JPEG_Q, s->jpeg_quality);
    s->jpeg_gray = read_int(LS_VAL_JPEG_GRAY, s->jpeg_gray);
    s->dither = read_int(LS_VAL_DITHER, s->dither);
    return 1;
}

void settings_save(const struct ls_settings* s) {
    reg_write_dword(HKEY_CURRENT_USER, LS_KEY, LS_VAL_START,
                    s->start_with_windows ? 1 : 0);
    reg_write_string(HKEY_CURRENT_USER, LS_KEY, LS_VAL_FOLDER,
                     s->output_folder);
    reg_write_string(HKEY_CURRENT_USER, LS_KEY, LS_VAL_PATTERN,
                     s->name_pattern);
    reg_write_dword(HKEY_CURRENT_USER, LS_KEY, LS_VAL_DELAY,
                    (DWORD)s->capture_delay);
    reg_write_dword(HKEY_CURRENT_USER, LS_KEY, LS_VAL_FORMAT, (DWORD)s->format);
    reg_write_dword(HKEY_CURRENT_USER, LS_KEY, LS_VAL_BMP_DEPTH,
                    (DWORD)s->bmp_depth);
    reg_write_dword(HKEY_CURRENT_USER, LS_KEY, LS_VAL_PNG_DEPTH,
                    (DWORD)s->png_depth);
    reg_write_dword(HKEY_CURRENT_USER, LS_KEY, LS_VAL_PNG_LEVEL,
                    (DWORD)s->png_level);
    reg_write_dword(HKEY_CURRENT_USER, LS_KEY, LS_VAL_JPEG_Q,
                    (DWORD)s->jpeg_quality);
    reg_write_dword(HKEY_CURRENT_USER, LS_KEY, LS_VAL_JPEG_GRAY,
                    (DWORD)s->jpeg_gray);
    reg_write_dword(HKEY_CURRENT_USER, LS_KEY, LS_VAL_DITHER, (DWORD)s->dither);
}
