/* Global hotkeys. */
#ifndef LS_HOTKEYS_H
#define LS_HOTKEYS_H

#include <windows.h>

#define LS_HOTKEY_COUNT 7

/* Action index to command id and name. */
UINT hotkey_command(int index);
const char* hotkey_name(int index);

/* Default keys: Ctrl+Shift+F1 to F7. */
void hotkey_defaults(DWORD* keys);

/* Register and unregister on the main window. Return 1 if all keys work.
   failed_mask gets one bit per action that could not be registered. */
int hotkeys_register_all(HWND hwnd, const DWORD* keys, DWORD* failed_mask);
void hotkeys_unregister_all(HWND hwnd);

/* Write a key as text, for example "Ctrl+Shift+F1". */
void hotkey_text(DWORD key, char* buf, int size);

/* Pack and unpack the hotkey control format. */
DWORD hotkey_from_control(LPARAM value);
LPARAM hotkey_to_control(DWORD key);

#endif
