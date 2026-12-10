/* Memory helpers used by the 64-bit build (no C runtime). */
#ifndef LS_MEM_H
#define LS_MEM_H

void* memset(void* dst, int value, unsigned long long count);
void* memcpy(void* dst, const void* src, unsigned long long count);
void* memmove(void* dst, const void* src, unsigned long long count);
int memcmp(const void* a, const void* b, unsigned long long count);
unsigned long long strlen(const char* text);

#endif
