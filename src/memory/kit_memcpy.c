#include "kit/memory.h"
#include "kit_word.h"
#include <stdint.h>

void *kit_memcpy(void *restrict dest, const void *restrict src, size_t n)
{
    unsigned char *d = dest;
    const unsigned char *s = src;

#ifdef __GNUC__
    // bytes until dest is 8-byte aligned; whole words only if src is then
    // aligned too, otherwise the byte loop below copies the rest
    for (; n > 0 && (uintptr_t)d % 8 != 0; n--)
        *d++ = *s++;
    if ((uintptr_t)s % 8 == 0)
        for (; n >= 8; n -= 8, d += 8, s += 8)
            *(kit_word *)d = *(const kit_word *)s;
#endif
    // the tail, or everything on other compilers
    for (; n > 0; n--)
        *d++ = *s++;
    return dest;
}
