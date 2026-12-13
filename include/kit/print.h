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

// Unbuffered: every call writes straight to the fd, so mixing these with
// stdio's buffered printf can reorder the output.
int kit_vdprintf(int fd, const char *KIT_RESTRICT format, va_list ap);
int kit_dprintf(int fd, const char *KIT_RESTRICT format, ...);
int kit_printf(const char *KIT_RESTRICT format, ...);

#ifdef __cplusplus
}
#endif

#endif
