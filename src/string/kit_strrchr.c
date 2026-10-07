#include "kit/string.h"

char *kit_strrchr(const char *s, int c)
{
    const char *last = NULL;

    do {
        if (*s == (char)c)
            last = s;
    } while (*s++ != '\0');

    return (char *)last;
}
