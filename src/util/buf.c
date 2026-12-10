/* Growable byte buffer. */
#include "util/buf.h"

#include <stdlib.h>
#include <string.h>

#define LS_BUF_START 65536ULL

void buf_init(struct ls_buf* b) {
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
}

void buf_free(struct ls_buf* b) {
    if (b->data != NULL) {
        free(b->data);
    }
    buf_init(b);
}

int buf_reserve(struct ls_buf* b, unsigned long long extra) {
    unsigned long long need;
    unsigned long long cap;
    unsigned char* p;

    need = b->len + extra;
    if (need <= b->cap) {
        return 1;
    }
    cap = b->cap == 0 ? LS_BUF_START : b->cap;
    while (cap < need) {
        cap = cap * 2;
    }
    p = (unsigned char*)malloc((unsigned long long)cap);
    if (p == NULL) {
        return 0;
    }
    if (b->data != NULL) {
        memcpy(p, b->data, b->len);
        free(b->data);
    }
    b->data = p;
    b->cap = cap;
    return 1;
}

int buf_put(struct ls_buf* b, const void* data, unsigned long long len) {
    if (!buf_reserve(b, len)) {
        return 0;
    }
    memcpy(b->data + b->len, data, len);
    b->len += len;
    return 1;
}

int buf_put_u8(struct ls_buf* b, int value) {
    unsigned char c;

    c = (unsigned char)value;
    return buf_put(b, &c, 1);
}

int buf_put_u16be(struct ls_buf* b, unsigned int value) {
    unsigned char t[2];

    t[0] = (unsigned char)(value >> 8);
    t[1] = (unsigned char)value;
    return buf_put(b, t, 2);
}

int buf_put_u32be(struct ls_buf* b, unsigned long value) {
    unsigned char t[4];

    t[0] = (unsigned char)(value >> 24);
    t[1] = (unsigned char)(value >> 16);
    t[2] = (unsigned char)(value >> 8);
    t[3] = (unsigned char)value;
    return buf_put(b, t, 4);
}

int buf_put_u16le(struct ls_buf* b, unsigned int value) {
    unsigned char t[2];

    t[0] = (unsigned char)value;
    t[1] = (unsigned char)(value >> 8);
    return buf_put(b, t, 2);
}
