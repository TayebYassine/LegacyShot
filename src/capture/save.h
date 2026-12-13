/* Save a screenshot. */
#ifndef LS_SAVE_H
#define LS_SAVE_H

#include "bitmap/image.h"
#include "app/settings.h"

/* Write the image with a generated name. Return 1 on success.
   The full path goes to out_path when it is not NULL. */
int save_screenshot(const struct ls_image* img, const struct ls_settings* s,
                    char* out_path, int out_size);

#endif
