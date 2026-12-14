# libkit: notes for Claude

A hand-written C11 reimplementation of libc functions, plus extra string, list and
fd-print helpers. The owner writes this to learn C and agentic workflows. Keep every
change small, easy to review, and in the style already here.

## Build, test, format
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build
    ctest --test-dir build --output-on-failure
    # sanitizer build (CI runs it too)
    cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DKIT_SANITIZE=ON
    cmake --build build-asan && ctest --test-dir build-asan --output-on-failure
    # formatting (pre-commit hook + CI)
    clang-format-18 --dry-run --Werror $(git ls-files '*.c' '*.h' '*.cpp')

- `-Wall -Wextra -Wpedantic -Werror` is on for the library and the tests, so any warning breaks the build.
- CI runs the Linux builds (GCC, Clang, sanitizer, shared library) on every PR;
  macOS (Clang) runs after merging to `main`, or on a PR labeled `macos`.
  Code must stay portable: no glibc-only or GNU extensions.
  Two exceptions, both inside `#ifdef __GNUC__`:
  - Word-at-a-time memory functions may use `__attribute__((__may_alias__))` on their
    word type, with a plain byte loop as the fallback, so word accesses are valid for
    any buffer.
  - `KIT_PRINTF_FORMAT` in `kit/print.h` wraps `__attribute__((__format__(...)))` so
    the compiler checks `kit_printf` formats; it expands to nothing otherwise.
- Enable the hook: `git config core.hooksPath .githooks`.

## Workflow: one issue at a time, lowest number first
1. Next issue: `gh issue list --state open --json number,title --jq 'sort_by(.number)[]'`.
   Take the lowest number. Don't skip ahead, batch issues, or start a second one unasked.
2. Branch from an up-to-date `main`, with a prefix for the kind of issue:
   - `feature/kit_<name>`: a new function
   - `fix/kit_<name>`: a bug fix
   - `ci/<topic>`: build, test setup, CI or tooling
   - `docs/<topic>`: documentation
   - `perf/<topic>` or `perf/kit_<name>`: a performance change that must not change behaviour
3. Two commits, each subject prefixed with the branch name:
   - `feature/kit_<name>: Add function kit_<name>().`
   - `feature/kit_<name>: Add tests for the function.`

   Commits are always prefixed with the branch name. For non-function issues, the issue
   gives the branch name and the commit subjects; follow them exactly.
4. Before each commit: build, test, run the sanitizer build, check clang-format.
5. Open a PR into `main` whose body starts `Close #<n>.` followed by one line on what was added.
   Then stop for review. Never merge, and never push to `main`.
6. If a spec is wrong or ambiguous (typos, malformed prototypes), ask. Don't guess.

## Adding a function
- `src/<module>/kit_<name>.c`: one public function per file, `#include "kit/<module>.h"`.
- Put the prototype in `include/kit/<module>.h` inside the `extern "C"` block, after the existing ones.
- Add the file to `src/CMakeLists.txt` under its `#<module>` comment.
- Add tests to `tests/test_<module>.c`. A new module gets a new test file plus
  `kit_add_test(test_<module>)` in `tests/CMakeLists.txt`.
- Modules: ascii, memory, string, list, print, io (reading from file descriptors:
  get_next_line now, other file reading later).
  Don't create a new module unasked: number/string conversions (atoi, itoa) go in string,
  allocation (calloc) in memory. Ask if a function fits none of them.

## C conventions
- Public names start with `kit_`. Signatures match libc/man 3 exactly (`size_t` lengths,
  `restrict` where libc uses it) or the prototype given in the issue.
- The list node type is `kit_list` (`typedef struct kit_list {...} kit_list;` in
  `kit/list.h`). Where an issue says `t_list`/`s_list`, use `kit_list`.
- Headers must stay includable from C++ (that's what the `extern "C"` block is for), so
  no C++ keywords as parameter names: where an issue names a parameter `new`, use `node`.
  In prototypes write `KIT_RESTRICT` (from `kit/memory.h`), not `restrict`; the `.c`
  file keeps plain `restrict`.
- Header guards are `KIT_<MODULE>_H`. Include `<stddef.h>` when a header uses `size_t`.
- Read bytes through `unsigned char *`. Convert `int c` with `(unsigned char)c` (memory)
  or `(char)c` (strings). Cast away `const` only on a return value, as libc does.
- Match libc behaviour exactly, including edge cases: `n == 0`, `c` outside 0–255,
  `'\0'` as the search target, and comparing bytes as unsigned.
- NULL checks:
  - Always check what `malloc` returns. On failure, free anything already allocated and
    return `NULL`. Set `errno = ENOMEM` too where the libc original does (calloc, strdup).
  - Functions with a libc original check NULL inputs only where libc does (i.e. not at all).
  - Functions with no libc original (substr, strjoin, strtrim, split, strmapi, striteri,
    put*_fd, lst*) check pointer inputs: return `NULL`, or return early from `void`
    functions. Test that case.
  - Exception: a node's `content` (`void *`) is opaque user data the list only stores
    or hands to a callback, so `NULL` content is valid (e.g. `kit_lstnew(NULL)` creates
    a node).
- `src/` may call only the external functions the issue lists (e.g. malloc, free, write).
  Reusing other `kit_` functions is fine (e.g. `kit_strlen`).
- Declare the loop variable in the `for` (`for (size_t i = 0; ...)`). No braces around a
  single-statement `if`. Keep functions short and plain, without clever tricks.
- No comments except public API docs in `include/`, tool directives (`NOLINT`, shebangs),
  the `// kit_<name>` test section markers and the module markers in `src/CMakeLists.txt`.
  Explain non-obvious choices in the PR.

## Test conventions
- No framework. `tests/kit_test.h` provides `CHECK_INT(actual, expected)`,
  `kit_test_failures` and `TEST_RESULT()`.
- Each function gets a `// kit_<name>` section in `main()` with three parts:
  1. Differential tests against the real libc function over wide ranges (c from -1 to 511,
     many lengths and offsets), through a `static void test_<name>_case(...)` helper that
     prints `kit_<name> mismatch: ...` to stderr and increments `kit_test_failures`.
  2. A few hand-written `CHECK_INT` spot checks.
  3. Exact-size `malloc` buffers, so ASan catches any read or write past the end.
- Compare comparison results through `sign()` and pointer results as offsets (`pos()`/`mpos()`).
- For functions with no libc equivalent (strnstr on glibc, substr, split, itoa, lst*), check
  against hand-written expected values. Free everything so the sanitizer build stays clean.
- A function that allocates also gets a case in `tests/test_alloc_fail.c`. That test links
  `kit_alloc_fail`, a copy of the library whose `malloc` calls go to `kit_test_malloc`;
  `fail_nth(n)` makes the nth one return `NULL`. Fail every allocation in turn and check
  the function returns `NULL` and frees what it built (the sanitizer build's leak check).

## Ground rules
- Change only what the issue needs. Don't reformat, rename or "tidy" existing code.
  Report problems you notice instead (they can become new issues).
- Keep diffs small enough to read in one sitting. Explain non-obvious choices in the PR,
  not in long code comments.
- Don't change CI, the hook, `.clang-format` or CMake options unless asked.
