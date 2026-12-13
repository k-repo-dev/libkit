#include "kit/memory.h"
#include "kit_printf_internal.h"
#include <errno.h>
#include <limits.h>
#include <unistd.h>

int kit_pf_room(kit_pf_out *out, size_t n)
{
    if (out->failed)
        return 0;
    if (n > (size_t)INT_MAX - out->total) {
        errno = EOVERFLOW;
        out->failed = 1;
        return 0;
    }
    return 1;
}

void kit_pf_write(kit_pf_out *out, const char *s, size_t n)
{
    if (n == 0 || !kit_pf_room(out, n))
        return;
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

void kit_pf_pad(kit_pf_out *out, char c, size_t n)
{
    // chunks from a fixed array, so a huge width needs no big buffer
    char chunk[4096];

    kit_memset(chunk, c, n < sizeof chunk ? n : sizeof chunk);
    while (n > 0 && !out->failed) {
        size_t part = n < sizeof chunk ? n : sizeof chunk;
        kit_pf_write(out, chunk, part);
        n -= part;
    }
}

// build a small field in one buffer, so it goes out with a single write
static void small_field(kit_pf_out *out, const char *s, size_t len,
                        size_t split, size_t zeros, size_t pad, int left)
{
    char buf[KIT_PF_SMALL_FIELD];
    char *body = buf + (left ? pad : 0);

    kit_memset(buf, ' ', len + zeros + pad);
    kit_memcpy(body, s, split);
    kit_memset(body + split, '0', zeros);
    kit_memcpy(body + split + zeros, s + split, len - split);
    kit_pf_write(out, buf, len + zeros + pad);
}

void kit_pf_field(kit_pf_out *out, const kit_pf_spec *spec, const char *s,
                  size_t len, size_t split, size_t zeros)
{
    size_t body = len + zeros;
    size_t pad = (size_t)spec->width > body ? (size_t)spec->width - body : 0;

    // check the whole field first, so a huge width fails before any output
    if (!kit_pf_room(out, body + pad))
        return;
    if (body + pad <= KIT_PF_SMALL_FIELD) {
        small_field(out, s, len, split, zeros, pad,
                    !(spec->flags & KIT_PF_MINUS));
        return;
    }
    // a bigger field: padding and zeros in chunks, between separate writes
    if (!(spec->flags & KIT_PF_MINUS))
        kit_pf_pad(out, ' ', pad);
    if (zeros == 0) {
        kit_pf_write(out, s, len);
    } else {
        kit_pf_write(out, s, split);
        kit_pf_pad(out, '0', zeros);
        kit_pf_write(out, s + split, len - split);
    }
    if (spec->flags & KIT_PF_MINUS)
        kit_pf_pad(out, ' ', pad);
}
