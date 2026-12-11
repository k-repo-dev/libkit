#include "kit/string.h"

char *kit_strnstr(const char *big, const char *little, size_t len)
{
    size_t j;

    if (little[0] == '\0')
        return (char *)big;
    for (size_t i = 0; i < len && big[i] != '\0'; i++) {
        j = 0;
        while (i + j < len && little[j] != '\0' && big[i + j] == little[j])
            j++;
        if (little[j] == '\0')
            return (char *)&big[i];
    }
    return NULL;
}
