/* Screen recorder. A timer grabs frames and writes them to an AVI file. */
#ifndef LS_RECORD_H
#define LS_RECORD_H

#include <windows.h>

#include "app/settings.h"

/* Timer id used by the recorder. */
#define LS_REC_TIMER 4

/* Start recording the whole screen. Return 1 on success. */
int record_start(HWND owner, struct ls_settings* s);

/* Stop and save. Safe to call when nothing is recorded. */
void record_stop(void);

/* Pause and resume keep the same file. */
void record_pause(void);
void record_resume(void);

/* Return 1 while a recording is open. */
int record_active(void);

/* Called from the main window on WM_TIMER. */
void record_tick(void);

/* Path of the last saved file, or an empty string. */
const char* record_last_path(void);

#endif
