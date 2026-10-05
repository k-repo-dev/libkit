#include "kit/memory.h"
#include "kit_test.h"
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

int main(void)
{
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

    for (size_t src_off = 0; src_off < 8; src_off++)
        for (size_t dst_off = 0; dst_off < 8; dst_off++)
            for (size_t n = 0; n <= BUF_SIZE - 16; n++)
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

    return TEST_RESULT();
}
