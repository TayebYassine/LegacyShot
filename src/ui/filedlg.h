/* Open dialog. comdlg32 is loaded at run time. */
#ifndef LS_FILEDLG_H
#define LS_FILEDLG_H

#include <windows.h>

/* Ask for one file. filter uses the usual double zero format.
   Return 1 and fill out when the user picks a file. */
int filedlg_open(HWND owner, const char* title, const char* dir,
                 const char* filter, char* out, int size);

#endif
