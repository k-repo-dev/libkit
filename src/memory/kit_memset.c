#include "kit/memory.h"
#include "kit_word.h"
#include <stdint.h>

void *kit_memset(void *s, int c, size_t n)
{
    unsigned char *p = s;
    unsigned char b = (unsigned char)c;

#ifdef __GNUC__
    // bytes up to the first 8-byte boundary, then whole aligned words
    for (; n > 0 && (uintptr_t)p % 8 != 0; n--)
        *p++ = b;
    kit_word word = UINT64_C(0x0101010101010101) * b;
    for (; n >= 8; n -= 8, p += 8)
        *(kit_word *)p = word;
#endif
    // the tail, or everything on other compilers
    for (; n > 0; n--)
        *p++ = b;
    return s;
}
