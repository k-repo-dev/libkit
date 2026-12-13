#include "kit/memory.h"
#include "kit_word.h"
#include <stdint.h>

void *kit_memmove(void *dest, const void *src, size_t n)
{
    unsigned char *d = dest;
    const unsigned char *s = src;

    if (d < s) {
        // forward, like kit_memcpy. Each word is read before it is written,
        // and a store at d < s can't reach source bytes not yet read.
#ifdef __GNUC__
        for (; n > 0 && (uintptr_t)d % 8 != 0; n--)
            *d++ = *s++;
        if ((uintptr_t)s % 8 == 0)
            for (; n >= 8; n -= 8, d += 8, s += 8)
                *(kit_word *)d = *(const kit_word *)s;
#endif
        for (; n > 0; n--)
            *d++ = *s++;
    } else if (d > s) {
        // backward from the end: bytes until d + n is aligned, then words,
        // then the bytes at the start. A store above s + n can't reach
        // source bytes not yet read.
        d += n;
        s += n;
#ifdef __GNUC__
        for (; n > 0 && (uintptr_t)d % 8 != 0; n--)
            *--d = *--s;
        if ((uintptr_t)s % 8 == 0)
            for (; n >= 8; n -= 8, d -= 8, s -= 8)
                *(kit_word *)(d - 8) = *(const kit_word *)(s - 8);
#endif
        for (; n > 0; n--)
            *--d = *--s;
    }
    return dest;
}
