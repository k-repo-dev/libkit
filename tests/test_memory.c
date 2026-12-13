#include "kit/memory.h"
#include "kit_test.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUF_SIZE 96

static void test_memset_case(size_t offset, size_t n, int c)
{
    unsigned char expected[BUF_SIZE];
    unsigned char actual[BUF_SIZE];

    for (size_t i = 0; i < BUF_SIZE; i++)
        expected[i] = actual[i] = (unsigned char)(i * 7 + 3);

    memset(expected + offset, c, n);
    void *ret = kit_memset(actual + offset, c, n);

    CHECK_INT(ret == actual + offset, 1);
    if (memcmp(expected, actual, BUF_SIZE) != 0) {
        fprintf(stderr, "kit_memset mismatch: offset=%zu n=%zu c=%d\n", offset,
                n, c);
        kit_test_failures++;
    }
}

static void test_memcpy_case(size_t src_off, size_t dst_off, size_t n)
{
    unsigned char src[BUF_SIZE];
    unsigned char src_before[BUF_SIZE];
    unsigned char expected[BUF_SIZE];
    unsigned char actual[BUF_SIZE];

    for (size_t i = 0; i < BUF_SIZE; i++) {
        src[i] = (i % 5 == 0) ? 0 : (unsigned char)(i * 37 + 11);
        expected[i] = actual[i] = (unsigned char)(i * 7 + 3);
    }
    memcpy(src_before, src, BUF_SIZE);

    memcpy(expected + dst_off, src + src_off, n);
    void *ret = kit_memcpy(actual + dst_off, src + src_off, n);

    CHECK_INT(ret == actual + dst_off, 1);
    CHECK_INT(memcmp(src, src_before, BUF_SIZE), 0);
    if (memcmp(expected, actual, BUF_SIZE) != 0) {
        fprintf(stderr, "kit_memcpy mismatch: src_off=%zu dst_off=%zu n=%zu\n",
                src_off, dst_off, n);
        kit_test_failures++;
    }
}

static void test_memmove_case(size_t src_off, size_t dst_off, size_t n)
{
    unsigned char expected[BUF_SIZE];
    unsigned char actual[BUF_SIZE];

    for (size_t i = 0; i < BUF_SIZE; i++)
        expected[i] = actual[i] = (unsigned char)(i * 37);

    memmove(expected + dst_off, expected + src_off, n);
    void *ret = kit_memmove(actual + dst_off, actual + src_off, n);

    CHECK_INT(ret == actual + dst_off, 1);
    if (memcmp(expected, actual, BUF_SIZE) != 0) {
        fprintf(stderr, "kit_memmove mismatch: src_off=%zu dst_off=%zu n=%zu\n",
                src_off, dst_off, n);
        kit_test_failures++;
    }
}

static long long mpos(const void *base, const void *p)
{
    return p == NULL ? -1
                     : (long long)((const unsigned char *)p -
                                   (const unsigned char *)base);
}

static void test_memchr_case(const unsigned char *buf, size_t n, int c)
{
    long long expected = mpos(buf, memchr(buf, c, n));
    long long actual = mpos(buf, kit_memchr(buf, c, n));

    if (expected != actual) {
        fprintf(stderr,
                "kit_memchr mismatch: n=%zu c=%d: got %lld, expected %lld\n", n,
                c, actual, expected);
        kit_test_failures++;
    }
}

static int sign(int x)
{
    return (x > 0) - (x < 0);
}

static void test_memcmp_case(size_t off, size_t n, size_t diff, unsigned char x,
                             unsigned char y)
{
    unsigned char a[BUF_SIZE];
    unsigned char b[BUF_SIZE];

    for (size_t i = 0; i < BUF_SIZE; i++)
        a[i] = b[i] = (i % 5 == 0) ? 0 : (unsigned char)(i * 37 + 11);
    a[off + diff] = x;
    b[off + diff] = y;

    int expected = sign(memcmp(a + off, b + off, n));
    int actual = sign(kit_memcmp(a + off, b + off, n));

    if (expected != actual) {
        fprintf(stderr,
                "kit_memcmp mismatch: off=%zu n=%zu diff=%zu x=%d y=%d: got "
                "%d, expected %d\n",
                off, n, diff, x, y, actual, expected);
        kit_test_failures++;
    }
}

static void test_calloc_case(size_t nmemb, size_t size)
{
    size_t total = nmemb * size;

    // leave a dirty freed block behind so malloc may hand it back unzeroed
    unsigned char *dirty = malloc(total);
    if (dirty != NULL) {
        memset(dirty, 0xa5, total);
        free(dirty);
    }

    unsigned char *actual = kit_calloc(nmemb, size);
    unsigned char *expected = calloc(nmemb, size);

    if (total > 0 && actual == NULL) {
        fprintf(stderr, "kit_calloc mismatch: nmemb=%zu size=%zu: got NULL\n",
                nmemb, size);
        kit_test_failures++;
    } else if (total > 0 && expected != NULL &&
               memcmp(actual, expected, total) != 0) {
        fprintf(stderr, "kit_calloc mismatch: nmemb=%zu size=%zu: not zeroed\n",
                nmemb, size);
        kit_test_failures++;
    }
    // touch every byte: ASan flags a block smaller than nmemb * size
    if (actual != NULL)
        memset(actual, 'k', total);
    free(actual);
    free(expected);
}

int main(void)
{
    // kit_memset
    const int values[] = {0, 'A', 255, -1, 0x141};

    for (size_t v = 0; v < sizeof values / sizeof values[0]; v++)
        for (size_t offset = 0; offset < 8; offset++)
            for (size_t n = 0; offset + n <= BUF_SIZE - 8; n++)
                test_memset_case(offset, n, values[v]);

    // exact-size heap buffer: ASan flags any write past the end
    unsigned char *p = malloc(17);
    if (p != NULL) {
        kit_memset(p, 'x', 17);
        free(p);
    }

    // kit_memcpy
    for (size_t src_off = 0; src_off < 8; src_off++)
        for (size_t dst_off = 0; dst_off < 8; dst_off++)
            for (size_t n = 0; n <= BUF_SIZE - 16; n++)
                test_memcpy_case(src_off, dst_off, n);

    unsigned char *hs = malloc(17);
    unsigned char *hd = malloc(17);
    if (hs != NULL && hd != NULL) {
        memset(hs, 'k', 17);
        kit_memcpy(hd, hs, 17);
    }
    free(hs);
    free(hd);

    // kit_memmove: offsets 0-23, so src and dest are also 8 or 16 bytes apart
    // (same alignment), which is when the word loops run
    for (size_t src_off = 0; src_off < 24; src_off++)
        for (size_t dst_off = 0; dst_off < 24; dst_off++)
            for (size_t n = 0; n <= BUF_SIZE - 24; n++)
                test_memmove_case(src_off, dst_off, n);

    unsigned char right[] = "abcdef";
    kit_memmove(right + 2, right, 4);
    CHECK_INT(memcmp(right, "ababcd", 6), 0);

    unsigned char left[] = "abcdef";
    kit_memmove(left, left + 2, 4);
    CHECK_INT(memcmp(left, "cdefef", 6), 0);

    unsigned char *m = malloc(17);
    if (m != NULL) {
        memset(m, 'k', 17);
        kit_memmove(m + 1, m, 16);
        kit_memmove(m, m + 1, 16);
        free(m);
    }

    // kit_memchr
    unsigned char every[256];
    for (size_t i = 0; i < 256; i++)
        every[i] = (unsigned char)(i * 37);

    for (size_t n = 0; n <= 256; n++)
        for (int c = -1; c <= 511; c++)
            test_memchr_case(every, n, c);

    const unsigned char repeats[] = {'a', 'b', 0, 'a', 'b', 0, 'a', 'b'};
    for (size_t n = 0; n <= sizeof repeats; n++)
        for (int c = -1; c <= 511; c++)
            test_memchr_case(repeats, n, c);

    const unsigned char blob[] = {'c', 'h', 'a', 'n', 't', 0, 'e', 'r', 'e'};
    CHECK_INT(mpos(blob, kit_memchr(blob, 'e', 9)), 6);
    CHECK_INT(mpos(blob, kit_memchr(blob, '\0', 9)), 5);
    CHECK_INT(mpos(blob, kit_memchr(blob, 'e', 6)), -1);
    CHECK_INT(mpos(blob, kit_memchr(blob, 'e', 0)), -1);
    CHECK_INT(mpos(blob, kit_memchr(blob, 'c' + 256, 9)), 0);

    unsigned char *raw = malloc(4);
    if (raw != NULL) {
        memcpy(raw, "abcd", 4);
        CHECK_INT(mpos(raw, kit_memchr(raw, 'z', 4)), -1);
        CHECK_INT(mpos(raw, kit_memchr(raw, 'b', 100)), 1);
    }
    free(raw);

    // kit_memcmp
    const unsigned char bytes[] = {0, 1, 'a', 'b', 0x7f, 0x80, 0xfe, 0xff};
    size_t nbytes = sizeof bytes / sizeof bytes[0];

    for (size_t off = 0; off < 8; off++)
        for (size_t n = 0; n <= 24; n++)
            for (size_t diff = 0; diff < 32; diff++)
                for (size_t x = 0; x < nbytes; x++)
                    for (size_t y = 0; y < nbytes; y++)
                        test_memcmp_case(off, n, diff, bytes[x], bytes[y]);

    const unsigned char cmp1[] = {'a', 'b', 0, 'c', 'd'};
    const unsigned char cmp2[] = {'a', 'b', 0, 'c', 'e'};
    CHECK_INT(sign(kit_memcmp(cmp1, cmp2, 5)), -1);
    CHECK_INT(sign(kit_memcmp(cmp2, cmp1, 5)), 1);
    CHECK_INT(sign(kit_memcmp(cmp1, cmp2, 4)), 0);
    CHECK_INT(sign(kit_memcmp(cmp1, cmp2, 0)), 0);
    CHECK_INT(sign(kit_memcmp("\x80", "\x7f", 1)), 1);
    CHECK_INT(sign(kit_memcmp("\xff", "\x00", 1)), 1);
    CHECK_INT(sign(kit_memcmp(cmp1, cmp1, 5)), 0);

    unsigned char *c1 = malloc(4);
    unsigned char *c2 = malloc(4);
    if (c1 != NULL && c2 != NULL) {
        memcpy(c1, "abcd", 4);
        memcpy(c2, "abcd", 4);
        CHECK_INT(sign(kit_memcmp(c1, c2, 4)), 0);
        c2[3] = 'e';
        CHECK_INT(sign(kit_memcmp(c1, c2, 4)), -1);
        CHECK_INT(sign(kit_memcmp(c1, c2, 3)), 0);
    }
    free(c1);
    free(c2);

    // kit_calloc
    const size_t sizes[] = {0, 1, 2, 3, 4, 7, 8, 16, sizeof(long double), 100};

    for (size_t nmemb = 0; nmemb <= 20; nmemb++)
        for (size_t s = 0; s < sizeof sizes / sizeof sizes[0]; s++)
            test_calloc_case(nmemb, sizes[s]);
    test_calloc_case(1000, 1000);
    test_calloc_case(1, 1 << 20);

    // nmemb * size overflows size_t: must fail, not allocate a short block
    CHECK_INT(kit_calloc(SIZE_MAX, 2) == NULL, 1);
    CHECK_INT(kit_calloc(2, SIZE_MAX) == NULL, 1);
    CHECK_INT(kit_calloc(SIZE_MAX / 2 + 1, 2) == NULL, 1);
    CHECK_INT(kit_calloc(SIZE_MAX, SIZE_MAX) == NULL, 1);
    CHECK_INT(kit_calloc((SIZE_MAX >> 4) + 1, 16) == NULL, 1);

    // ...and set errno to ENOMEM, like calloc(3)
    errno = 0;
    CHECK_INT(kit_calloc(SIZE_MAX, 2) == NULL, 1);
    CHECK_INT(errno, ENOMEM);
    errno = 0;
    CHECK_INT(kit_calloc(2, SIZE_MAX) == NULL, 1);
    CHECK_INT(errno, ENOMEM);

    // zero-sized requests give NULL or a pointer free() accepts
    free(kit_calloc(0, 0));
    free(kit_calloc(0, 16));
    free(kit_calloc(16, 0));

    int *ints = kit_calloc(5, sizeof(int));
    if (ints != NULL) {
        for (size_t i = 0; i < 5; i++)
            CHECK_INT(ints[i], 0);
        ints[4] = 42;
        CHECK_INT(ints[4], 42);
    }
    free(ints);

    return TEST_RESULT();
}
