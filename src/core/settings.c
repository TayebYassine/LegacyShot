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

void settings_defaults(struct ls_settings* s) {
    s->start_with_windows = 1;
    s->output_folder[0] = 0;
    if (!paths_desktop(s->output_folder, LS_FOLDER_MAX)) {
        s->output_folder[0] = 0;
    }
    lstrcpynA(s->name_pattern, "LegacyShot", LS_PATTERN_MAX);
    s->capture_delay = 0;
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
    if (reg_read_dword(HKEY_CURRENT_USER, LS_KEY, LS_VAL_DELAY, &value)) {
        s->capture_delay = (int)value;
    }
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
}
