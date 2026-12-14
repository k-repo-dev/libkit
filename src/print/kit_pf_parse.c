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

// the length modifier: hh h l ll z j t, or none
static const char *parse_length(const char *format, kit_pf_spec *spec)
{
    switch (*format) {
    case 'h':
        if (format[1] == 'h') {
            spec->length = KIT_PF_LEN_HH;
            return format + 2;
        }
        spec->length = KIT_PF_LEN_H;
        return format + 1;
    case 'l':
        if (format[1] == 'l') {
            spec->length = KIT_PF_LEN_LL;
            return format + 2;
        }
        spec->length = KIT_PF_LEN_L;
        return format + 1;
    case 'z':
        spec->length = KIT_PF_LEN_Z;
        return format + 1;
    case 'j':
        spec->length = KIT_PF_LEN_J;
        return format + 1;
    case 't':
        spec->length = KIT_PF_LEN_T;
        return format + 1;
    default:
        return format;
    }
}

const char *kit_pf_parse(const char *format, kit_pf_spec *spec, va_list *ap)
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
    // * takes the width from an int argument: negative means - and its size
    if (*format == '*') {
        int arg = va_arg(*ap, int);

        format++;
        // decided: INT_MIN has no positive int, so it overflows
        if (arg == INT_MIN)
            return NULL;
        if (arg < 0) {
            spec->flags |= KIT_PF_MINUS;
            arg = -arg;
        }
        width = arg;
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
        // * takes it from an int argument: negative means none was given
        if (*format == '*') {
            int arg = va_arg(*ap, int);

            format++;
            precision = arg < 0 ? -1 : arg;
        }
        while (*format >= '0' && *format <= '9') {
            if (precision <= INT_MAX)
                precision = precision * 10 + (*format - '0');
            format++;
        }
        if (precision > INT_MAX)
            return NULL;
        spec->precision = (int)precision;
    }
    format = parse_length(format, spec);
    spec->conv = *format;
    if (*format != '\0')
        format++;
    return format;
}
