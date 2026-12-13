#include "kit/string.h"

char *kit_strtrim(char const *s1, char const *set)
{
    size_t start = 0;
    size_t end;

    if (s1 == NULL || set == NULL)
        return NULL;
    end = kit_strlen(s1);
    while (s1[start] != '\0' && kit_strchr(set, s1[start]) != NULL)
        start++;
    while (end > start && kit_strchr(set, s1[end - 1]) != NULL)
        end--;
    return kit_substr(s1, start, end - start);
}
