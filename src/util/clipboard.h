/* Clipboard helpers. ANSI text, file list and DIB only, so all versions
   work. */
#ifndef LS_CLIPBOARD_H
#define LS_CLIPBOARD_H

#include <windows.h>

#include "bitmap/image.h"

/* Return 1 on success. */
int clipboard_set_text(HWND owner, const char* text);
int clipboard_set_dib(HWND owner, const struct ls_image* img);
/* Put one file on the clipboard, so it can be pasted into a folder. */
int clipboard_set_file(HWND owner, const char* path);

#endif
