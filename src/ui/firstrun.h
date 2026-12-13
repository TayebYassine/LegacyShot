/* First run setup: ask for a performance profile, then save the settings. */
#ifndef LS_FIRSTRUN_H
#define LS_FIRSTRUN_H

#include <windows.h>

#include "app/settings.h"

/* Show the setup window. Return 1 when the user pressed Done. */
int firstrun_show(HWND owner, struct ls_settings* s);

#endif
