/* Sound capture with waveIn. It takes the system sound or a microphone.
   The driver fills small buffers. We copy them into one ring buffer, so
   the recorder can take the sound once per video frame. */
#include "media/audio.h"

#include <stdlib.h>
#include <string.h>

#include <windows.h>

#include <mmsystem.h>

#define LS_AUD_BUFFERS 8
#define LS_AUD_SECONDS 4

static HWAVEIN g_in;
static WAVEFORMATEX g_wfx;
static WAVEHDR g_hdr[LS_AUD_BUFFERS];
static unsigned char* g_buf[LS_AUD_BUFFERS];
static int g_buf_bytes;
static int g_open;

static unsigned char* g_ring;
static DWORD g_ring_cap;
static DWORD g_ring_head;
static DWORD g_ring_tail;
static DWORD g_ring_len;

/* Names of the inputs that carry the sound of the computer itself.
   "Stereo Mix" is the usual name. Old drivers use other names. */
static const char* g_want[5] = {"stereo mix", "what u hear", "wave out",
                                "loopback", "mono mix"};

/* First choice is CD quality. Old drivers fall back to lower rates. */
static const WAVEFORMATEX g_tries[3] = {
    {WAVE_FORMAT_PCM, 2, 44100, 176400, 4, 16, 0},
    {WAVE_FORMAT_PCM, 2, 22050, 88200, 4, 16, 0},
    {WAVE_FORMAT_PCM, 1, 11025, 22050, 2, 16, 0}};

/* Compare the text with part in lower case. */
static int name_has(const char* text, const char* part) {
    int i;
    int j;
    char c;

    for (i = 0; text[i] != 0; ++i) {
        for (j = 0; part[j] != 0; ++j) {
            c = text[i + j];
            if (c >= 'A' && c <= 'Z') {
                c = (char)(c - 'A' + 'a');
            }
            if (c != part[j]) {
                break;
            }
        }
        if (part[j] == 0) {
            return 1;
        }
    }
    return 0;
}

/* Find the input that carries the system sound. Fall back to the default input.
 */
static UINT pick_device(void) {
    WAVEINCAPSA caps;
    UINT count;
    UINT i;
    int k;

    count = waveInGetNumDevs();
    for (k = 0; k < 5; ++k) {
        for (i = 0; i < count; ++i) {
            if (waveInGetDevCapsA(i, &caps, sizeof(caps)) != MMSYSERR_NOERROR) {
                continue;
            }
            if (name_has(caps.szPname, g_want[k])) {
                return i;
            }
        }
    }
    return WAVE_MAPPER;
}

/* Add bytes to the ring buffer. Old bytes are dropped when it is full. */
static void ring_put(const unsigned char* p, DWORD n) {
    DWORD first;

    if (n == 0 || g_ring == NULL) {
        return;
    }
    if (n > g_ring_cap) {
        p += n - g_ring_cap;
        n = g_ring_cap;
    }
    if (g_ring_len + n > g_ring_cap) {
        DWORD drop;

        drop = g_ring_len + n - g_ring_cap;
        g_ring_tail = (g_ring_tail + drop) % g_ring_cap;
        g_ring_len -= drop;
    }
    first = g_ring_cap - g_ring_head;
    if (first > n) {
        first = n;
    }
    memcpy(g_ring + g_ring_head, p, first);
    if (n > first) {
        memcpy(g_ring, p + first, n - first);
    }
    g_ring_head = (g_ring_head + n) % g_ring_cap;
    g_ring_len += n;
}

/* Take bytes from the ring buffer. */
static DWORD ring_get(unsigned char* dst, DWORD want) {
    DWORD first;

    if (want > g_ring_len) {
        want = g_ring_len;
    }
    if (want == 0) {
        return 0;
    }
    first = g_ring_cap - g_ring_tail;
    if (first > want) {
        first = want;
    }
    memcpy(dst, g_ring + g_ring_tail, first);
    if (want > first) {
        memcpy(dst + first, g_ring, want - first);
    }
    g_ring_tail = (g_ring_tail + want) % g_ring_cap;
    g_ring_len -= want;
    return want;
}

/* Take the full buffers from the driver and give them back. */
static void collect(void) {
    WAVEHDR* h;
    int i;
    int again;
    int pass;

    if (!g_open || g_in == NULL) {
        return;
    }
    again = 1;
    for (pass = 0; pass < 2 && again; ++pass) {
        again = 0;
        for (i = 0; i < LS_AUD_BUFFERS; ++i) {
            h = &g_hdr[i];
            if ((h->dwFlags & WHDR_PREPARED) == 0) {
                continue;
            }
            if ((h->dwFlags & WHDR_DONE) == 0) {
                continue;
            }
            ring_put((const unsigned char*)h->lpData, h->dwBytesRecorded);
            h->dwBytesRecorded = 0;
            if (waveInAddBuffer(g_in, h, sizeof(WAVEHDR)) == MMSYSERR_NOERROR) {
                again = 1;
            }
        }
    }
}

/* Reset the device, free the buffers and the ring. */
static void close_device(void) {
    int i;

    if (g_in != NULL) {
        waveInReset(g_in);
        for (i = 0; i < LS_AUD_BUFFERS; ++i) {
            if ((g_hdr[i].dwFlags & WHDR_PREPARED) != 0) {
                waveInUnprepareHeader(g_in, &g_hdr[i], sizeof(WAVEHDR));
            }
        }
        waveInClose(g_in);
        g_in = NULL;
    }
    for (i = 0; i < LS_AUD_BUFFERS; ++i) {
        if (g_buf[i] != NULL) {
            free(g_buf[i]);
            g_buf[i] = NULL;
        }
        memset(&g_hdr[i], 0, sizeof(WAVEHDR));
    }
    if (g_ring != NULL) {
        free(g_ring);
        g_ring = NULL;
    }
    g_ring_cap = 0;
    g_ring_head = 0;
    g_ring_tail = 0;
    g_ring_len = 0;
    g_buf_bytes = 0;
    g_open = 0;
}

/* Open the sound input and start capture. Return 1 on success. */
int audio_start(void) {
    HWAVEIN in;
    UINT dev;
    int i;
    int ok;

    if (g_open) {
        return 1;
    }
    dev = pick_device();
    in = NULL;
    ok = 0;
    for (i = 0; i < 3; ++i) {
        if (waveInOpen(&in, dev, &g_tries[i], 0, 0, CALLBACK_NULL) ==
            MMSYSERR_NOERROR) {
            g_wfx = g_tries[i];
            ok = 1;
            break;
        }
    }
    if (!ok) {
        return 0;
    }
    g_in = in;

    g_buf_bytes = (int)(g_wfx.nAvgBytesPerSec / 20);
    if (g_buf_bytes < 1024) {
        g_buf_bytes = 1024;
    }
    g_buf_bytes -= g_buf_bytes % (int)g_wfx.nBlockAlign;
    g_ring_cap = (DWORD)g_wfx.nAvgBytesPerSec * LS_AUD_SECONDS;
    g_ring = (unsigned char*)malloc(g_ring_cap);
    if (g_ring == NULL) {
        close_device();
        return 0;
    }
    g_ring_head = 0;
    g_ring_tail = 0;
    g_ring_len = 0;

    for (i = 0; i < LS_AUD_BUFFERS; ++i) {
        memset(&g_hdr[i], 0, sizeof(WAVEHDR));
        g_buf[i] = (unsigned char*)malloc((unsigned long)g_buf_bytes);
        if (g_buf[i] == NULL) {
            close_device();
            return 0;
        }
        g_hdr[i].lpData = (LPSTR)g_buf[i];
        g_hdr[i].dwBufferLength = (DWORD)g_buf_bytes;
        if (waveInPrepareHeader(g_in, &g_hdr[i], sizeof(WAVEHDR)) !=
            MMSYSERR_NOERROR) {
            close_device();
            return 0;
        }
        if (waveInAddBuffer(g_in, &g_hdr[i], sizeof(WAVEHDR)) !=
            MMSYSERR_NOERROR) {
            close_device();
            return 0;
        }
    }
    if (waveInStart(g_in) != MMSYSERR_NOERROR) {
        close_device();
        return 0;
    }
    g_open = 1;
    return 1;
}

/* Stop capture and free the device. */
void audio_stop(void) {
    close_device();
}

/* Return 1 while the sound device is open. */
int audio_on(void) {
    return g_open;
}

/* Return the sound format in use, or NULL. */
const WAVEFORMATEX* audio_format(void) {
    if (!g_open) {
        return NULL;
    }
    return &g_wfx;
}

/* Count the sound bytes that wait to be taken. */
int audio_pending(void) {
    collect();
    return (int)g_ring_len;
}

/* Copy up to len bytes of sound into dst. */
int audio_read(void* dst, int len) {
    if (!g_open || dst == NULL || len <= 0) {
        return 0;
    }
    collect();
    return (int)ring_get((unsigned char*)dst, (DWORD)len);
}

/* Drop the sound that waits. */
void audio_flush(void) {
    collect();
    g_ring_head = 0;
    g_ring_tail = 0;
    g_ring_len = 0;
}
