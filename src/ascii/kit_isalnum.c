#include "kit/ascii.h"
#include "kit_ctype_table.h"

int kit_isalnum(int c)
{
    return kit_ctype_table[c + 1] &
           (KIT_CT_UPPER | KIT_CT_LOWER | KIT_CT_DIGIT);
}
