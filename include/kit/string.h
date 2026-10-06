#ifndef KIT_STRING_H
#define KIT_STRING_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

size_t kit_strlen(const char *s);
size_t kit_strlcpy(char *dst, const char *src, size_t size);

#ifdef __cplusplus
}
#endif

#endif
