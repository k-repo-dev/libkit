# libkit and the Power of Ten

A learning reference: how libkit relates to NASA/JPL's
["The Power of Ten: Rules for Developing Safety-Critical Code"](https://spinroot.com/gerard/pdf/P10.pdf)
(Gerard J. Holzmann, 2006).

libkit is not safety-critical code. Most of its functions copy the interface of
a libc function, and some of the rules can't be followed without changing that
interface. Where libkit breaks a rule, it does so on purpose.

## The rules

| # | Rule | libkit |
|---|------|--------|
| 1 | Simple control flow: no `goto`, `setjmp`/`longjmp` or recursion | Follows |
| 2 | Every loop has a fixed upper bound | Breaks, by design |
| 3 | No dynamic memory allocation after initialization | Breaks, by design |
| 4 | No function longer than about 60 lines (one printed page) | Follows |
| 5 | At least two assertions per function on average | Doesn't follow |
| 6 | Declare data at the smallest possible scope | Mostly follows |
| 7 | Check every non-void return value; validate parameters | Partly follows |
| 8 | Preprocessor only for includes and simple macros | Follows |
| 9 | One level of pointer dereferencing; no function pointers | Breaks, by design |
| 10 | All warnings on, pedantic, zero warnings; static analysis | Follows |

## Rule by rule

**1. Simple control flow: follows.** No `goto`, `setjmp`/`longjmp` or recursion
anywhere in `src/`. The list functions (`kit_lstclear`, `kit_lstmap`, …) walk
the list with loops, not recursion.

**2. Fixed loop bounds: breaks, by design.** `kit_strlen`, `kit_strchr`,
`kit_strdup`, `kit_split` and the other string functions loop until they find
`'\0'`, like their libc originals; the list functions loop until `NULL`. The
bound depends on the input, not on a constant. `kit_strnlen` is the bounded
alternative for strings: it never looks past `maxlen` bytes. Functions that
take a length (`kit_memset`, `kit_memcpy`, `kit_strlcpy`, `kit_strnstr`, …) are
bounded by it.

**3. No dynamic allocation after initialization: breaks, by design.**
`kit_calloc`, `kit_strdup`, `kit_substr`, `kit_strjoin`, `kit_strtrim`,
`kit_split`, `kit_itoa`, `kit_strmapi`, `kit_lstnew` and `kit_lstmap` exist to
allocate memory. What libkit does instead: every `malloc` result is checked,
partial work is freed on failure, and `tests/test_alloc_fail.c` fails each
allocation in turn to prove it.

**4. Short functions: follows.** The longest function is `kit_memmove` at 35
lines. Most are under 20. (The generated table in `kit_ctype_table.c` is data,
not a function.)

**5. Assertion density: doesn't follow.** `src/` has no `assert`. Functions
with a libc original treat bad input as undefined behaviour, like libc;
functions without one return `NULL` or do nothing on a `NULL` pointer instead
of asserting. The checking happens outside the library: differential tests
against libc, sanitizer builds, and fuzzing (`fuzz/`).

**6. Smallest scope: mostly follows.** Loop variables are declared in the `for`
statement. Some functions still declare their other locals at the top of the
function rather than where they are first used.

**7. Check return values, validate parameters: partly follows.**
- Every `malloc` return value is checked.
- The three `write` calls in the print module ignore their return value
  (issue #115). Those functions return `void`, so they can't report an error.
- Functions with no libc original check their pointer parameters for `NULL`.
  Functions with a libc original don't, to match libc.

**8. Limited preprocessor: follows.** The library uses the preprocessor for
header guards, the `extern "C"` blocks for C++, `KIT_RESTRICT`, the ctype flag
constants, and one `#ifdef __GNUC__` around the word-at-a-time code in
`kit_memset`, `kit_memcpy` and `kit_memmove`. No token pasting, no variadic or
function-like macros. (The test helper `CHECK_INT` in `tests/kit_test.h` is a
function-like macro, but it isn't part of the library.)

**9. One level of dereferencing, no function pointers: breaks, by design.**
`kit_lstadd_front`, `kit_lstadd_back` and `kit_lstclear` take a `kit_list **`
so they can change the caller's list head. `kit_lstdelone`, `kit_lstclear`,
`kit_lstiter` and `kit_lstmap` take callbacks (`del`, `f`), and so do
`kit_strmapi` and `kit_striteri`. `kit_split` returns a `char **`. All of these
are part of the functions' specified interfaces.

**10. Warnings and static analysis: follows.**
- The library and the tests build with `-Wall -Wextra -Wpedantic -Werror`, so
  there are zero warnings.
- CI runs on every push: GCC and Clang on Linux, Clang on macOS, a
  shared-library build, an ASan + UBSan build, clang-tidy (`bugprone-*`,
  `clang-analyzer-*`, warnings as errors), and 60 seconds of libFuzzer.
- The one suppression is a `NOLINT` in `kit_calloc` with its reason next to it.
