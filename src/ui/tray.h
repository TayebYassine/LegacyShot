/* Tray icon. */
#ifndef LS_TRAY_H
#define LS_TRAY_H

#include <windows.h>

/* Message sent to the main window from the tray icon. */
#define LS_WM_TRAY (WM_APP + 1)

/* Sent in the low word of lparam when the user clicks the balloon. */
#define LS_NIN_BALLOONUSERCLICK (0x0400 + 5)

/* Add the tray icon for this window. Call it again after a shell restart. */
void tray_create(HWND hwnd);

/* Return 1 if this message is "TaskbarCreated". */
int tray_is_taskbar_message(UINT msg);

/* Show a balloon tip. target is the file to select when the user clicks the
   balloon, or NULL. Systems without balloon tips ignore it. */
void tray_balloon(HWND hwnd, const char* text, const char* target);

/* The file of the last balloon, or an empty string. */
const char* tray_balloon_target(void);

/* Change the icon and tooltip for the recording state. */
void tray_set_recording(HWND hwnd, int on);

/* Remove the tray icon. */
void tray_destroy(HWND hwnd);

#endif
