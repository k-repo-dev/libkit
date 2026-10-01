#ifndef KIT_TEST_H
#define KIT_TEST_H

#include <stdio.h>

static int kit_test_failures = 0;

#define CHECK_INT(actual, expected)                                            \
    do {                                                                       \
        long long a_ = (actual);                                               \
        long long e_ = (expected);                                             \
        if (a_ != e_) {                                                        \
            fprintf(stderr, "%s:%d: %s was %lld, expected %lld\n", __FILE__,   \
                    __LINE__, #actual, a_, e_);                                \
            kit_test_failures++;                                               \
        }                                                                      \
    } while (0)

#define TEST_RESULT() (kit_test_failures == 0 ? 0 : 1)

#endif
