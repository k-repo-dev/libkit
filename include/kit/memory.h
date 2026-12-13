#ifndef KIT_MEMORY_H
#define KIT_MEMORY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void *kit_memset(void *s, int c, size_t n);
void *kit_memcpy(void *restrict dest, const void *restrict src, size_t n);
void *kit_memmove(void *dest, const void *src, size_t n);
void *kit_memchr(const void *s, int c, size_t n);
int kit_memcmp(const void *s1, const void *s2, size_t n);
void *kit_calloc(size_t nmemb, size_t size);

#ifdef __cplusplus
}
#endif

#endif
