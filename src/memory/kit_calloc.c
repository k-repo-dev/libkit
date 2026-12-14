#include "kit/memory.h"
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

void *kit_calloc(size_t nmemb, size_t size)
{
    void *p;

    if (size != 0 && nmemb > SIZE_MAX / size) {
        errno = ENOMEM;
        return NULL;
    }
    // NOLINTNEXTLINE(clang-analyzer-optin.portability.UnixAPI)
    p = malloc(nmemb * size);
    if (p == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    return kit_memset(p, 0, nmemb * size);
}
