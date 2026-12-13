/* Platform interface and runtime feature detection. */
#ifndef LS_PLATFORM_H
#define LS_PLATFORM_H

#include <windows.h>

struct ls_os_info {
    DWORD major;
    DWORD minor;
    DWORD build;
    DWORD platform_id;
    int is_nt;
};

/* Fill the OS info. Call once at startup. */
void platform_init(void);

/* Cached OS info. */
const struct ls_os_info* platform_os(void);

/* Multi-monitor metrics are on 98 and 2000 and newer. */
int platform_has_virtual_screen(void);

/* CAPTUREBLT is on 98 and 2000 and newer. */
int platform_has_captureblt(void);

/* Balloon tips are on Me and 2000 and newer. */
int platform_has_balloon(void);

/* GetCursorInfo is on 2000 and newer. */
int platform_has_cursor_info(void);

#endif
