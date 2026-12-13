#ifndef KIT_STRING_H
#define KIT_STRING_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

size_t kit_strlen(const char *s);
size_t kit_strlcpy(char *dst, const char *src, size_t size);
size_t kit_strlcat(char *dst, const char *src, size_t size);
char *kit_strchr(const char *s, int c);
char *kit_strrchr(const char *s, int c);
int kit_strncmp(const char *s1, const char *s2, size_t n);
char *kit_strnstr(const char *big, const char *little, size_t len);
int kit_atoi(const char *nptr);
char *kit_strdup(const char *s);
char *kit_substr(char const *s, unsigned int start, size_t len);
char *kit_strjoin(char const *s1, char const *s2);
char *kit_strtrim(char const *s1, char const *set);
char **kit_split(char const *s, char c);
char *kit_itoa(int n);
char *kit_strmapi(char const *s, char (*f)(unsigned int, char));
void kit_striteri(char *s, void (*f)(unsigned int, char *));
size_t kit_strnlen(const char *s, size_t maxlen);

#ifdef __cplusplus
}
#endif

#endif
