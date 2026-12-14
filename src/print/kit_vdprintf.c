#include "kit/print.h"
#include "kit_printf_internal.h"
#include <errno.h>

int kit_vdprintf(int fd, const char *restrict format, va_list ap)
{
    kit_pf_out out = {fd, 0, 0};
    kit_pf_spec spec;
    va_list args;

    // a copy, so the helpers can take it by pointer on every platform
    va_copy(args, ap);
    while (*format != '\0' && !out.failed) {
        const char *run = format;

        while (*format != '\0' && *format != '%')
            format++;
        kit_pf_write(&out, run, (size_t)(format - run));
        if (*format == '%') {
            const char *start = format;

            format = kit_pf_parse(format + 1, &spec, &args);
            if (format == NULL) {
                errno = EOVERFLOW;
                out.failed = 1;
                break;
            }
            if (spec.conv != '\0')
                kit_pf_convert(&out, &spec, &args, start,
                               (size_t)(format - start));
        }
    }
    va_end(args);
    if (out.failed)
        return -1;
    return (int)out.total;
}
