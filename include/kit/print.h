#ifndef KIT_PRINT_H
#define KIT_PRINT_H

#include "kit/memory.h"
#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

void kit_putchar_fd(char c, int fd);
void kit_putstr_fd(char *s, int fd);
void kit_putendl_fd(char *s, int fd);
void kit_putnbr_fd(int n, int fd);

// Lets GCC and Clang check format strings against their arguments, as they
// do for printf: fmt is the format's parameter number, args the first
// argument's (0 for a va_list).
#ifdef __GNUC__
#define KIT_PRINTF_FORMAT(fmt, args)                                           \
    __attribute__((__format__(__printf__, fmt, args)))
#else
#define KIT_PRINTF_FORMAT(fmt, args)
#endif

// Unbuffered: every call writes straight to the fd, so mixing these with
// stdio's buffered printf can reorder the output.
int kit_vdprintf(int fd, const char *KIT_RESTRICT format, va_list ap)
    KIT_PRINTF_FORMAT(2, 0);
int kit_dprintf(int fd, const char *KIT_RESTRICT format, ...)
    KIT_PRINTF_FORMAT(2, 3);
int kit_printf(const char *KIT_RESTRICT format, ...) KIT_PRINTF_FORMAT(1, 2);

#ifdef __cplusplus
}
#endif

#endif
