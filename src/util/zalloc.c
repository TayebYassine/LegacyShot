/* zlib memory hooks. No C runtime needed. */
#include <windows.h>

#include "zutil.h"

/* Error texts normally provided by zutil.c. */
z_const char* const z_errmsg[10] = {"need dictionary",
                                    "stream end",
                                    "",
                                    "file error",
                                    "stream error",
                                    "data error",
                                    "insufficient memory",
                                    "buffer error",
                                    "incompatible version",
                                    ""};

/* Allocate cleared memory for zlib. */
voidpf zcalloc(voidpf opaque, unsigned items, unsigned size) {
    (void)opaque;
    return HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY,
                     (SIZE_T)items * (SIZE_T)size);
}

/* Free memory for zlib. */
void zcfree(voidpf opaque, voidpf ptr) {
    (void)opaque;
    if (ptr != NULL) {
        HeapFree(GetProcessHeap(), 0, ptr);
    }
}
