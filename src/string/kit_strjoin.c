#include "kit/string.h"
#include <stdlib.h>

char *kit_strjoin(char const *s1, char const *s2)
{
    size_t size;
    char *joined;

    if (s1 == NULL || s2 == NULL)
        return NULL;
    size = kit_strlen(s1) + kit_strlen(s2) + 1;
    joined = malloc(size);
    if (joined == NULL)
        return NULL;
    kit_strlcpy(joined, s1, size);
    kit_strlcat(joined, s2, size);
    return joined;
}
