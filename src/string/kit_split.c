#include "kit/string.h"
#include <stdlib.h>

static size_t count_words(char const *s, char c)
{
    size_t count = 0;

    for (size_t i = 0; s[i] != '\0'; i++) {
        if (s[i] != c && (i == 0 || s[i - 1] == c))
            count++;
    }
    return count;
}

static char **free_words(char **words, size_t n)
{
    for (size_t i = 0; i < n; i++)
        free(words[i]);
    free((void *)words);
    return NULL;
}

char **kit_split(char const *s, char c)
{
    char **words;
    size_t n = 0;
    size_t i = 0;
    size_t start;

    if (s == NULL)
        return NULL;
    words = (char **)malloc((count_words(s, c) + 1) * sizeof(char *));
    if (words == NULL)
        return NULL;
    while (s[i] != '\0') {
        if (s[i] == c) {
            i++;
            continue;
        }
        start = i;
        while (s[i] != '\0' && s[i] != c)
            i++;
        words[n] = kit_substr(s, start, i - start);
        if (words[n] == NULL)
            return free_words(words, n);
        n++;
    }
    words[n] = NULL;
    return words;
}
