/* File and folder helpers. */
#include "util/paths.h"

#include <objbase.h>
#include <shlobj.h>
#include <windows.h>

#ifndef CSIDL_DESKTOPDIRECTORY
#define CSIDL_DESKTOPDIRECTORY 0x0010
#endif

/* Return the Desktop folder of the user. */
int paths_desktop(char* buf, int size) {
    LPITEMIDLIST pidl;
    char path[260];

    pidl = NULL;
    if (SHGetSpecialFolderLocation(NULL, CSIDL_DESKTOPDIRECTORY, &pidl) !=
        S_OK) {
        return 0;
    }
    if (pidl == NULL) {
        return 0;
    }
    path[0] = 0;
    if (!SHGetPathFromIDListA(pidl, path)) {
        CoTaskMemFree(pidl);
        return 0;
    }
    CoTaskMemFree(pidl);
    lstrcpynA(buf, path, size);
    return 1;
}

/* Join a folder and a name with a backslash. */
int paths_join(char* out, int size, const char* dir, const char* name) {
    int len;

    if (dir == NULL || dir[0] == 0) {
        if (lstrlenA(name) >= size) {
            return 0;
        }
        lstrcpynA(out, name, size);
        return 1;
    }
    if (lstrlenA(dir) + lstrlenA(name) + 2 > size) {
        return 0;
    }
    lstrcpynA(out, dir, size);
    len = lstrlenA(out);
    if (len > 0 && out[len - 1] != '\\') {
        out[len] = '\\';
        out[len + 1] = 0;
    }
    lstrcatA(out, name);
    return 1;
}

/* Return 1 if the path exists. */
int paths_exists(const char* path) {
    DWORD attr;

    attr = GetFileAttributesA(path);
    if (attr == 0xFFFFFFFF) {
        return 0;
    }
    return 1;
}
