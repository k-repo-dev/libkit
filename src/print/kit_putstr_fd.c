#include "kit/print.h"
#include "kit/string.h"
#include <unistd.h>

void kit_putstr_fd(char *s, int fd)
{
    if (s == NULL)
        return;
    ssize_t written = write(fd, s, kit_strlen(s));
    (void)written;
}
