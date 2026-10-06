#include "kit/ascii.h"

int kit_toupper(int c)
{
    if (!(c >= 'a' && c <= 'z'))
        return c;
    return (c - 32);
}
