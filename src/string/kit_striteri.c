#include "kit/string.h"

void kit_striteri(char *s, void (*f)(unsigned int, char *))
{
    if (s == NULL || f == NULL)
        return;
    for (unsigned int i = 0; s[i] != '\0'; i++)
        f(i, &s[i]);
}
