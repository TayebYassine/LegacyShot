/* Write a file with the Win32 API. */
#ifndef LS_FILEIO_H
#define LS_FILEIO_H

/* Return 1 on success. */
int file_write_all(const char* path, const void* data, unsigned long long size);

#endif
