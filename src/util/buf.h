/* Growable byte buffer. */
#ifndef LS_BUF_H
#define LS_BUF_H

struct ls_buf {
    unsigned char* data;
    unsigned long long len;
    unsigned long long cap;
};

void buf_init(struct ls_buf* b);
void buf_free(struct ls_buf* b);

/* Return 1 on success. */
int buf_reserve(struct ls_buf* b, unsigned long long extra);
int buf_put(struct ls_buf* b, const void* data, unsigned long long len);
int buf_put_u8(struct ls_buf* b, int value);
int buf_put_u16be(struct ls_buf* b, unsigned int value);
int buf_put_u32be(struct ls_buf* b, unsigned long value);
int buf_put_u16le(struct ls_buf* b, unsigned int value);

#endif
