#include "kit/string.h"

size_t kit_strlcpy(char *dst, const char *src, size_t size)
{
    size_t i;
    size_t srcl = kit_strlen(src);

    if (size == 0)
        return srcl;

    for (i = 0; i < size - 1 && src[i] != '\0'; i++)
        dst[i] = src[i];

    dst[i] = '\0';

    return srcl;
}
