/* Video compressors installed on this system (VfW). */
#ifndef LS_CODEC_H
#define LS_CODEC_H

#include <windows.h>

/* Number of compressors found. The list is built on the first call. */
int codec_count(void);

/* Name of a compressor, or "" when the index is bad. */
const char* codec_name(int index);

/* Open a compressor. out_fmt points to 40 + 1024 bytes. Return 1 on
   success and fill out_fmt, out_size and hic. */
int codec_begin(int index, const BITMAPINFOHEADER* in, void* out_fmt,
                DWORD* out_size, void** hic);

/* Compress one frame. fmt is the output format from codec_begin.
   Return 1 on success. */
int codec_frame(void* hic, const void* bits, int frame, int keyframe,
                BITMAPINFOHEADER* fmt, void* out, DWORD out_cap, DWORD* out_len,
                DWORD* flags, DWORD quality);

/* Release the compressor. */
void codec_end(void* hic);

#endif
