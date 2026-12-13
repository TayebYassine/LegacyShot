/* AVI audio reader and waveOut player for the video player. */
#ifndef LS_AVAP_H
#define LS_AVAP_H

#include <windows.h>

#define LS_AVAP_BUFFERS 8

struct ls_avap_chunk {
    DWORD off;
    DWORD size;
};

struct ls_avap {
    HANDLE file;
    DWORD file_size;
    int has_audio;
    WAVEFORMATEX wfx;
    long bytes_per_sec;
    int audio_stream;

    struct ls_avap_chunk* chunks;
    int chunk_count;
    int chunk_cap;

    /* Where the next byte comes from. */
    int read_chunk;
    DWORD read_off;

    /* waveOut state. */
    HWAVEOUT out;
    WAVEHDR hdr[LS_AVAP_BUFFERS];
    unsigned char* buf[LS_AVAP_BUFFERS];
    int buf_bytes;
    int playing;
    long queued;
    long fed;
    int start_ms;
    int volume;
};

/* Open a file and look for a PCM sound stream. Return 1 when it has one. */
int avap_open(struct ls_avap* a, const char* path);

/* Stop the sound, close the device and free the memory. */
void avap_close(struct ls_avap* a);

/* Volume from 0 to 100. */
void avap_volume(struct ls_avap* a, int percent);

/* Play from position ms. */
void avap_start(struct ls_avap* a, int ms);

/* Stop and drop the queued sound. */
void avap_stop(struct ls_avap* a);

/* Feed the queue, and keep it near the video time in ms. */
void avap_pump(struct ls_avap* a, int video_ms);

#endif
