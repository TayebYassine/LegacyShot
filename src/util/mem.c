/* Small memory helpers for the 64-bit build. It has no C runtime. */
#include "util/mem.h"

void* memset(void* dst, int value, unsigned long long count) {
    unsigned char* p;
    unsigned char* end;

    p = (unsigned char*)dst;
    end = p + count;
    while (p < end) {
        *p = (unsigned char)value;
        ++p;
    }
    return dst;
}

void* memcpy(void* dst, const void* src, unsigned long long count) {
    unsigned char* d;
    const unsigned char* s;

    d = (unsigned char*)dst;
    s = (const unsigned char*)src;
    while (count > 0) {
        *d = *s;
        ++d;
        ++s;
        --count;
    }
    return dst;
}

void* memmove(void* dst, const void* src, unsigned long long count) {
    unsigned char* d;
    const unsigned char* s;

    d = (unsigned char*)dst;
    s = (const unsigned char*)src;
    if (d < s) {
        return memcpy(dst, src, count);
    }
    while (count > 0) {
        --count;
        d[count] = s[count];
    }
    return dst;
}

int memcmp(const void* a, const void* b, unsigned long long count) {
    const unsigned char* p;
    const unsigned char* q;
    unsigned long long i;

    p = (const unsigned char*)a;
    q = (const unsigned char*)b;
    for (i = 0; i < count; ++i) {
        if (p[i] != q[i]) {
            return (int)p[i] - (int)q[i];
        }
    }
    return 0;
}

unsigned long long strlen(const char* text) {
    unsigned long long len;

    len = 0;
    while (text[len] != 0) {
        ++len;
    }
    return len;
}
