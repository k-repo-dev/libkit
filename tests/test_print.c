#define _XOPEN_SOURCE 700

#include "kit/print.h"
#include "kit_test.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// read everything written to the pipe, after its write end is closed
static size_t read_all(int fd, char *buf, size_t size)
{
    size_t total = 0;
    ssize_t n;

    while (total < size && (n = read(fd, buf + total, size - total)) > 0)
        total += (size_t)n;
    return total;
}

static void test_putchar_fd_case(char c)
{
    int fds[2];
    char buf[8];

    if (pipe(fds) != 0) {
        fprintf(stderr, "pipe failed\n");
        kit_test_failures++;
        return;
    }
    kit_putchar_fd(c, fds[1]);
    close(fds[1]);
    size_t n = read_all(fds[0], buf, sizeof buf);
    close(fds[0]);

    if (n != 1 || buf[0] != c) {
        fprintf(stderr, "kit_putchar_fd mismatch: c=%d: got %zu bytes\n", c, n);
        kit_test_failures++;
    }
}

#define OUT_SIZE 4200

static void test_putstr_fd_case(const char *s)
{
    int fds[2];
    static char buf[OUT_SIZE];
    size_t len = strlen(s);
    // exact-size copy: ASan flags any read past the '\0'
    char *copy = malloc(len + 1);

    if (copy == NULL || pipe(fds) != 0) {
        fprintf(stderr, "setup failed\n");
        kit_test_failures++;
        free(copy);
        return;
    }
    memcpy(copy, s, len + 1);
    kit_putstr_fd(copy, fds[1]);
    close(fds[1]);
    size_t n = read_all(fds[0], buf, sizeof buf);
    close(fds[0]);
    free(copy);

    if (n != len || memcmp(buf, s, len) != 0) {
        fprintf(stderr, "kit_putstr_fd mismatch: len=%zu: got %zu bytes\n", len,
                n);
        kit_test_failures++;
    }
}

static void test_putendl_fd_case(const char *s)
{
    int fds[2];
    static char buf[OUT_SIZE];
    size_t len = strlen(s);
    // exact-size copy: ASan flags any read past the '\0'
    char *copy = malloc(len + 1);

    if (copy == NULL || pipe(fds) != 0) {
        fprintf(stderr, "setup failed\n");
        kit_test_failures++;
        free(copy);
        return;
    }
    memcpy(copy, s, len + 1);
    kit_putendl_fd(copy, fds[1]);
    close(fds[1]);
    size_t n = read_all(fds[0], buf, sizeof buf);
    close(fds[0]);
    free(copy);

    if (n != len + 1 || memcmp(buf, s, len) != 0 || buf[len] != '\n') {
        fprintf(stderr, "kit_putendl_fd mismatch: len=%zu: got %zu bytes\n",
                len, n);
        kit_test_failures++;
    }
}

static void test_putnbr_fd_case(int nbr)
{
    int fds[2];
    char expected[32];
    char buf[32];
    size_t len = (size_t)snprintf(expected, sizeof expected, "%d", nbr);

    if (pipe(fds) != 0) {
        fprintf(stderr, "pipe failed\n");
        kit_test_failures++;
        return;
    }
    kit_putnbr_fd(nbr, fds[1]);
    close(fds[1]);
    size_t n = read_all(fds[0], buf, sizeof buf);
    close(fds[0]);

    if (n != len || memcmp(buf, expected, len) != 0) {
        fprintf(stderr, "kit_putnbr_fd mismatch: n=%d: got \"%.*s\"\n", nbr,
                (int)n, buf);
        kit_test_failures++;
    }
}

int main(void)
{
    // kit_putchar_fd
    for (int i = 0; i < 256; i++)
        test_putchar_fd_case((char)i);

    int fds[2];
    char buf[16];
    if (pipe(fds) == 0) {
        const char *word = "chant";
        for (size_t i = 0; word[i] != '\0'; i++)
            kit_putchar_fd(word[i], fds[1]);
        close(fds[1]);
        size_t n = read_all(fds[0], buf, sizeof buf);
        close(fds[0]);
        CHECK_INT(n, 5);
        CHECK_INT(memcmp(buf, "chant", 5), 0);
    }

    // an invalid fd: write fails, nothing crashes
    kit_putchar_fd('x', -1);

    // kit_putstr_fd
    char all[256];
    for (int i = 1; i <= 255; i++)
        all[i - 1] = (char)i;
    all[255] = '\0';

    static char longest[4001];
    for (size_t i = 0; i < 4000; i++)
        longest[i] = (char)('a' + i % 26);
    longest[4000] = '\0';

    const char *strs[] = {
        "",  "a",     "chanterelle", "line\nbreak\ttab", "\xff\xfe high",
        all, longest,
    };
    for (size_t i = 0; i < sizeof strs / sizeof strs[0]; i++)
        test_putstr_fd_case(strs[i]);

    // stops at the first '\0'
    char embedded[] = "ab\0cd";
    if (pipe(fds) == 0) {
        kit_putstr_fd(embedded, fds[1]);
        close(fds[1]);
        size_t n = read_all(fds[0], buf, sizeof buf);
        close(fds[0]);
        CHECK_INT(n, 2);
        CHECK_INT(memcmp(buf, "ab", 2), 0);
    }

    // NULL s: writes nothing, nothing crashes
    if (pipe(fds) == 0) {
        kit_putstr_fd(NULL, fds[1]);
        close(fds[1]);
        CHECK_INT(read_all(fds[0], buf, sizeof buf), 0);
        close(fds[0]);
    }

    char word[] = "chant";
    kit_putstr_fd(word, -1);

    // kit_putendl_fd
    for (size_t i = 0; i < sizeof strs / sizeof strs[0]; i++)
        test_putendl_fd_case(strs[i]);

    // stops at the first '\0', then the newline
    if (pipe(fds) == 0) {
        kit_putendl_fd(embedded, fds[1]);
        close(fds[1]);
        size_t n = read_all(fds[0], buf, sizeof buf);
        close(fds[0]);
        CHECK_INT(n, 3);
        CHECK_INT(memcmp(buf, "ab\n", 3), 0);
    }

    // two calls: two lines, in order
    if (pipe(fds) == 0) {
        kit_putendl_fd(word, fds[1]);
        kit_putendl_fd(word, fds[1]);
        close(fds[1]);
        size_t n = read_all(fds[0], buf, sizeof buf);
        close(fds[0]);
        CHECK_INT(n, 12);
        CHECK_INT(memcmp(buf, "chant\nchant\n", 12), 0);
    }

    // NULL s: writes nothing at all, not even the newline
    if (pipe(fds) == 0) {
        kit_putendl_fd(NULL, fds[1]);
        close(fds[1]);
        CHECK_INT(read_all(fds[0], buf, sizeof buf), 0);
        close(fds[0]);
    }

    kit_putendl_fd(word, -1);

    // kit_putnbr_fd
    for (int n = -1100; n <= 1100; n++)
        test_putnbr_fd_case(n);
    for (long long v = INT_MIN; v <= INT_MAX; v += 65521)
        test_putnbr_fd_case((int)v);
    for (long long p = 1; p <= INT_MAX; p *= 10) {
        // around every power of ten, where the digit count changes
        test_putnbr_fd_case((int)p - 1);
        test_putnbr_fd_case((int)p);
        test_putnbr_fd_case((int)-p);
        test_putnbr_fd_case((int)(1 - p));
    }
    test_putnbr_fd_case(INT_MAX);
    test_putnbr_fd_case(INT_MIN);
    test_putnbr_fd_case(INT_MIN + 1);

    // three calls: digits back to back, in order, nothing else
    if (pipe(fds) == 0) {
        kit_putnbr_fd(-42, fds[1]);
        kit_putnbr_fd(0, fds[1]);
        kit_putnbr_fd(INT_MIN, fds[1]);
        close(fds[1]);
        size_t n = read_all(fds[0], buf, sizeof buf);
        close(fds[0]);
        CHECK_INT(n, 15);
        CHECK_INT(memcmp(buf, "-420-2147483648", 15), 0);
    }

    kit_putnbr_fd(42, -1);

    return TEST_RESULT();
}
