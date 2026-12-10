/* Runtime OS detection. No version is hard-coded in the app. */
#include "platform/platform.h"

static struct ls_os_info g_os;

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

const struct ls_os_info* platform_os(void) {
    return &g_os;
}
