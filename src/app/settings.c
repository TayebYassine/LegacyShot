/* App settings. */
#include "app/settings.h"

#include <windows.h>

#include "app/hotkeys.h"
#include "util/paths.h"
#include "util/registry.h"

#define LS_KEY "Software\\LegacyShot"

/* Read a number from the registry. */
static int read_int(const char* name, int fallback) {
    DWORD value;

    if (reg_read_dword(HKEY_CURRENT_USER, LS_KEY, name, &value)) {
        return (int)value;
    }
    return fallback;
}

/* Write a number to the registry. */
static void write_int(const char* name, int value) {
    reg_write_dword(HKEY_CURRENT_USER, LS_KEY, name, (DWORD)value);
}

/* Fill all settings with their default values. */
void settings_defaults(struct ls_settings* s) {
    s->start_with_windows = 1;
    hotkey_defaults(s->hotkeys);

    s->output_folder[0] = 0;
    if (!paths_desktop(s->output_folder, LS_FOLDER_MAX)) {
        s->output_folder[0] = 0;
    }
    s->capture_delay = 0;
    s->format = LS_FORMAT_PNG;
    s->bmp_depth = 24;
    s->png_depth = 24;
    s->png_level = 6;
    s->jpeg_quality = 85;
    s->jpeg_gray = 0;
    s->dither = 0;
    s->copy_image = 0;
    s->copy_path = 0;
    s->include_cursor = 0;
    s->open_folder = 0;

    s->rec_folder[0] = 0;
    if (!paths_desktop(s->rec_folder, LS_FOLDER_MAX)) {
        s->rec_folder[0] = 0;
    }
    s->rec_codec = 0;
    s->rec_quality = 75;
    s->rec_fps = 10;
    s->rec_scale = 100;
    s->rec_split_mb = 1800;
    s->rec_delay = 0;
    s->rec_cursor = 1;
    s->rec_sound = 0;
    s->rec_copy_video = 0;
    s->rec_copy_path = 0;
    s->rec_open_folder = 0;
}

/* Read the settings. Return 0 when the first run setup must show. The setup
   program writes the InstallDir value, so the settings key alone is not
   enough: only the program writes SetupDone. */
int settings_load(struct ls_settings* s) {
    char name[32];
    int i;
    DWORD value;

    settings_defaults(s);
    if (!reg_read_dword(HKEY_CURRENT_USER, LS_KEY, "SetupDone", &value)) {
        return 0;
    }
    if (reg_read_dword(HKEY_CURRENT_USER, LS_KEY, "StartWithWindows", &value)) {
        s->start_with_windows = value != 0;
    }
    for (i = 0; i < LS_HOTKEY_COUNT; ++i) {
        wsprintfA(name, "Hotkey%d", i);
        if (reg_read_dword(HKEY_CURRENT_USER, LS_KEY, name, &value)) {
            s->hotkeys[i] = value;
        }
    }
    reg_read_string(HKEY_CURRENT_USER, LS_KEY, "OutputFolder", s->output_folder,
                    LS_FOLDER_MAX);
    s->capture_delay = read_int("CaptureDelay", s->capture_delay);
    s->format = read_int("ImageFormat", s->format);
    s->bmp_depth = read_int("BmpDepth", s->bmp_depth);
    s->png_depth = read_int("PngDepth", s->png_depth);
    s->png_level = read_int("PngLevel", s->png_level);
    s->jpeg_quality = read_int("JpegQuality", s->jpeg_quality);
    s->jpeg_gray = read_int("JpegGray", s->jpeg_gray);
    s->dither = read_int("Dither", s->dither);
    s->copy_image = read_int("CopyImage", s->copy_image);
    s->copy_path = read_int("CopyPath", s->copy_path);
    s->include_cursor = read_int("IncludeCursor", s->include_cursor);
    s->open_folder = read_int("OpenFolder", s->open_folder);

    reg_read_string(HKEY_CURRENT_USER, LS_KEY, "RecFolder", s->rec_folder,
                    LS_FOLDER_MAX);
    s->rec_codec = read_int("RecCodec", s->rec_codec);
    s->rec_quality = read_int("RecQuality", s->rec_quality);
    s->rec_fps = read_int("RecFps", s->rec_fps);
    s->rec_scale = read_int("RecScale", s->rec_scale);
    s->rec_split_mb = read_int("RecSplitMb", s->rec_split_mb);
    s->rec_delay = read_int("RecDelay", s->rec_delay);
    s->rec_cursor = read_int("RecCursor", s->rec_cursor);
    s->rec_sound = read_int("RecSound", s->rec_sound);
    s->rec_copy_video = read_int("RecCopyVideo", s->rec_copy_video);
    s->rec_copy_path = read_int("RecCopyPath", s->rec_copy_path);
    s->rec_open_folder = read_int("RecOpenFolder", s->rec_open_folder);
    return 1;
}

/* Write all settings. */
void settings_save(const struct ls_settings* s) {
    char name[32];
    int i;

    write_int("SetupDone", 1);
    write_int("StartWithWindows", s->start_with_windows ? 1 : 0);
    for (i = 0; i < LS_HOTKEY_COUNT; ++i) {
        wsprintfA(name, "Hotkey%d", i);
        reg_write_dword(HKEY_CURRENT_USER, LS_KEY, name, s->hotkeys[i]);
    }
    reg_write_string(HKEY_CURRENT_USER, LS_KEY, "OutputFolder",
                     s->output_folder);
    write_int("CaptureDelay", s->capture_delay);
    write_int("ImageFormat", s->format);
    write_int("BmpDepth", s->bmp_depth);
    write_int("PngDepth", s->png_depth);
    write_int("PngLevel", s->png_level);
    write_int("JpegQuality", s->jpeg_quality);
    write_int("JpegGray", s->jpeg_gray);
    write_int("Dither", s->dither);
    write_int("CopyImage", s->copy_image);
    write_int("CopyPath", s->copy_path);
    write_int("IncludeCursor", s->include_cursor);
    write_int("OpenFolder", s->open_folder);

    reg_write_string(HKEY_CURRENT_USER, LS_KEY, "RecFolder", s->rec_folder);
    write_int("RecCodec", s->rec_codec);
    write_int("RecQuality", s->rec_quality);
    write_int("RecFps", s->rec_fps);
    write_int("RecScale", s->rec_scale);
    write_int("RecSplitMb", s->rec_split_mb);
    write_int("RecDelay", s->rec_delay);
    write_int("RecCursor", s->rec_cursor);
    write_int("RecSound", s->rec_sound);
    write_int("RecCopyVideo", s->rec_copy_video);
    write_int("RecCopyPath", s->rec_copy_path);
    write_int("RecOpenFolder", s->rec_open_folder);
}
