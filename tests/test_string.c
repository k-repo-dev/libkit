#include "kit/string.h"
#include "kit_test.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NCASES (sizeof(cases) / sizeof(cases[0]))
#define SBUF 64

static const char *cases[] = {
    "",
    "a",
    "chantarelle",
    "two words",
    "line\nbreak\ttab",
    "\xff\xfe high bytes",
    ("a much longer string that goes well past sixteen or thirty-two "
     "bytes, so it covers more than one machine word"),
};

static void test_strlcpy_case(size_t len, size_t size)
{
    char src[SBUF];
    char expected[SBUF];
    char actual[SBUF];

    for (size_t i = 0; i < len; i++)
        src[i] = (char)('a' + i % 26);
    src[len] = '\0';

    for (size_t i = 0; i < SBUF; i++)
        expected[i] = actual[i] = '#';

    if (size > 0) {
        size_t copy = len < size - 1 ? len : size - 1;
        memcpy(expected, src, copy);
        expected[copy] = '\0';
    }

    size_t ret = kit_strlcpy(actual, src, size);

    CHECK_INT(ret, len);
    if (memcmp(expected, actual, SBUF) != 0) {
        fprintf(stderr, "kit_strlcpy mismatch: len=%zu size=%zu\n", len, size);
        kit_test_failures++;
    }
}

int main(void)
{
    for (size_t i = 0; i < NCASES; i++)
        CHECK_INT(kit_strlen(cases[i]), strlen(cases[i]));

    for (size_t len = 0; len <= 40; len++)
        for (size_t size = 0; size <= 48; size++)
            test_strlcpy_case(len, size);

    char buf[16];
    CHECK_INT(kit_strlcpy(buf, "chanterelle", 6), 11);
    CHECK_INT(strcmp(buf, "chant"), 0);
    CHECK_INT(kit_strlcpy(buf, "chanterelle", 12), 11);
    CHECK_INT(strcmp(buf, "chanterelle"), 0);

    char *hsrc = malloc(12);
    char *hdst = malloc(6);
    if (hsrc != NULL && hdst != NULL) {
        memcpy(hsrc, "chanterelle", 12);
        kit_strlcpy(hdst, hsrc, 6);
    }
    free(hsrc);
    free(hdst);

    return TEST_RESULT();
}
