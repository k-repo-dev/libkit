#include "kit/string.h"
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// libFuzzer calls this with random bytes; any disagreement with libc aborts
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    char *s = malloc(size + 1);

    if (s == NULL)
        return 0;
    memcpy(s, data, size);
    s[size] = '\0';
    if (kit_strlen(s) != strlen(s))
        abort();
    free(s);
    return 0;
}
