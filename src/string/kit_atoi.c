#include "kit/string.h"

int kit_atoi(const char *nptr)
{
    int n = 0;
    int negative = 0;

    while (*nptr == ' ' || (*nptr >= '\t' && *nptr <= '\r'))
        nptr++;
    if (*nptr == '-' || *nptr == '+') {
        negative = (*nptr == '-');
        nptr++;
    }
    // accumulate as a negative number so INT_MIN fits without overflow
    while (*nptr >= '0' && *nptr <= '9') {
        n = n * 10 - (*nptr - '0');
        nptr++;
    }
    return negative ? n : -n;
}
