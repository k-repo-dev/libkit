#include "kit_printf_internal.h"

const char *kit_pf_parse(const char *format, kit_pf_spec *spec)
{
    spec->flags = 0;
    spec->width = 0;
    spec->precision = -1;
    spec->length = KIT_PF_LEN_NONE;
    spec->conv = *format;
    if (*format != '\0')
        format++;
    return format;
}
