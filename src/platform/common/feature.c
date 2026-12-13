/* Runtime OS detection. No version is hard-coded in the app. */
#include "platform/platform.h"

static struct ls_os_info g_os;

/* True for 98, Me, 2000 and newer. */
static int shell_is_new(void) {
    if (g_os.is_nt) {
        return g_os.major >= 5;
    }
    return g_os.major > 4 || (g_os.major == 4 && g_os.minor >= 10);
}

/* Read the OS version once. */
void platform_init(void) {
    OSVERSIONINFOA vi;

    vi.dwOSVersionInfoSize = sizeof(vi);
    if (!GetVersionExA(&vi)) {
        return;
    }
    g_os.major = vi.dwMajorVersion;
    g_os.minor = vi.dwMinorVersion;
    g_os.build = vi.dwBuildNumber;
    g_os.platform_id = vi.dwPlatformId;
    g_os.is_nt = (vi.dwPlatformId == VER_PLATFORM_WIN32_NT);
}

/* Return the cached OS info. */
const struct ls_os_info* platform_os(void) {
    return &g_os;
}

/* Return 1 when the OS has multi monitor metrics. */
int platform_has_virtual_screen(void) {
    return shell_is_new();
}

/* Return 1 when CAPTUREBLT works. Layered windows arrived with NT 5, so the
   older display drivers get no such flag. */
int platform_has_captureblt(void) {
    return g_os.is_nt && g_os.major >= 5;
}

/* Return 1 when a screen blit straight into a DIB section works. The Win9x
   display drivers need a screen-compatible bitmap and GetDIBits. */
int platform_capture_via_dib(void) {
    return g_os.is_nt && g_os.major >= 5;
}

/* Return 1 when GetCursorInfo exists. The old user32.dll files have a
   name like that, but it is not this function. */
int platform_has_cursor_info(void) {
    return g_os.is_nt && g_os.major >= 5;
}

/* Return 1 when balloon tips exist. */
int platform_has_balloon(void) {
    if (g_os.is_nt) {
        return g_os.major >= 5;
    }
    return g_os.major == 4 && g_os.minor >= 90;
}
