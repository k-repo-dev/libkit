#include "kit/string.h"
#include <stdlib.h>

char *kit_itoa(int n)
{
    // unsigned magnitude, so INT_MIN converts without overflow
    unsigned int m = (n < 0) ? 0u - (unsigned int)n : (unsigned int)n;
    size_t len = 0;
    char *str;

    if (n <= 0)
        len++;
    for (unsigned int t = m; t != 0; t /= 10)
        len++;
    str = malloc(len + 1);
    if (str == NULL)
        return NULL;
    str[len] = '\0';
    do {
        str[--len] = (char)('0' + m % 10);
        m /= 10;
    } while (m != 0);
    if (n < 0)
        str[0] = '-';
    return str;
}
