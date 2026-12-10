/* File and folder helpers. */
#ifndef LS_PATHS_H
#define LS_PATHS_H

/* Desktop folder into buf. Return 1 on success. */
int paths_desktop(char* buf, int size);

/* Join a folder and a file name. Return 1 on success. */
int paths_join(char* out, int size, const char* dir, const char* name);

/* Return 1 if the file exists. */
int paths_exists(const char* path);

#endif
