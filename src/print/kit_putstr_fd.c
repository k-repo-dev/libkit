#include "kit/print.h"
#include "kit/string.h"
#include <unistd.h>

void kit_putstr_fd(char *s, int fd)
{
    if (s == NULL)
        return;
    write(fd, s, kit_strlen(s));
}
