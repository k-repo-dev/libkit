#define _XOPEN_SOURCE 700

#include "kit/print.h"
#include "kit_test.h"
#include <stdio.h>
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

    return TEST_RESULT();
}
