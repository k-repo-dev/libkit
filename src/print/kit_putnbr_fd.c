#include "kit/print.h"
#include <stddef.h>
#include <unistd.h>

void kit_putnbr_fd(int n, int fd)
{
    unsigned int m = (n < 0) ? 0u - (unsigned int)n : (unsigned int)n;
    char buf[sizeof(int) * 3 + 1];
    size_t i = sizeof buf;

    do {
        buf[--i] = (char)('0' + m % 10);
        m /= 10;
    } while (m != 0);
    if (n < 0)
        buf[--i] = '-';
    ssize_t written = write(fd, buf + i, sizeof buf - i);
    (void)written;
}
