#include "kit/ascii.h"

int kit_tolower(int c)
{
    if (!(c >= 'A' && c <= 'Z'))
        return c;
    return (c + 32);
}
