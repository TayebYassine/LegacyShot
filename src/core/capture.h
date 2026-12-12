/* Screenshot capture. */
#ifndef LS_CAPTURE_H
#define LS_CAPTURE_H

#include <windows.h>

#include "core/image.h"

/* Whole screen, or the virtual screen when the OS has it. */
int capture_full_screen(struct ls_image* img);

/* Draw the mouse cursor into the images when set. */
void capture_set_include_cursor(int on);

/* Drag a rectangle on a topmost overlay. Return 1 on success. */
int capture_region(struct ls_image* img);

/* Pick a window, then capture its rectangle. Return 1 on success. */
int capture_window(HWND owner, struct ls_image* img);

/* Repeat the last capture. Return 1 on success. */
int capture_last(struct ls_image* img);

/* Return 1 when there is a capture to repeat. */
int capture_has_last(void);

#endif
