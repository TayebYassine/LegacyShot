/* Preferences dialog. */
#ifndef LS_PREFS_H
#define LS_PREFS_H

#include <windows.h>

#include "core/settings.h"

/* Show the modal dialog. Changes are saved on Apply. */
void prefs_show(HWND owner, struct ls_settings* s);

#endif
