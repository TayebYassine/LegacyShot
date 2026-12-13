/* VfW compressors, loaded at run time from msvfw32.dll. */
#include "media/codec.h"

#include <string.h>

#include <windows.h>

#define LS_VIDS 0x73646976UL /* 'vids' */
#define LS_ICMODE_COMPRESS 1
#define LS_ICERR_OK 0
#define LS_ICCOMPRESS_KEYFRAME 0x00000001UL
#define LS_MAX_CODECS 64

struct ls_icinfo {
    DWORD dwSize;
    DWORD fccType;
    DWORD fccHandler;
    DWORD dwFlags;
    WORD wPriority;
    WORD wLanguage;
    DWORD dwVersion;
    DWORD dwVersionICM;
    WCHAR szName[16];
    WCHAR szDescription[128];
    WCHAR szDriver[128];
};

typedef BOOL(WINAPI* ls_ic_info)(DWORD, DWORD, struct ls_icinfo*);
typedef void*(WINAPI* ls_ic_open)(DWORD, DWORD, UINT);
typedef LONG(WINAPI* ls_ic_close)(void*);
typedef DWORD(WINAPI* ls_ic_get_format)(void*, const BITMAPINFOHEADER*,
                                        BITMAPINFOHEADER*);
typedef DWORD(WINAPI* ls_ic_get_size)(void*, const BITMAPINFOHEADER*,
                                      const BITMAPINFOHEADER*);
typedef DWORD(WINAPI* ls_ic_compress)(void*, DWORD, BITMAPINFOHEADER*, void*,
                                      const BITMAPINFOHEADER*, const void*,
                                      DWORD*, DWORD*, LONG, DWORD, DWORD,
                                      const BITMAPINFOHEADER*, const void*);

struct ls_entry {
    DWORD fourcc;
    char name[48];
    char desc[80];
};

static struct ls_entry g_list[LS_MAX_CODECS];
static int g_count = -1;

static HMODULE g_lib;
static ls_ic_info g_info;
static ls_ic_open g_open;
static ls_ic_close g_close;
static ls_ic_get_format g_get_format;
static ls_ic_get_size g_get_size;
static ls_ic_compress g_compress;

/* Load msvfw32.dll and find the compressor functions. */
static int load_lib(void) {
    FARPROC p;

    if (g_lib != NULL) {
        return 1;
    }
    g_lib = LoadLibraryA("msvfw32.dll");
    if (g_lib == NULL) {
        return 0;
    }
    p = GetProcAddress(g_lib, "ICInfo");
    if (p != NULL) {
        memcpy(&g_info, &p, sizeof(g_info));
    }
    p = GetProcAddress(g_lib, "ICOpen");
    if (p != NULL) {
        memcpy(&g_open, &p, sizeof(g_open));
    }
    p = GetProcAddress(g_lib, "ICClose");
    if (p != NULL) {
        memcpy(&g_close, &p, sizeof(g_close));
    }
    p = GetProcAddress(g_lib, "ICCompressGetFormat");
    if (p != NULL) {
        memcpy(&g_get_format, &p, sizeof(g_get_format));
    }
    p = GetProcAddress(g_lib, "ICCompressGetSize");
    if (p != NULL) {
        memcpy(&g_get_size, &p, sizeof(g_get_size));
    }
    p = GetProcAddress(g_lib, "ICCompress");
    if (p != NULL) {
        memcpy(&g_compress, &p, sizeof(g_compress));
    }
    if (g_info == NULL || g_open == NULL || g_close == NULL ||
        g_compress == NULL) {
        FreeLibrary(g_lib);
        g_lib = NULL;
        return 0;
    }
    return 1;
}

/* Copy a wide text into a narrow text. */
static void copy_wide(char* out, int size, const WCHAR* in) {
    int i;
    wchar_t ch;

    for (i = 0; i < size - 1; ++i) {
        ch = in[i];
        if (ch == 0) {
            break;
        }
        out[i] = ch < 128 ? (char)ch : '?';
    }
    out[i] = 0;
}

/* Fill the list of installed compressors. */
static void scan(void) {
    struct ls_icinfo inf;
    int i;

    g_count = 0;
    if (!load_lib()) {
        return;
    }
    for (i = 0; i < LS_MAX_CODECS; ++i) {
        memset(&inf, 0, sizeof(inf));
        inf.dwSize = (DWORD)sizeof(inf);
        if (!g_info(LS_VIDS, (DWORD)i, &inf)) {
            break;
        }
        copy_wide(g_list[g_count].name, (int)sizeof(g_list[0].name),
                  inf.szName);
        copy_wide(g_list[g_count].desc, (int)sizeof(g_list[0].desc),
                  inf.szDescription);
        g_list[g_count].fourcc = inf.fccHandler;
        ++g_count;
    }
}

/* Return the number of compressors. */
int codec_count(void) {
    if (g_count < 0) {
        scan();
    }
    return g_count;
}

/* Return the name of a compressor. */
const char* codec_name(int index) {
    if (index < 0 || index >= codec_count()) {
        return "";
    }
    if (g_list[index].name[0] != 0) {
        return g_list[index].name;
    }
    return g_list[index].desc;
}

/* Open the compressor and get its output format. */
int codec_begin(int index, const BITMAPINFOHEADER* in, void* out_fmt,
                DWORD* out_size, void** hic) {
    BITMAPINFOHEADER* out;
    DWORD size;
    void* h;

    if (index < 0 || index >= codec_count()) {
        return 0;
    }
    h = g_open(LS_VIDS, g_list[index].fourcc, LS_ICMODE_COMPRESS);
    if (h == NULL) {
        return 0;
    }
    memset(out_fmt, 0, sizeof(BITMAPINFOHEADER) + 1024);
    out = (BITMAPINFOHEADER*)out_fmt;
    if (g_get_format == NULL || g_get_format(h, in, out) != LS_ICERR_OK) {
        g_close(h);
        return 0;
    }
    if (out->biBitCount == 0 || out->biCompression == 0) {
        g_close(h);
        return 0;
    }
    size = 0;
    if (g_get_size != NULL) {
        size = g_get_size(h, in, out);
    }
    if (size == 0) {
        size = (DWORD)in->biWidth * (DWORD)in->biHeight * 3UL + 65536UL;
    }
    *out_size = size + 65536UL;
    *hic = h;
    return 1;
}

/* Compress one frame. */
int codec_frame(void* hic, const void* bits, int frame, int keyframe,
                BITMAPINFOHEADER* fmt, void* out, DWORD out_cap, DWORD* out_len,
                DWORD* flags, DWORD quality) {
    DWORD ckid;
    DWORD r;

    (void)out_cap;
    ckid = 0;
    *flags = 0;
    r = g_compress(hic, keyframe ? LS_ICCOMPRESS_KEYFRAME : 0, fmt, out, fmt,
                   bits, &ckid, flags, (LONG)frame, 0, quality, NULL, NULL);
    if (r != LS_ICERR_OK) {
        return 0;
    }
    *out_len = fmt->biSizeImage;
    if (*out_len == 0) {
        return 0;
    }
    return 1;
}

/* Close the compressor. */
void codec_end(void* hic) {
    if (hic != NULL && g_close != NULL) {
        g_close(hic);
    }
}
