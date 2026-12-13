#include "kit/print.h"
#include "kit/string.h"
#include <unistd.h>

void kit_putstr_fd(char *s, int fd)
{
    if (s == NULL)
        return;
    // void function: a failed write can't be reported. Storing the result keeps
    // GCC's warn_unused_result quiet, which a (void) cast alone doesn't.
    ssize_t written = write(fd, s, kit_strlen(s));
    (void)written;
}
