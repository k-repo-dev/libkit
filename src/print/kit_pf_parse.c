#include "kit_printf_internal.h"
#include <limits.h>

// the KIT_PF_ bit for a flag character, or 0 if c isn't a flag
static unsigned int flag_bit(char c)
{
    switch (c) {
    case '-':
        return KIT_PF_MINUS;
    case '0':
        return KIT_PF_ZERO;
    case '#':
        return KIT_PF_HASH;
    case '+':
        return KIT_PF_PLUS;
    case ' ':
        return KIT_PF_SPACE;
    default:
        return 0;
    }
}

const char *kit_pf_parse(const char *format, kit_pf_spec *spec)
{
    long long width = 0;
    unsigned int bit;

    spec->flags = 0;
    spec->precision = -1;
    spec->length = KIT_PF_LEN_NONE;
    // flags, in any order and repeated
    while ((bit = flag_bit(*format)) != 0) {
        spec->flags |= bit;
        format++;
    }
    // width: keep reading digits, but stop growing once past INT_MAX
    while (*format >= '0' && *format <= '9') {
        if (width <= INT_MAX)
            width = width * 10 + (*format - '0');
        format++;
    }
    if (width > INT_MAX)
        return NULL;
    spec->width = (int)width;
    // precision: a '.' and optional digits (a bare '.' means 0)
    if (*format == '.') {
        long long precision = 0;

        format++;
        while (*format >= '0' && *format <= '9') {
            if (precision <= INT_MAX)
                precision = precision * 10 + (*format - '0');
            format++;
        }
        if (precision > INT_MAX)
            return NULL;
        spec->precision = (int)precision;
    }
    spec->conv = *format;
    if (*format != '\0')
        format++;
    return format;
}
