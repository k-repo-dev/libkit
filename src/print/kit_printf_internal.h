#ifndef KIT_PRINTF_INTERNAL_H
#define KIT_PRINTF_INTERNAL_H

// Private to the library: shared by kit_vdprintf and its helpers.
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

// flag bits in kit_pf_spec.flags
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

// one conversion spec, e.g. "%-08.3lx"
typedef struct kit_pf_spec {
    unsigned int flags;   // KIT_PF_ bits
    int width;            // 0 when not given
    int precision;        // -1 when not given
    kit_pf_length length; // KIT_PF_LEN_NONE when not given
    char conv; // conversion character; '\0' for a lone '%' at the end
} kit_pf_spec;

// output state of one kit_vdprintf call
typedef struct kit_pf_out {
    int fd;
    size_t total; // bytes written so far, never more than INT_MAX
    int failed;   // set once a write fails or the total would pass INT_MAX
} kit_pf_out;

// 1 if n more bytes keep the total within INT_MAX; else fail with EOVERFLOW
int kit_pf_room(kit_pf_out *out, size_t n);
// write all n bytes, or set out->failed (errno from write, or EOVERFLOW)
void kit_pf_write(kit_pf_out *out, const char *s, size_t n);
// fields up to this size are written with one write() call
#define KIT_PF_SMALL_FIELD 256

// write n copies of c
void kit_pf_pad(kit_pf_out *out, char c, size_t n);
// write s padded with spaces to the spec's width (on the right with -), with
// zeros '0's inserted after its first split bytes (a number's prefix)
void kit_pf_field(kit_pf_out *out, const kit_pf_spec *spec, const char *s,
                  size_t len, size_t split, size_t zeros);
// parse the spec after a '%', reading * widths and precisions from ap;
// returns the position after it, or NULL if the width or precision doesn't
// fit in an int
const char *kit_pf_parse(const char *format, kit_pf_spec *spec, va_list *ap);
// print one conversion; text/len is the whole spec, printed as-is if unknown
void kit_pf_convert(kit_pf_out *out, const kit_pf_spec *spec, va_list *ap,
                    const char *text, size_t len);

// longest prefix kit_pf_number takes ("0x", or a sign)
#define KIT_PF_PREFIX_MAX 2

// print prefix (e.g. "-" or "0x"), then value in base using digits[0..base-1]:
// the number code shared by d i u x X p
void kit_pf_number(kit_pf_out *out, const kit_pf_spec *spec, uintmax_t value,
                   const char *prefix, unsigned int base, const char *digits);

#endif
