#define _XOPEN_SOURCE 700

#include "kit/ascii.h"
#include "kit_test.h"
#include <ctype.h>

int main(void)
{
    // EOF (-1) plus every unsigned char value: all valid inputs for ctype
    for (int c = -1; c <= 255; c++) {
        CHECK_INT(!!kit_isalpha(c), !!isalpha(c));
        CHECK_INT(!!kit_isdigit(c), !!isdigit(c));
        CHECK_INT(!!kit_isalnum(c), !!isalnum(c));
        CHECK_INT(!!kit_isprint(c), !!isprint(c));
        CHECK_INT(kit_toupper(c), toupper(c));
        CHECK_INT(kit_tolower(c), tolower(c));
    }

    for (int c = -300; c <= 300; c++) {
        CHECK_INT(!!kit_isascii(c), !!isascii(c));
    }

    return TEST_RESULT();
}
