#include "kit/string.h"
#include <stdlib.h>

char *kit_substr(char const *s, unsigned int start, size_t len)
{
    size_t slen = kit_strlen(s);
    char *sub;

    if (start >= slen)
        return kit_strdup("");
    if (slen - start < len)
        len = slen - start;
    sub = malloc(len + 1);
    if (sub == NULL)
        return NULL;
    kit_strlcpy(sub, s + start, len + 1);
    return sub;
}
