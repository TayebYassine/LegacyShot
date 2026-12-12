/* App settings, stored in the registry. */
#ifndef LS_SETTINGS_H
#define LS_SETTINGS_H

#include <windows.h>

#include "core/hotkeys.h"

#define LS_FOLDER_MAX 260
#define LS_PATTERN_MAX 64

#define LS_FORMAT_BMP 0
#define LS_FORMAT_PNG 1
#define LS_FORMAT_GIF 2
#define LS_FORMAT_JPEG 3

struct ls_settings {
    int start_with_windows;
    DWORD hotkeys[LS_HOTKEY_COUNT];

    /* Screenshot */
    char output_folder[LS_FOLDER_MAX];
    char name_pattern[LS_PATTERN_MAX];
    int capture_delay;
    int format;
    int bmp_depth;
    int png_depth;
    int png_level;
    int jpeg_quality;
    int jpeg_gray;
    int dither;
    int copy_image;
    int copy_path;
    int include_cursor;
    int play_sound;
    int open_folder;

    /* Record */
    char rec_folder[LS_FOLDER_MAX];
    int rec_codec;
    int rec_quality;
    int rec_fps;
    int rec_scale;
    int rec_split_mb;
    int rec_delay;
    int rec_cursor;
    int rec_sound;
    int rec_hide_balloon;
};

/* Default values. */
void settings_defaults(struct ls_settings* s);

/* Return 0 on first run (no key yet). */
int settings_load(struct ls_settings* s);

/* Write the settings. */
void settings_save(const struct ls_settings* s);

#endif
