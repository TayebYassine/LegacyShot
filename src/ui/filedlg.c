/* Open dialog on top of comdlg32.dll. The DLL is loaded at run time. */
#include "ui/filedlg.h"

#include <commdlg.h>
#include <string.h>

#include <windows.h>

typedef BOOL(WINAPI* ls_get_open_name)(OPENFILENAMEA*);

/* Show the open dialog with comdlg32 loaded at run time. */
int filedlg_open(HWND owner, const char* title, const char* dir,
                 const char* filter, char* out, int size) {
    OPENFILENAMEA ofn;
    HMODULE lib;
    FARPROC proc;
    ls_get_open_name fn;

    lib = LoadLibraryA("comdlg32.dll");
    if (lib == NULL) {
        return 0;
    }
    proc = GetProcAddress(lib, "GetOpenFileNameA");
    if (proc == NULL) {
        FreeLibrary(lib);
        return 0;
    }
    fn = NULL;
    memcpy(&fn, &proc, sizeof(fn));

    memset(&ofn, 0, sizeof(ofn));
    /* 76 bytes: the size that Windows 95 and NT 4.0 expect. */
    ofn.lStructSize = 76;
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter;
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = out;
    ofn.nMaxFile = (DWORD)size;
    ofn.lpstrInitialDir = dir != NULL && dir[0] != 0 ? dir : NULL;
    ofn.lpstrTitle = title;
    ofn.Flags =
        OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;

    if (!fn(&ofn)) {
        FreeLibrary(lib);
        return 0;
    }
    FreeLibrary(lib);
    return 1;
}
