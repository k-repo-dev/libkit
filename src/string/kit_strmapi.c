#include "kit/string.h"
#include <stdlib.h>

char *kit_strmapi(char const *s, char (*f)(unsigned int, char))
{
    size_t len;
    char *mapped;

    if (s == NULL || f == NULL)
        return NULL;
    len = kit_strlen(s);
    mapped = malloc(len + 1);
    if (mapped == NULL)
        return NULL;
    for (size_t i = 0; i < len; i++)
        mapped[i] = f((unsigned int)i, s[i]);
    mapped[len] = '\0';
    return mapped;
}
