#include "kit_printf_internal.h"
#include <limits.h>

void kit_pf_number(kit_pf_out *out, const kit_pf_spec *spec,
                   unsigned long long value, int negative, unsigned int base,
                   const char *digits)
{
    // room for every bit of value as a digit (base 2), plus the sign
    char buf[sizeof value * CHAR_BIT + 1];
    size_t i = sizeof buf;

    (void)spec; // width, precision and flags come in later issues
    do {
        buf[--i] = digits[value % base];
        value /= base;
    } while (value != 0);
    if (negative)
        buf[--i] = '-';
    kit_pf_write(out, buf + i, sizeof buf - i);
}
