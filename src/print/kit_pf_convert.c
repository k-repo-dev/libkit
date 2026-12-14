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
static const char *hex_prefix(const kit_pf_spec *spec, uintmax_t value,
                              const char *prefix)
{
    return (spec->flags & KIT_PF_HASH) && value != 0 ? prefix : "";
}

// read a d or i argument with the type its length modifier names
static intmax_t signed_arg(const kit_pf_spec *spec, va_list *ap)
{
    switch (spec->length) {
    case KIT_PF_LEN_HH:
        return (signed char)va_arg(*ap, int);
    case KIT_PF_LEN_H:
        return (short)va_arg(*ap, int);
    case KIT_PF_LEN_L:
        return va_arg(*ap, long);
    case KIT_PF_LEN_LL:
        return va_arg(*ap, long long);
    // intmax_t may be the same type as the next case's: not on every target
    // NOLINTNEXTLINE(bugprone-branch-clone)
    case KIT_PF_LEN_J:
        return va_arg(*ap, intmax_t);
    // C11 has no signed size_t: ptrdiff_t is the same size on our targets
    case KIT_PF_LEN_Z:
    case KIT_PF_LEN_T:
        return va_arg(*ap, ptrdiff_t);
    default:
        return va_arg(*ap, int);
    }
}

// read a u, x or X argument with the type its length modifier names
static uintmax_t unsigned_arg(const kit_pf_spec *spec, va_list *ap)
{
    switch (spec->length) {
    case KIT_PF_LEN_HH:
        return (unsigned char)va_arg(*ap, int);
    case KIT_PF_LEN_H:
        return (unsigned short)va_arg(*ap, int);
    case KIT_PF_LEN_L:
        return va_arg(*ap, unsigned long);
    case KIT_PF_LEN_LL:
        return va_arg(*ap, unsigned long long);
    // uintmax_t may be the same type as the next case's: not on every target
    // NOLINTNEXTLINE(bugprone-branch-clone)
    case KIT_PF_LEN_J:
        return va_arg(*ap, uintmax_t);
    case KIT_PF_LEN_Z:
        return va_arg(*ap, size_t);
    // ptrdiff_t has no unsigned type: wrap it to size_t's width
    case KIT_PF_LEN_T:
        return (size_t)va_arg(*ap, ptrdiff_t);
    default:
        return va_arg(*ap, unsigned int);
    }
}

void kit_pf_convert(kit_pf_out *out, const kit_pf_spec *spec, va_list *ap,
                    const char *text, size_t len)
{
    unsigned char c;
    const char *s;
    const void *p;
    intmax_t n;
    uintmax_t u;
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
        n = signed_arg(spec, ap);
        // magnitude in unsigned arithmetic: no overflow even for the minimum
        kit_pf_number(out, spec, n < 0 ? 0 - (uintmax_t)n : (uintmax_t)n,
                      sign_prefix(spec, n < 0), 10, "0123456789");
        break;
    case 'u':
        kit_pf_number(out, spec, unsigned_arg(spec, ap), "", 10, "0123456789");
        break;
    case 'x':
        u = unsigned_arg(spec, ap);
        kit_pf_number(out, spec, u, hex_prefix(spec, u, "0x"), 16,
                      "0123456789abcdef");
        break;
    case 'X':
        u = unsigned_arg(spec, ap);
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
