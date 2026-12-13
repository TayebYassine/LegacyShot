/* Clipboard helpers. ANSI text and DIB only, so all versions work. */
#ifndef LS_CLIPBOARD_H
#define LS_CLIPBOARD_H

#include <windows.h>

#include "bitmap/image.h"

/* Return 1 on success. */
int clipboard_set_text(HWND owner, const char* text);
int clipboard_set_dib(HWND owner, const struct ls_image* img);

#endif
