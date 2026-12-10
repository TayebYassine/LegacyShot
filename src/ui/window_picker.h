/* Small modal dialog with a window list. */
#ifndef LS_WINDOW_PICKER_H
#define LS_WINDOW_PICKER_H

#include <windows.h>

/* Return 1 and the chosen window, or 0 if the user cancelled. */
int pick_window(HWND owner, HWND* out);

#endif
