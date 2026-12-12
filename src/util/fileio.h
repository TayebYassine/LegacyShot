/* Write a file with the Win32 API. */
#ifndef LS_FILEIO_H
#define LS_FILEIO_H

/* Return 1 on success. */
int file_write_all(const char* path, const void* data, unsigned long long size);

/* Read a whole file into new memory. Free it with free(). Return NULL on
   error. */
unsigned char* file_read_all(const char* path, unsigned long long* size);

#endif
