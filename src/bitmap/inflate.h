/* Small inflate for the PNG reader. */
#ifndef LS_INFLATE_H
#define LS_INFLATE_H

/* Expand zlib data into new memory. Free *out with free().
   Return 1 on success. */
int ls_inflate(const unsigned char* src, unsigned long src_len,
               unsigned char** out, unsigned long* out_len);

#endif
