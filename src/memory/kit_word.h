#ifndef KIT_WORD_H
#define KIT_WORD_H

#include <stdint.h>

#ifdef __GNUC__
typedef uint64_t __attribute__((__may_alias__)) kit_word;
#endif

#endif
