#include "kit/print.h"
#include <stddef.h>

void kit_putendl_fd(char *s, int fd)
{
    if (s == NULL)
        return;
    kit_putstr_fd(s, fd);
    kit_putchar_fd('\n', fd);
}
