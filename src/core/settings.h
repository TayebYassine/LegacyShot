/* App settings, stored in the registry. */
#ifndef LS_SETTINGS_H
#define LS_SETTINGS_H

#define LS_FOLDER_MAX 260
#define LS_PATTERN_MAX 64

struct ls_settings {
    int start_with_windows;
    char output_folder[LS_FOLDER_MAX];
    char name_pattern[LS_PATTERN_MAX];
    int capture_delay;
};

/* Default values. */
void settings_defaults(struct ls_settings* s);

/* Return 0 on first run (no key yet). */
int settings_load(struct ls_settings* s);

/* Write the settings. */
void settings_save(const struct ls_settings* s);

#endif
