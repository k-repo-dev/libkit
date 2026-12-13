#include "kit/print.h"
#include <unistd.h>

void kit_putchar_fd(char c, int fd)
{
    // void function: a failed write can't be reported. Storing the result keeps
    // GCC's warn_unused_result quiet, which a (void) cast alone doesn't.
    ssize_t written = write(fd, &c, 1);
    (void)written;
}
