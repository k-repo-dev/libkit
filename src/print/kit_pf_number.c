#include "kit/memory.h"
#include "kit/string.h"
#include "kit_printf_internal.h"
#include <limits.h>

void kit_pf_number(kit_pf_out *out, const kit_pf_spec *spec, uintmax_t value,
                   const char *prefix, unsigned int base, const char *digits)
{
    char buf[sizeof value * CHAR_BIT + KIT_PF_PREFIX_MAX];
    size_t i = sizeof buf;
    size_t prefix_len = kit_strlen(prefix);
    size_t len;
    size_t zeros = 0;

    if (value != 0 || spec->precision != 0) {
        do {
            buf[--i] = digits[value % base];
            value /= base;
        } while (value != 0);
    }
    len = sizeof buf - i;
    if (spec->precision >= 0 && (size_t)spec->precision > len)
        zeros = (size_t)spec->precision - len;
    else if ((spec->flags & KIT_PF_ZERO) && !(spec->flags & KIT_PF_MINUS) &&
             spec->precision < 0 && (size_t)spec->width > prefix_len + len)
        zeros = (size_t)spec->width - prefix_len - len;
    i -= prefix_len;
    kit_memcpy(buf + i, prefix, prefix_len);
    kit_pf_field(out, spec, buf + i, prefix_len + len, prefix_len, zeros);
}
