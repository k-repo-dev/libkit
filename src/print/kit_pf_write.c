#include "kit_printf_internal.h"
#include <errno.h>
#include <limits.h>
#include <unistd.h>

void kit_pf_write(kit_pf_out *out, const char *s, size_t n)
{
    if (out->failed || n == 0)
        return;
    if (n > (size_t)INT_MAX - out->total) {
        errno = EOVERFLOW;
        out->failed = 1;
        return;
    }
    out->total += n;
    // write() may write fewer bytes than asked, so loop until all are out
    while (n > 0) {
        ssize_t written = write(out->fd, s, n);
        if (written <= 0) {
            out->failed = 1;
            return;
        }
        s += written;
        n -= (size_t)written;
    }
}
