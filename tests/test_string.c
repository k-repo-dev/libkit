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

static void test_strlcat_case(size_t dlen, size_t slen, size_t size)
{
    char src[SBUF];
    char expected[SBUF];
    char actual[SBUF];

    for (size_t i = 0; i < slen; i++)
        src[i] = (char)('a' + i % 26);
    src[slen] = '\0';

    for (size_t i = 0; i < SBUF; i++)
        expected[i] = actual[i] = (i < dlen) ? (char)('A' + i % 26) : '#';
    expected[dlen] = actual[dlen] = '\0';

    size_t dl = dlen < size ? dlen : size;
    if (dl < size) {
        size_t room = size - dl - 1;
        size_t copy = slen < room ? slen : room;
        memcpy(expected + dl, src, copy);
        expected[dl + copy] = '\0';
    }

    size_t ret = kit_strlcat(actual, src, size);

    CHECK_INT(ret, dl + slen);
    if (memcmp(expected, actual, SBUF) != 0) {
        fprintf(stderr, "kit_strlcat mismatch: dlen=%zu slen=%zu size=%zu\n",
                dlen, slen, size);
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

    for (size_t dlen = 0; dlen <= 20; dlen++)
        for (size_t slen = 0; slen <= 20; slen++)
            for (size_t size = 0; size <= 48; size++)
                test_strlcat_case(dlen, slen, size);

    char cat_short[10] = "chant";
    CHECK_INT(kit_strlcat(cat_short, "erelle", 10), 11);
    CHECK_INT(strcmp(cat_short, "chanterel"), 0);

    char cat_full[16] = "chant";
    CHECK_INT(kit_strlcat(cat_full, "erelle", 16), 11);
    CHECK_INT(strcmp(cat_full, "chanterelle"), 0);

    char *nonul = malloc(4);
    if (nonul != NULL) {
        memcpy(nonul, "abcd", 4);
        CHECK_INT(kit_strlcat(nonul, "xy", 4), 6);
        CHECK_INT(memcmp(nonul, "abcd", 4), 0);
    }
    free(nonul);

    return TEST_RESULT();
}
