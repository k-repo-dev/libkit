#include "kit/string.h"

size_t kit_strlen(const char *s)
{
    size_t i = 0;
    while (s[i])
        i++;
    return i;
}
