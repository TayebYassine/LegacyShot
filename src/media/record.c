/* Screen recorder. Grabs the whole screen on a timer and writes AVI files. */
#include "media/record.h"

#include <stdlib.h>
#include <string.h>

#include <windows.h>

#include <shellapi.h>

#include "media/audio.h"
#include "media/avi.h"
#include "capture/capture.h"
#include "media/codec.h"
#include "capture/cursor.h"
#include "bitmap/image.h"
#include "app/state.h"
#include "ui/tray.h"
#include "platform/platform.h"
#include "util/clipboard.h"
#include "util/paths.h"

#define LS_REC_PATH 400
#define LS_REC_NAME 80
#define LS_KEY_SECONDS 2
#define LS_AVI_KEYFLAG 0x10

static struct ls_settings* g_s;
static HWND g_owner;
static int g_active;
static int g_paused;
static int g_part;
static int g_frame;
static int g_saved_frames;
static int g_bad_frames;
static DWORD g_next;
static DWORD g_interval;
static int g_width;
static int g_height;
static int g_source_w;
static int g_source_h;
static char g_base[LS_REC_NAME];
static char g_folder[LS_FOLDER_MAX];
static char g_last_path[LS_REC_PATH];

static struct ls_avi g_avi;
static unsigned char g_fmt[sizeof(BITMAPINFOHEADER) + 1024];
static DWORD g_fmt_pal;
static void* g_hic;
static DWORD g_out_cap;
static unsigned char* g_out;
static unsigned char* g_frame_buf;
static DWORD g_frame_cap;

/* Read the width and height of the screen. */
static void screen_size(int* w, int* h) {
    if (platform_has_virtual_screen()) {
        *w = GetSystemMetrics(78);
        *h = GetSystemMetrics(79);
    } else {
        *w = GetSystemMetrics(SM_CXSCREEN);
        *h = GetSystemMetrics(SM_CYSCREEN);
    }
}

/* Make a DIB section for a scaled frame. */
static int alloc_dib(struct ls_image* img, int w, int h) {
    BITMAPINFO bi;
    HDC screen;
    HBITMAP bmp;
    HDC mem;
    HGDIOBJ old;
    void* bits;

    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 24;
    bi.bmiHeader.biCompression = BI_RGB;

    screen = GetDC(NULL);
    if (screen == NULL) {
        return 0;
    }
    bits = NULL;
    bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (bmp == NULL) {
        ReleaseDC(NULL, screen);
        return 0;
    }
    mem = CreateCompatibleDC(screen);
    if (mem == NULL) {
        DeleteObject(bmp);
        ReleaseDC(NULL, screen);
        return 0;
    }
    old = SelectObject(mem, bmp);
    if (old == NULL) {
        DeleteDC(mem);
        DeleteObject(bmp);
        ReleaseDC(NULL, screen);
        return 0;
    }
    ReleaseDC(NULL, screen);
    img->bmp = bmp;
    img->dc = mem;
    img->bits = bits;
    img->width = w;
    img->height = h;
    img->stride = ((w * 3) + 3) & ~3;
    return 1;
}

/* Images are top-down. AVI frames are bottom-up. Copy the rows. */
static unsigned char* flip_frame(const struct ls_image* img, DWORD* len) {
    DWORD need;
    DWORD stride;
    int y;
    unsigned char* src;

    stride = (DWORD)img->stride;
    need = stride * (DWORD)img->height;
    if (need > g_frame_cap) {
        unsigned char* grown;

        grown = (unsigned char*)malloc(need);
        if (grown == NULL) {
            return NULL;
        }
        if (g_frame_buf != NULL) {
            free(g_frame_buf);
        }
        g_frame_buf = grown;
        g_frame_cap = need;
    }
    src = (unsigned char*)img->bits;
    for (y = 0; y < img->height; ++y) {
        memcpy(g_frame_buf + (DWORD)y * stride,
               src + (DWORD)(img->height - 1 - y) * stride, stride);
    }
    *len = need;
    return g_frame_buf;
}

/* Build the file name from the date and time. */
static void build_name(void) {
    SYSTEMTIME st;

    GetLocalTime(&st);
    wsprintfA(g_base, "%04d-%02d-%02d_%02d-%02d-%02d", (int)st.wYear,
              (int)st.wMonth, (int)st.wDay, (int)st.wHour, (int)st.wMinute,
              (int)st.wSecond);
}

/* Create the next AVI file. */
static int open_file(void) {
    char name[LS_REC_NAME + 16];
    char path[LS_REC_PATH];
    DWORD fourcc;
    BITMAPINFOHEADER* fmt;

    if (g_part <= 1) {
        wsprintfA(name, "%s.avi", g_base);
    } else {
        wsprintfA(name, "%s-%d.avi", g_base, g_part);
    }
    if (!paths_join(path, (int)sizeof(path), g_folder, name)) {
        return 0;
    }
    fmt = (BITMAPINFOHEADER*)g_fmt;
    fourcc = g_hic != NULL ? fmt->biCompression : 0x20424944UL;
    lstrcpynA(g_last_path, path, LS_REC_PATH);
    if (!avi_open(&g_avi, path, g_width, g_height, g_s->rec_fps, fourcc, fmt,
                  g_fmt + sizeof(BITMAPINFOHEADER), (int)g_fmt_pal,
                  (DWORD)g_s->rec_split_mb * 1024UL * 1024UL,
                  audio_on() ? audio_format() : NULL)) {
        return 0;
    }
    return 1;
}

/* Open the record folder in Explorer. */
static void open_record_folder(void) {
    if (g_folder[0] == 0) {
        return;
    }
    ShellExecuteA(NULL, "open", g_folder, NULL, NULL, SW_SHOWNORMAL);
}

/* Close the AVI file and write its index. */
static void close_file(void) {
    avi_close(&g_avi);
}

/* Free the frame and output buffers. */
static void free_buffers(void) {
    if (g_out != NULL) {
        free(g_out);
        g_out = NULL;
    }
    if (g_frame_buf != NULL) {
        free(g_frame_buf);
        g_frame_buf = NULL;
    }
    g_frame_cap = 0;
}

/* Open the video codec and set the frame format. */
static int start_codec(void) {
    BITMAPINFOHEADER in;
    BITMAPINFOHEADER* fmt;

    memset(&in, 0, sizeof(in));
    in.biSize = sizeof(BITMAPINFOHEADER);
    in.biWidth = g_width;
    in.biHeight = g_height;
    in.biPlanes = 1;
    in.biBitCount = 24;
    in.biCompression = BI_RGB;
    in.biSizeImage = (DWORD)g_width * 3 * (DWORD)g_height;

    g_hic = NULL;
    memset(g_fmt, 0, sizeof(g_fmt));
    memcpy(g_fmt, &in, sizeof(in));
    g_fmt_pal = 0;

    if (g_s->rec_codec > 0) {
        if (!codec_begin(g_s->rec_codec - 1, &in, g_fmt, &g_out_cap, &g_hic)) {
            g_hic = NULL;
            return 0;
        }
    }
    fmt = (BITMAPINFOHEADER*)g_fmt;
    if (g_hic != NULL) {
        if (fmt->biBitCount <= 8) {
            g_fmt_pal = (fmt->biClrUsed != 0 ? fmt->biClrUsed : 256UL) * 4UL;
        }
        if (g_out_cap == 0) {
            g_out_cap = (DWORD)g_width * (DWORD)g_height * 4UL + 65536UL;
        }
        g_out = (unsigned char*)malloc(g_out_cap);
        if (g_out == NULL) {
            codec_end(g_hic);
            g_hic = NULL;
            return 0;
        }
    } else {
        g_out = NULL;
        g_out_cap = 0;
    }
    return 1;
}

/* Show a message box with our title. */
static void report(const char* text, UINT icon) {
    MessageBoxA(g_owner, text, "LegacyShot", MB_OK | icon);
}

/* Start a recording. */
int record_start(HWND owner, struct ls_settings* s) {
    int ok;

    if (g_active) {
        return 1;
    }
    g_s = s;
    g_owner = owner;
    g_folder[0] = 0;
    if (s->rec_folder[0] != 0) {
        lstrcpynA(g_folder, s->rec_folder, LS_FOLDER_MAX);
    }
    if (s->rec_fps < 1) {
        s->rec_fps = 10;
    }
    if (s->rec_fps > 30) {
        s->rec_fps = 30;
    }
    if (s->rec_scale <= 0 || s->rec_scale > 100) {
        s->rec_scale = 100;
    }

    screen_size(&g_source_w, &g_source_h);
    if (g_source_w < 16 || g_source_h < 16) {
        report("Could not read the screen size.", MB_ICONWARNING);
        return 0;
    }
    g_width = g_source_w * s->rec_scale / 100;
    g_height = g_source_h * s->rec_scale / 100;
    if (g_width < 2) {
        g_width = 2;
    }
    if (g_height < 2) {
        g_height = 2;
    }

    capture_set_include_cursor(s->rec_cursor);

    if (!start_codec()) {
        report(
            "The video codec could not be opened. Pick the uncompressed "
            "one in Preferences.",
            MB_ICONWARNING);
        capture_set_include_cursor(s->include_cursor);
        return 0;
    }

    if (s->rec_sound) {
        if (!audio_start()) {
            report(
                "The sound device could not be opened. The recording will "
                "have no sound.",
                MB_ICONWARNING);
        }
    }

    g_part = 1;
    g_frame = 0;
    g_saved_frames = 0;
    g_bad_frames = 0;
    g_paused = 0;
    build_name();
    ok = open_file();
    if (!ok) {
        report("Could not create the AVI file. Check the record folder.",
               MB_ICONWARNING);
        codec_end(g_hic);
        g_hic = NULL;
        free_buffers();
        audio_stop();
        capture_set_include_cursor(s->include_cursor);
        return 0;
    }

    g_interval = (DWORD)(1000 / s->rec_fps);
    if (g_interval < 10) {
        g_interval = 10;
    }
    g_next = GetTickCount();
    g_active = 1;
    state_get()->recording = 1;
    state_get()->paused = 0;
    tray_set_recording(owner, 1);
    SetTimer(owner, LS_REC_TIMER, g_interval, NULL);
    return 1;
}

/* Pause the recording. */
void record_pause(void) {
    if (!g_active || g_paused) {
        return;
    }
    g_paused = 1;
    state_get()->paused = 1;
}

/* Resume the recording. */
void record_resume(void) {
    if (!g_active || !g_paused) {
        return;
    }
    g_paused = 0;
    g_next = GetTickCount();
    state_get()->paused = 0;
    audio_flush();
}

/* Stop the recording and save the file. */
void record_stop(void) {
    char text[300];

    if (!g_active) {
        return;
    }
    g_active = 0;
    g_paused = 0;
    KillTimer(g_owner, LS_REC_TIMER);
    audio_stop();
    close_file();
    if (g_hic != NULL) {
        codec_end(g_hic);
        g_hic = NULL;
    }
    free_buffers();
    capture_set_include_cursor(g_s->include_cursor);
    state_get()->recording = 0;
    state_get()->paused = 0;
    tray_set_recording(g_owner, 0);
    if (g_saved_frames <= 0) {
        return;
    }
    if (g_s->rec_copy_video) {
        clipboard_set_file(g_owner, g_last_path);
    } else if (g_s->rec_copy_path) {
        clipboard_set_text(g_owner, g_last_path);
    }
    if (g_s->rec_open_folder) {
        open_record_folder();
    }
    wsprintfA(text, "Video saved at: %s", g_last_path);
    tray_balloon(g_owner, text, g_last_path);
}

/* Path of the last saved file, or an empty string. */
const char* record_last_path(void) {
    return g_last_path;
}

/* Count a bad frame, and stop after many. */
static void frame_failed(void) {
    ++g_bad_frames;
    if (g_bad_frames > 30) {
        record_stop();
        report("Recording stopped: the screen could not be captured.",
               MB_ICONWARNING);
    }
}

/* Compress and write one video frame. */
static void write_frame(const struct ls_image* shot) {
    unsigned char* bits;
    unsigned char* data;
    DWORD len;
    DWORD flags;
    DWORD size;
    int key;
    int r;
    BITMAPINFOHEADER* fmt;

    bits = flip_frame(shot, &size);
    if (bits == NULL) {
        frame_failed();
        return;
    }

    key = g_frame % (g_s->rec_fps * LS_KEY_SECONDS) == 0;
    flags = 0;
    len = 0;
    data = bits;
    fmt = (BITMAPINFOHEADER*)g_fmt;
    if (g_hic != NULL) {
        if (!codec_frame(g_hic, bits, g_frame, key, fmt, g_out, g_out_cap, &len,
                         &flags, (DWORD)g_s->rec_quality * 100UL)) {
            frame_failed();
            return;
        }
        data = g_out;
        key = (flags & LS_AVI_KEYFLAG) != 0;
    } else {
        len = size;
        key = 1;
    }

    r = avi_frame(&g_avi, data, len, key);
    if (r == 1) {
        close_file();
        ++g_part;
        if (!open_file()) {
            record_stop();
            report(
                "Recording stopped: the next AVI file could not be "
                "created.",
                MB_ICONWARNING);
            return;
        }
        r = avi_frame(&g_avi, data, len, key);
    }
    if (r < 0) {
        record_stop();
        report("Recording stopped: the file could not be written.",
               MB_ICONWARNING);
        return;
    }
    ++g_frame;
    ++g_saved_frames;
    g_bad_frames = 0;
}

/* One sound chunk per video frame keeps the two streams in step. */
static void write_audio(void) {
    unsigned char* buf;
    int len;

    len = audio_pending();
    if (len <= 0) {
        return;
    }
    buf = (unsigned char*)malloc((unsigned long)len);
    if (buf == NULL) {
        audio_flush();
        return;
    }
    len = audio_read(buf, len);
    if (len > 0 && avi_audio(&g_avi, buf, (DWORD)len) < 0) {
        free(buf);
        record_stop();
        report("Recording stopped: the file could not be written.",
               MB_ICONWARNING);
        return;
    }
    free(buf);
}

/* The most frames written at once to fill a late gap. */
#define LS_MAX_LATE 10

/* Grab and write one frame on the timer. */
void record_tick(void) {
    struct ls_image shot;
    struct ls_image scaled;
    const struct ls_image* src;
    DWORD now;
    int late;
    int w;
    int h;

    if (!g_active || g_paused) {
        return;
    }
    now = GetTickCount();
    if ((long)(now - g_next) < 0) {
        return;
    }
    /* Count the slots we are late by. A menu or a dialog holds the timer
       back, and the file must still last the real time. */
    late = 0;
    while (late < LS_MAX_LATE &&
           (long)(now - (g_next + (DWORD)(late + 1) * g_interval)) >= 0) {
        ++late;
    }
    g_next = now + g_interval;

    memset(&shot, 0, sizeof(shot));
    memset(&scaled, 0, sizeof(scaled));
    if (!capture_full_screen(&shot)) {
        frame_failed();
        return;
    }
    src = &shot;
    if (g_s->rec_scale != 100) {
        w = shot.width * g_s->rec_scale / 100;
        h = shot.height * g_s->rec_scale / 100;
        if (w < 2) {
            w = 2;
        }
        if (h < 2) {
            h = 2;
        }
        if (alloc_dib(&scaled, w, h)) {
            SetStretchBltMode(scaled.dc, COLORONCOLOR);
            StretchBlt(scaled.dc, 0, 0, w, h, shot.dc, 0, 0, shot.width,
                       shot.height, SRCCOPY);
            src = &scaled;
        }
    }
    write_frame(src);
    if (g_active) {
        write_audio();
    }
    /* Write the same picture for each missed slot, so playback takes the real
       time. The sound above already covers the whole gap. */
    while (late > 0 && g_active) {
        write_frame(src);
        --late;
    }
    if (scaled.bmp != NULL) {
        image_free(&scaled);
    }
    image_free(&shot);
}

/* Return 1 while a recording is open. */
int record_active(void) {
    return g_active;
}
