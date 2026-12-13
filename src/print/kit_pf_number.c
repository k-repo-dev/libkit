#include "kit/memory.h"
#include "kit/string.h"
#include "kit_printf_internal.h"
#include <limits.h>

void kit_pf_number(kit_pf_out *out, const kit_pf_spec *spec,
                   unsigned long long value, const char *prefix,
                   unsigned int base, const char *digits)
{
    // room for every bit of value as a digit (base 2), plus the prefix
    char buf[sizeof value * CHAR_BIT + KIT_PF_PREFIX_MAX];
    size_t i = sizeof buf;
    size_t prefix_len = kit_strlen(prefix);
    size_t len;
    size_t zeros = 0;

    // precision 0 with the value 0 prints no digits at all
    if (value != 0 || spec->precision != 0) {
        do {
            buf[--i] = digits[value % base];
            value /= base;
        } while (value != 0);
    }
    len = sizeof buf - i;
    // the precision is the minimum number of digits
    if (spec->precision >= 0 && (size_t)spec->precision > len)
        zeros = (size_t)spec->precision - len;
    // the 0 flag fills the width with zeros instead, unless - or a precision
    // is given
    else if ((spec->flags & KIT_PF_ZERO) && !(spec->flags & KIT_PF_MINUS) &&
             spec->precision < 0 && (size_t)spec->width > prefix_len + len)
        zeros = (size_t)spec->width - prefix_len - len;
    i -= prefix_len;
    kit_memcpy(buf + i, prefix, prefix_len);
    kit_pf_field(out, spec, buf + i, prefix_len + len, prefix_len, zeros);
}
