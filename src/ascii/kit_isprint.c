#include "kit/ascii.h"

int kit_isprint(int c)
{
    return (c >= 32 && c <= 126);
}
