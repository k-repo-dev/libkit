#include "kit/ascii.h"

int kit_isalpha(int c)
{
    return ((c >= 'A' && c <= 'Z' ) || (c >= 'a' &&  c <= 'z'));
}