/* Picture viewer window. */
#ifndef LS_VIEWER_H
#define LS_VIEWER_H

#include <windows.h>

/* Show the viewer with one picture. The buttons move through the other
   pictures in the same folder. */
void viewer_show(HWND owner, const char* path);

#endif
