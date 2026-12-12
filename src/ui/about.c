/* About box. A message box keeps this small and works on every target. */
#include "ui/about.h"

#include <windows.h>

#include "version.h"

/* Show the About window. */
void about_show(HWND owner) {
    char text[600];

    wsprintfA(text,
              "LegacyShot %s\n\n"
              "Screenshot and screen recorder for old Windows.\n\n"
              "32-bit build: Windows 95, 98, ME, NT 4.0, 2000, XP\n"
              "64-bit build: Windows XP x64 Edition\n\n"
              "Free software under the GNU GPL v3. No warranty.",
              LS_VERSION);
    MessageBoxA(owner, text, "About LegacyShot", MB_OK | MB_ICONINFORMATION);
}
