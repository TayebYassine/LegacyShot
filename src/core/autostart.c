/* Start with Windows. */
#include "core/autostart.h"

#include <windows.h>

#include "util/registry.h"

#define LS_RUN_KEY "Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define LS_RUN_VALUE "LegacyShot"
#define LS_PATH_MAX 260

static int build_run_text(char* buf, int size) {
    char path[LS_PATH_MAX];
    DWORD len;

    len = GetModuleFileNameA(NULL, path, LS_PATH_MAX);
    if (len == 0 || len >= LS_PATH_MAX) {
        return 0;
    }
    if (size < (int)len + 3) {
        return 0;
    }
    buf[0] = '"';
    lstrcpynA(buf + 1, path, size - 2);
    lstrcatA(buf, "\"");
    return 1;
}

int autostart_is_enabled(void) {
    char text[LS_PATH_MAX + 2];

    return reg_read_string(HKEY_CURRENT_USER, LS_RUN_KEY, LS_RUN_VALUE, text,
                           (DWORD)sizeof(text));
}

int autostart_enable(void) {
    char text[LS_PATH_MAX + 2];

    if (!build_run_text(text, (int)sizeof(text))) {
        return 0;
    }
    return reg_write_string(HKEY_CURRENT_USER, LS_RUN_KEY, LS_RUN_VALUE, text);
}

int autostart_disable(void) {
    return reg_delete_value(HKEY_CURRENT_USER, LS_RUN_KEY, LS_RUN_VALUE);
}
