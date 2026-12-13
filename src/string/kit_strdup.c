#include "kit/string.h"
#include <errno.h>
#include <stdlib.h>

char *kit_strdup(const char *s)
{
    size_t size = kit_strlen(s) + 1;
    char *dup = malloc(size);

    if (dup == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    kit_strlcpy(dup, s, size);
    return dup;
}
