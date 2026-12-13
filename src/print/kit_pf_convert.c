#include "kit/string.h"
#include "kit_printf_internal.h"

void kit_pf_convert(kit_pf_out *out, const kit_pf_spec *spec, va_list *ap,
                    const char *text, size_t len)
{
    unsigned char c;
    const char *s;

    switch (spec->conv) {
    case '%':
        kit_pf_write(out, "%", 1);
        break;
    case 'c':
        c = (unsigned char)va_arg(*ap, int);
        kit_pf_write(out, (const char *)&c, 1);
        break;
    case 's':
        s = va_arg(*ap, const char *);
        if (s == NULL)
            s = "(null)";
        kit_pf_write(out, s, kit_strlen(s));
        break;
    default:
        kit_pf_write(out, text, len);
        break;
    }
}
