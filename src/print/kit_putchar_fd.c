#include "kit/print.h"
#include <unistd.h>

void kit_putchar_fd(char c, int fd)
{
    ssize_t written = write(fd, &c, 1);
    (void)written;
}
