#include "kit/string.h"
#include "kit_test.h"
#include <string.h>

static const char *cases[] = {
    "",
    "a",
    "chantarelle",
    "two words",
    "line\nbreak\ttab",
    "\xff\xfe high bytes",
    ("a much longer string that goes well past sixteen or thirty-two "
     "bytes, so it covers more than one machine word"),
};

#define NCASES (sizeof(cases) / sizeof(cases[0]))

int main(void)
{
    for (size_t i = 0; i < NCASES; i++)
        CHECK_INT(kit_strlen(cases[i]), strlen(cases[i]));

    return TEST_RESULT();
}
