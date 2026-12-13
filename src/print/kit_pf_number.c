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

    (void)spec; // width, precision and flags come in later issues
    do {
        buf[--i] = digits[value % base];
        value /= base;
    } while (value != 0);
    i -= prefix_len;
    kit_memcpy(buf + i, prefix, prefix_len);
    kit_pf_write(out, buf + i, sizeof buf - i);
}
