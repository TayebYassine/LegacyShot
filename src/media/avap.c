/* AVI audio reader. Only PCM streams play, through waveOut. */
#include "media/avap.h"

#include <stdlib.h>
#include <string.h>

#include <windows.h>

#include <mmsystem.h>

#define LS_AVAP_STEP 64
/* How far the sound may get from the picture before it jumps back. */
#define LS_AVAP_SLACK 400

/* Read a 32-bit little-endian value. */
static DWORD le32(const unsigned char* p) {
    return (DWORD)p[0] | ((DWORD)p[1] << 8) | ((DWORD)p[2] << 16) |
           ((DWORD)p[3] << 24);
}

/* Read bytes at a file position. */
static int rd_at(HANDLE file, DWORD pos, void* buf, DWORD len) {
    DWORD got;

    if (SetFilePointer(file, (LONG)pos, NULL, FILE_BEGIN) ==
        INVALID_SET_FILE_POINTER) {
        return 0;
    }
    got = 0;
    if (!ReadFile(file, buf, len, &got, NULL) || got != len) {
        return 0;
    }
    return 1;
}

/* Add one sound chunk to the list. */
static int add_chunk(struct ls_avap* a, DWORD off, DWORD size) {
    struct ls_avap_chunk* grown;
    int cap;

    if (size == 0) {
        return 1;
    }
    if (a->chunk_count >= a->chunk_cap) {
        cap = a->chunk_cap == 0 ? LS_AVAP_STEP : a->chunk_cap * 2;
        grown = (struct ls_avap_chunk*)malloc((unsigned long)cap *
                                              sizeof(struct ls_avap_chunk));
        if (grown == NULL) {
            return 0;
        }
        if (a->chunks != NULL) {
            memcpy(
                grown, a->chunks,
                (unsigned long)a->chunk_count * sizeof(struct ls_avap_chunk));
            free(a->chunks);
        }
        a->chunks = grown;
        a->chunk_cap = cap;
    }
    a->chunks[a->chunk_count].off = off;
    a->chunks[a->chunk_count].size = size;
    ++a->chunk_count;
    return 1;
}

/* Read one stream list. The audio one gives the sound format. */
static void parse_strl(struct ls_avap* a, DWORD from, DWORD to, int index) {
    unsigned char buf[1100];
    DWORD pos;
    DWORD size;
    int audio;

    audio = 0;
    pos = from;
    while (pos + 8 <= to) {
        if (!rd_at(a->file, pos, buf, 8)) {
            return;
        }
        size = le32(buf + 4);
        if (pos + 8 + size > to) {
            return;
        }
        if (memcmp(buf, "strh", 4) == 0 && size >= 56) {
            if (rd_at(a->file, pos + 8, buf, 56)) {
                audio = memcmp(buf, "auds", 4) == 0;
            }
        } else if (memcmp(buf, "strf", 4) == 0 && size >= 16 && size <= 1100) {
            if (audio && !a->has_audio && rd_at(a->file, pos + 8, buf, size)) {
                WAVEFORMATEX wfx;

                memset(&wfx, 0, sizeof(wfx));
                memcpy(&wfx, buf, 16);
                if (size >= 18) {
                    wfx.cbSize = (WORD)(buf[16] | (buf[17] << 8));
                }
                /* Only plain PCM can go to waveOut as it is. */
                if (wfx.wFormatTag == WAVE_FORMAT_PCM && wfx.nChannels >= 1 &&
                    wfx.nChannels <= 2 && wfx.nSamplesPerSec > 0 &&
                    wfx.nAvgBytesPerSec > 0 && wfx.nBlockAlign > 0 &&
                    (wfx.wBitsPerSample == 8 || wfx.wBitsPerSample == 16)) {
                    a->wfx = wfx;
                    a->audio_stream = index;
                    a->has_audio = 1;
                }
            }
        }
        pos += 8 + size + (size & 1);
    }
}

/* Walk the header and count the streams in order. */
static void parse_hdrl(struct ls_avap* a, DWORD from, DWORD to) {
    unsigned char buf[16];
    DWORD pos;
    DWORD size;
    int index;

    index = 0;
    pos = from;
    while (pos + 8 <= to) {
        if (!rd_at(a->file, pos, buf, 8)) {
            return;
        }
        size = le32(buf + 4);
        if (pos + 8 + size > to) {
            return;
        }
        if (memcmp(buf, "LIST", 4) == 0 && size >= 4) {
            if (rd_at(a->file, pos + 8, buf, 4) &&
                memcmp(buf, "strl", 4) == 0) {
                parse_strl(a, pos + 12, pos + 8 + size, index);
                ++index;
            }
        }
        pos += 8 + size + (size & 1);
    }
}

/* Collect the sound chunks from the movie list. */
static void parse_movi(struct ls_avap* a, DWORD from, DWORD to) {
    unsigned char buf[8];
    DWORD pos;
    DWORD size;
    int stream;

    pos = from;
    while (pos + 8 <= to) {
        if (!rd_at(a->file, pos, buf, 8)) {
            return;
        }
        if (memcmp(buf, "LIST", 4) == 0) {
            size = le32(buf + 4);
            pos += 12;
            continue;
        }
        size = le32(buf + 4);
        if (buf[0] >= '0' && buf[0] <= '9' && buf[1] >= '0' && buf[1] <= '9') {
            stream = (buf[0] - '0') * 10 + (buf[1] - '0');
            if (stream == a->audio_stream && (memcmp(buf + 2, "wb", 2) == 0 ||
                                              memcmp(buf + 2, "dc", 2) == 0)) {
                if (!add_chunk(a, pos + 8, size)) {
                    return;
                }
            }
        }
        pos += 8 + size + (size & 1);
    }
}

/* Find the sound format and the sound chunks in the file. */
static void scan_file(struct ls_avap* a) {
    unsigned char buf[12];
    DWORD pos;
    DWORD size;
    DWORD movi_start;
    DWORD movi_end;

    movi_start = 0;
    movi_end = 0;
    pos = 12;
    while (pos + 8 <= a->file_size) {
        if (!rd_at(a->file, pos, buf, 8)) {
            break;
        }
        size = le32(buf + 4);
        if (memcmp(buf, "LIST", 4) == 0 && size >= 4) {
            if (rd_at(a->file, pos + 8, buf, 4)) {
                if (memcmp(buf, "hdrl", 4) == 0) {
                    parse_hdrl(a, pos + 12, pos + 8 + size);
                } else if (memcmp(buf, "movi", 4) == 0) {
                    movi_start = pos + 12;
                    movi_end = pos + 8 + size;
                }
            }
        }
        if (size > a->file_size - pos) {
            break;
        }
        pos += 8 + size + (size & 1);
    }
    if (!a->has_audio || movi_start == 0) {
        a->has_audio = 0;
        return;
    }
    if (movi_end > a->file_size) {
        movi_end = a->file_size;
    }
    parse_movi(a, movi_start, movi_end);
    if (a->chunk_count == 0) {
        a->has_audio = 0;
    }
}

/* Clear the headers. The buffers stay for the next start. */
static void release_buffers(struct ls_avap* a) {
    int i;

    for (i = 0; i < LS_AVAP_BUFFERS; ++i) {
        if (a->hdr[i].dwFlags & WHDR_PREPARED) {
            waveOutUnprepareHeader(a->out, &a->hdr[i], sizeof(WAVEHDR));
        }
        memset(&a->hdr[i], 0, sizeof(WAVEHDR));
    }
    a->queued = 0;
}

/* Open waveOut and make the playback buffers. */
static int open_device(struct ls_avap* a) {
    int i;
    int bytes;

    bytes = (int)(a->bytes_per_sec / 10);
    if (bytes < 2048) {
        bytes = 2048;
    }
    if (bytes > 32768) {
        bytes = 32768;
    }
    bytes -= bytes % (int)a->wfx.nBlockAlign;
    if (bytes < (int)a->wfx.nBlockAlign) {
        return 0;
    }
    a->buf_bytes = bytes;
    if (waveOutOpen(&a->out, WAVE_MAPPER, &a->wfx, 0, 0, CALLBACK_NULL) !=
        MMSYSERR_NOERROR) {
        a->out = NULL;
        return 0;
    }
    for (i = 0; i < LS_AVAP_BUFFERS; ++i) {
        a->buf[i] = (unsigned char*)malloc((unsigned long)bytes);
        if (a->buf[i] == NULL) {
            return 0;
        }
    }
    avap_volume(a, a->volume);
    return 1;
}

/* Open a file and find its PCM sound stream. */
int avap_open(struct ls_avap* a, const char* path) {
    DWORD got;

    memset(a, 0, sizeof(*a));
    a->volume = 100;
    a->file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL,
                          OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (a->file == INVALID_HANDLE_VALUE) {
        a->file = NULL;
        return 0;
    }
    a->file_size = GetFileSize(a->file, NULL);
    scan_file(a);
    if (!a->has_audio) {
        avap_close(a);
        return 0;
    }
    a->bytes_per_sec = (long)a->wfx.nAvgBytesPerSec;
    got = 0;
    (void)got;
    if (!open_device(a)) {
        avap_close(a);
        return 0;
    }
    return 1;
}

/* Stop playback and drop the queued buffers. */
void avap_stop(struct ls_avap* a) {
    if (a->out != NULL) {
        waveOutReset(a->out);
        release_buffers(a);
    }
    a->playing = 0;
    a->queued = 0;
    a->fed = 0;
}

/* Stop, close the device and free all memory. */
void avap_close(struct ls_avap* a) {
    int i;

    avap_stop(a);
    if (a->out != NULL) {
        waveOutClose(a->out);
        a->out = NULL;
    }
    for (i = 0; i < LS_AVAP_BUFFERS; ++i) {
        free(a->buf[i]);
        a->buf[i] = NULL;
    }
    free(a->chunks);
    a->chunks = NULL;
    a->chunk_count = 0;
    a->chunk_cap = 0;
    if (a->file != NULL) {
        CloseHandle(a->file);
        a->file = NULL;
    }
    a->has_audio = 0;
}

/* Set the volume from 0 to 100. */
void avap_volume(struct ls_avap* a, int percent) {
    DWORD value;

    if (percent < 0) {
        percent = 0;
    }
    if (percent > 100) {
        percent = 100;
    }
    a->volume = percent;
    if (a->out == NULL) {
        return;
    }
    value = (DWORD)((long)percent * 0xFFFFL / 100L);
    waveOutSetVolume(a->out, MAKELONG((WORD)value, (WORD)value));
}

/* Move the read point to the byte for position ms. */
static void seek_ms(struct ls_avap* a, int ms) {
    DWORD target;
    DWORD left;
    int i;

    if (ms < 0) {
        ms = 0;
    }
    target = (DWORD)(ms / 1000) * (DWORD)a->bytes_per_sec +
             (DWORD)(ms % 1000) * (DWORD)a->bytes_per_sec / 1000UL;
    a->read_chunk = 0;
    a->read_off = 0;
    left = target;
    for (i = 0; i < a->chunk_count; ++i) {
        if (left < a->chunks[i].size) {
            a->read_chunk = i;
            a->read_off = left;
            return;
        }
        left -= a->chunks[i].size;
    }
    a->read_chunk = a->chunk_count;
    a->read_off = 0;
}

/* Copy len bytes from the file into dst. Return the number taken. */
static int fill(struct ls_avap* a, unsigned char* dst, int len) {
    int got;
    int n;

    got = 0;
    while (got < len && a->read_chunk < a->chunk_count) {
        struct ls_avap_chunk* c;

        c = &a->chunks[a->read_chunk];
        if (a->read_off >= c->size) {
            ++a->read_chunk;
            a->read_off = 0;
            continue;
        }
        n = (int)(c->size - a->read_off);
        if (n > len - got) {
            n = len - got;
        }
        if (!rd_at(a->file, c->off + a->read_off, dst + got, (DWORD)n)) {
            return got;
        }
        a->read_off += (DWORD)n;
        got += n;
    }
    return got;
}

/* Start playback at a position in milliseconds. */
void avap_start(struct ls_avap* a, int ms) {
    if (!a->has_audio || a->out == NULL) {
        return;
    }
    avap_stop(a);
    seek_ms(a, ms);
    a->start_ms = ms;
    a->playing = 1;
}

/* Drop the buffers that are done and count what still waits. */
static void clear_done(struct ls_avap* a) {
    int i;

    a->queued = 0;
    for (i = 0; i < LS_AVAP_BUFFERS; ++i) {
        if ((a->hdr[i].dwFlags & WHDR_PREPARED) == 0) {
            continue;
        }
        if ((a->hdr[i].dwFlags & WHDR_DONE) != 0) {
            waveOutUnprepareHeader(a->out, &a->hdr[i], sizeof(WAVEHDR));
            memset(&a->hdr[i], 0, sizeof(WAVEHDR));
            continue;
        }
        a->queued += (long)a->hdr[i].dwBufferLength;
    }
}

/* Keep the sound queue near the video time. */
void avap_pump(struct ls_avap* a, int video_ms) {
    int ahead;
    int clock;
    int i;
    int n;
    long played;

    if (!a->has_audio || !a->playing || a->out == NULL) {
        return;
    }
    clear_done(a);
    played = a->fed - a->queued;
    if (played < 0) {
        played = 0;
    }
    clock = a->start_ms + (int)(played * 1000L / a->bytes_per_sec);
    if (clock < video_ms - LS_AVAP_SLACK || clock > video_ms + LS_AVAP_SLACK) {
        avap_start(a, video_ms);
        return;
    }
    ahead = (int)(a->bytes_per_sec / 5);
    while (a->queued < (long)ahead) {
        for (i = 0; i < LS_AVAP_BUFFERS; ++i) {
            if ((a->hdr[i].dwFlags & WHDR_PREPARED) == 0) {
                break;
            }
        }
        if (i >= LS_AVAP_BUFFERS) {
            return;
        }
        n = fill(a, a->buf[i], a->buf_bytes);
        if (n <= 0) {
            return;
        }
        a->hdr[i].lpData = (LPSTR)a->buf[i];
        a->hdr[i].dwBufferLength = (DWORD)n;
        if (waveOutPrepareHeader(a->out, &a->hdr[i], sizeof(WAVEHDR)) !=
            MMSYSERR_NOERROR) {
            memset(&a->hdr[i], 0, sizeof(WAVEHDR));
            return;
        }
        if (waveOutWrite(a->out, &a->hdr[i], sizeof(WAVEHDR)) !=
            MMSYSERR_NOERROR) {
            waveOutUnprepareHeader(a->out, &a->hdr[i], sizeof(WAVEHDR));
            memset(&a->hdr[i], 0, sizeof(WAVEHDR));
            return;
        }
        a->queued += (long)n;
        a->fed += (long)n;
    }
}
