/* Write a file with the Win32 API. */
#include "util/fileio.h"

#include <stdlib.h>

#include <windows.h>

/* Read a whole file into new memory. */
unsigned char* file_read_all(const char* path, unsigned long long* size) {
    HANDLE file;
    DWORD low;
    DWORD high;
    unsigned long long total;
    unsigned char* data;
    unsigned char* p;
    DWORD chunk;
    DWORD got;

    *size = 0;
    file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return NULL;
    }
    low = GetFileSize(file, &high);
    if (low == 0xFFFFFFFFUL && high == 0) {
        CloseHandle(file);
        return NULL;
    }
    total = ((unsigned long long)high << 32) | (unsigned long long)low;
    if (total == 0 || total > 0x04000000ULL) {
        CloseHandle(file);
        return NULL;
    }
    data = (unsigned char*)malloc((unsigned long)total);
    if (data == NULL) {
        CloseHandle(file);
        return NULL;
    }
    p = data;
    while (total > 0) {
        chunk = total > 0x10000ULL ? 0x10000UL : (DWORD)total;
        got = 0;
        if (!ReadFile(file, p, chunk, &got, NULL) || got == 0) {
            free(data);
            CloseHandle(file);
            return NULL;
        }
        p += got;
        total -= got;
    }
    CloseHandle(file);
    *size = (unsigned long long)(p - data);
    return data;
}

/* Write a whole file. */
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
