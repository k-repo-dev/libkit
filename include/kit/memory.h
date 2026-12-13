#ifndef KIT_MEMORY_H
#define KIT_MEMORY_H

#include <stddef.h>

// C++ has no `restrict`; GCC and Clang spell it `__restrict` there
#ifdef __cplusplus
#define KIT_RESTRICT __restrict
#else
#define KIT_RESTRICT restrict
#endif

#ifdef __cplusplus
extern "C" {
#endif

void *kit_memset(void *s, int c, size_t n);
void *kit_memcpy(void *KIT_RESTRICT dest, const void *KIT_RESTRICT src,
                 size_t n);
void *kit_memmove(void *dest, const void *src, size_t n);
void *kit_memchr(const void *s, int c, size_t n);
int kit_memcmp(const void *s1, const void *s2, size_t n);
void *kit_calloc(size_t nmemb, size_t size);

#ifdef __cplusplus
}
#endif

#endif
