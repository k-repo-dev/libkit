#include "kit/ascii.h"

int kit_isascii(int c)
{
    return (c >= 0 && c <= 127);
}
