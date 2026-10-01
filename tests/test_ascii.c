#include "kit/ascii.h"
#include "kit_test.h"
#include <ctype.h>

int main(void)
{
    // EOF (-1) plus every unsigned char value: all valid inputs for ctype
    for (int c = -1; c <= 255; c++) {
        CHECK_INT(!!kit_isalpha(c), !!isalpha(c));
        CHECK_INT(!!kit_isdigit(c), !!isdigit(c));
    }
    return TEST_RESULT();
}
