#ifndef KIT_PRINTF_INTERNAL_H
#define KIT_PRINTF_INTERNAL_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#define KIT_PF_MINUS 0x01
#define KIT_PF_ZERO 0x02
#define KIT_PF_HASH 0x04
#define KIT_PF_PLUS 0x08
#define KIT_PF_SPACE 0x10

typedef enum kit_pf_length {
    KIT_PF_LEN_NONE,
    KIT_PF_LEN_HH,
    KIT_PF_LEN_H,
    KIT_PF_LEN_L,
    KIT_PF_LEN_LL,
    KIT_PF_LEN_Z,
    KIT_PF_LEN_J,
    KIT_PF_LEN_T
} kit_pf_length;

typedef struct kit_pf_spec {
    unsigned int flags;
    int width;
    int precision;
    kit_pf_length length;
    char conv;
} kit_pf_spec;

typedef struct kit_pf_out {
    int fd;
    size_t total;
    int failed;
} kit_pf_out;

int kit_pf_room(kit_pf_out *out, size_t n);
void kit_pf_write(kit_pf_out *out, const char *s, size_t n);
#define KIT_PF_SMALL_FIELD 256

void kit_pf_pad(kit_pf_out *out, char c, size_t n);
void kit_pf_field(kit_pf_out *out, const kit_pf_spec *spec, const char *s,
                  size_t len, size_t split, size_t zeros);
const char *kit_pf_parse(const char *format, kit_pf_spec *spec, va_list *ap);
void kit_pf_convert(kit_pf_out *out, const kit_pf_spec *spec, va_list *ap,
                    const char *text, size_t len);

#define KIT_PF_PREFIX_MAX 2

void kit_pf_number(kit_pf_out *out, const kit_pf_spec *spec, uintmax_t value,
                   const char *prefix, unsigned int base, const char *digits);

#endif
