#include "kit/print.h"

int kit_dprintf(int fd, const char *restrict format, ...)
{
    va_list ap;
    int ret;

    va_start(ap, format);
    ret = kit_vdprintf(fd, format, ap);
    va_end(ap);
    return ret;
}
