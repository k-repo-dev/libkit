#include "kit/print.h"

int kit_printf(const char *restrict format, ...)
{
    va_list ap;
    int ret;

    va_start(ap, format);
    ret = kit_vdprintf(1, format, ap);
    va_end(ap);
    return ret;
}
