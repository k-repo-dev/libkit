#include "kit/print.h"
#include <unistd.h>

void kit_putchar_fd(char c, int fd)
{
    write(fd, &c, 1);
}
