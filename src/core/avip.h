/* AVI reader and frame drawer for the player. */
#ifndef LS_AVIP_H
#define LS_AVIP_H

#include <windows.h>

struct ls_avip_frame {
    DWORD off;
    DWORD size;
};

struct ls_avip {
    HANDLE file;
    DWORD file_size;
    int width;
    int height;
    int fps;
    int frames;
    int cur;
    DWORD max_frame;
    unsigned char fmt[sizeof(BITMAPINFOHEADER) + 1024];
    DWORD fmt_size;
    struct ls_avip_frame* index;
    int index_cap;
    unsigned char* data;
    DWORD data_cap;
};

/* Open an AVI file and read its index. Return 1 on success. */
int avip_open(struct ls_avip* a, const char* path);

/* Close the file and free the buffers. */
void avip_close(struct ls_avip* a);

/* Read frame number into the frame buffer. Return 1 on success. */
int avip_read(struct ls_avip* a, int frame);

/* Draw the frame in the buffer. Return 1 on success. */
int avip_draw(struct ls_avip* a, HDC hdc, int x, int y, int w, int h);

#endif
