/* AVI 1.0 writer. Frames go to the file as they come. */
#ifndef LS_AVI_H
#define LS_AVI_H

#include <windows.h>

struct ls_avi {
    HANDLE file;
    int width;
    int height;
    int fps;
    DWORD fourcc;
    int compressed;
    int failed;

    DWORD riff_pos;
    DWORD hdrl_pos;
    DWORD avih_pos;
    DWORD strl_pos;
    DWORD strh_pos;
    DWORD movi_pos;
    DWORD movi_start;
    DWORD movi_bytes;
    DWORD data_bytes;
    DWORD max_chunk;
    DWORD split_bytes;
    int frames;

    /* Sound stream. Only when the file has one. */
    int has_audio;
    WAVEFORMATEX wfx;
    DWORD astrl_pos;
    DWORD astrh_pos;
    DWORD audio_bytes;
    DWORD max_audio_chunk;

    unsigned char* index;
    DWORD index_len;
    DWORD index_cap;
};

/* Create a new file. fmt has the frame format, pal the palette bytes
   (0 when there is no palette). split_bytes is the size limit for one
   file; 0 means no limit. Return 1 on success. */
int avi_open(struct ls_avi* a, const char* path, int w, int h, int fps,
             DWORD fourcc, const BITMAPINFOHEADER* fmt, const void* pal,
             int pal_bytes, DWORD split_bytes, const WAVEFORMATEX* wf);

/* Add one frame. Return 0 on success, 1 when the file must be split
   first, and -1 on error. */
int avi_frame(struct ls_avi* a, const void* data, DWORD len, int keyframe);

/* Add one piece of sound. Return 0 on success and -1 on error. */
int avi_audio(struct ls_avi* a, const void* data, DWORD len);

/* Write the index and patch the header sizes. Return 1 on success. */
int avi_close(struct ls_avi* a);

#endif
