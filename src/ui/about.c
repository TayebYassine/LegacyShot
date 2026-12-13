/* About box. A message box keeps this small and works on every target. */
#include "ui/about.h"

#include <windows.h>

#include "version.h"

/* Show the About window. */
void about_show(HWND owner) {
    char text[600];

    wsprintfA(
        text,
        "LegacyShot is a free screenshot and screen recorder for Windows 95, "
        "98, ME, NT 4.0, 2000, and XP.\n\n"
        "Free software under the GNU GPL v3. No warranty.\n\n"
        "Not an official product from Microsoft, nor approved by Microsoft.");
    MessageBoxA(owner, text, "About LegacyShot " LS_VERSION,
                MB_OK | MB_ICONINFORMATION);
}
