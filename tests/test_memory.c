#include "kit/memory.h"
#include "kit_test.h"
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

    return TEST_RESULT();
}
