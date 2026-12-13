#include "kit/memory.h"
#include <stdint.h>
#include <stdlib.h>

void *kit_calloc(size_t nmemb, size_t size)
{
    void *p;

    if (size != 0 && nmemb > SIZE_MAX / size)
        return NULL;
    p = malloc(nmemb * size);
    if (p == NULL)
        return NULL;
    return kit_memset(p, 0, nmemb * size);
}
