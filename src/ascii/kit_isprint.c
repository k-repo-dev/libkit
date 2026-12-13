#include "kit/ascii.h"
#include "kit_ctype_table.h"

int kit_isprint(int c)
{
    return kit_ctype_table[c + 1] & KIT_CT_PRINT;
}
