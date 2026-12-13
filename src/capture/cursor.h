/* Draw the mouse cursor into a captured image. */
#ifndef LS_CURSOR_H
#define LS_CURSOR_H

#include "bitmap/image.h"

/* x and y are the screen coordinates of the image top left. */
void cursor_draw(struct ls_image* img, int x, int y);

#endif
