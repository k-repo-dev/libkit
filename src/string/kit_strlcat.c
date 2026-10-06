#include "kit/string.h"

size_t kit_strlcat(char *dst, const char *src, size_t size)
{
    size_t i;
    size_t srcl = kit_strlen(src);
    size_t dstl = 0;

    while (dstl < size && dst[dstl] != '\0')
        dstl++;

    if (dstl >= size)
        return (size + srcl);

    for (i = 0; i + dstl < size - 1 && src[i] != '\0'; i++)
        dst[dstl + i] = src[i];

    dst[dstl + i] = '\0';

    return (srcl + dstl);
}
