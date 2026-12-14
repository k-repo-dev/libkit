#include "kit/string.h"
#include "kit_printf_internal.h"
#include <stdint.h>

// the sign of a d or i number: - when negative, else + or space if asked
static const char *sign_prefix(const kit_pf_spec *spec, int negative)
{
    if (negative)
        return "-";
    if (spec->flags & KIT_PF_PLUS)
        return "+";
    if (spec->flags & KIT_PF_SPACE)
        return " ";
    return "";
}

// # puts 0x or 0X before a nonzero hex value
static const char *hex_prefix(const kit_pf_spec *spec, unsigned int value,
                              const char *prefix)
{
    return (spec->flags & KIT_PF_HASH) && value != 0 ? prefix : "";
}

void kit_pf_convert(kit_pf_out *out, const kit_pf_spec *spec, va_list *ap,
                    const char *text, size_t len)
{
    unsigned char c;
    const char *s;
    const void *p;
    long long n;
    unsigned int u;
    kit_pf_spec plain;

    switch (spec->conv) {
    case '%':
        kit_pf_write(out, "%", 1);
        break;
    case 'c':
        c = (unsigned char)va_arg(*ap, int);
        kit_pf_field(out, spec, (const char *)&c, 1, 0, 0);
        break;
    case 's':
        s = va_arg(*ap, const char *);
        // like glibc: NULL prints "(null)", or nothing if the precision cuts it
        if (s == NULL)
            s = spec->precision >= 0 && spec->precision < 6 ? "" : "(null)";
        // a precision limits the bytes read, so s needs no '\0' within it
        kit_pf_field(out, spec, s,
                     spec->precision >= 0
                         ? kit_strnlen(s, (size_t)spec->precision)
                         : kit_strlen(s),
                     0, 0);
        break;
    case 'd':
    case 'i':
        n = va_arg(*ap, int);
        // magnitude in unsigned arithmetic: no overflow even for the minimum
        kit_pf_number(out, spec,
                      n < 0 ? 0ULL - (unsigned long long)n
                            : (unsigned long long)n,
                      sign_prefix(spec, n < 0), 10, "0123456789");
        break;
    case 'u':
        kit_pf_number(out, spec, va_arg(*ap, unsigned int), "", 10,
                      "0123456789");
        break;
    case 'x':
        u = va_arg(*ap, unsigned int);
        kit_pf_number(out, spec, u, hex_prefix(spec, u, "0x"), 16,
                      "0123456789abcdef");
        break;
    case 'X':
        u = va_arg(*ap, unsigned int);
        kit_pf_number(out, spec, u, hex_prefix(spec, u, "0X"), 16,
                      "0123456789ABCDEF");
        break;
    case 'p':
        p = va_arg(*ap, const void *);
        if (p == NULL)
            kit_pf_field(out, spec, "(nil)", 5, 0, 0);
        else {
            // decided: precision and the 0 flag are ignored for %p
            plain = *spec;
            plain.precision = -1;
            plain.flags &= ~(unsigned int)KIT_PF_ZERO;
            kit_pf_number(out, &plain, (uintptr_t)p, "0x", 16,
                          "0123456789abcdef");
        }
        break;
    default:
        kit_pf_write(out, text, len);
        break;
    }
}
