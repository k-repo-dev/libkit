#ifndef KIT_WORD_H
#define KIT_WORD_H

#include <stdint.h>

// Private to the library: the word type of the word-at-a-time functions.
// may_alias: a word access may alias whatever type the buffer really holds,
// so it is valid for any buffer, not only malloc'd memory (GCC and Clang).
// Other compilers don't get it, and those functions use only byte loops.
#ifdef __GNUC__
typedef uint64_t __attribute__((__may_alias__)) kit_word;
#endif

#endif
