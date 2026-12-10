/* Tray icon. */
#ifndef LS_TRAY_H
#define LS_TRAY_H

#include <windows.h>

/* Message sent to the main window from the tray icon. */
#define LS_WM_TRAY (WM_APP + 1)

/* Add the tray icon for this window. */
void tray_create(HWND hwnd);

/* Remove the tray icon. */
void tray_destroy(HWND hwnd);

#endif
