/* Write a file with the Win32 API. */
#include "util/fileio.h"

#include <windows.h>

int file_write_all(const char* path, const void* data,
                   unsigned long long size) {
    HANDLE file;
    DWORD written;
    const unsigned char* p;
    unsigned long long left;
    DWORD chunk;
    int ok;

    file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return 0;
    }
    p = (const unsigned char*)data;
    left = size;
    ok = 1;
    while (left > 0) {
        chunk = left > 0x10000000ULL ? 0x10000000UL : (DWORD)left;
        written = 0;
        if (!WriteFile(file, p, chunk, &written, NULL) || written != chunk) {
            ok = 0;
            break;
        }
        p += chunk;
        left -= chunk;
    }
    CloseHandle(file);
    if (!ok) {
        DeleteFileA(path);
    }
    return ok;
}
