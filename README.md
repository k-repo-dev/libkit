# libkit

libkit is a C11 library that reimplements parts of the C standard library —
character classes, memory and string functions, `printf` — together with a
linked list, file-descriptor output and `get_next_line`. It grew out of three
42 school projects (libft, ft_printf and get_next_line), rebuilt as one library
with CMake, thorough tests and continuous integration. Every public name starts
with `kit_`.

libkit is a learning project with two goals: understanding how these functions
work underneath, and learning to develop software together with AI tools. Both
shaped how it was built; see [How it was built](#how-it-was-built).

## Example

```c
#include "kit.h"
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

int main(void)
{
    int fd = open("chanterelles.txt", O_RDONLY);
    char *line;
    int n = 1;

    while ((line = kit_get_next_line(fd)) != NULL) {
        kit_printf("%3d | %s", n++, line);
        free(line);
    }
    close(fd);
    return 0;
}
```

```
  1 | Chanterelles grow in mossy spruce forests.
  2 | Pick them in late summer.
```

## Modules

| Module | Header | Contents |
|--------|--------|----------|
| ascii  | `kit/ascii.h`  | `isalpha`, `isdigit`, `isalnum`, `isascii`, `isprint`, `toupper`, `tolower` |
| memory | `kit/memory.h` | `memset`, `memcpy`, `memmove`, `memchr`, `memcmp`, `calloc` |
| string | `kit/string.h` | `strlen`, `strnlen`, `strlcpy`, `strlcat`, `strchr`, `strrchr`, `strncmp`, `strnstr`, `strdup`, `atoi`, plus `substr`, `strjoin`, `strtrim`, `split`, `itoa`, `strmapi`, `striteri` |
| list   | `kit/list.h`   | A singly linked list, `kit_list`, with `lstnew`, `lstadd_front`, `lstadd_back`, `lstsize`, `lstlast`, `lstdelone`, `lstclear`, `lstiter`, `lstmap` |
| print  | `kit/print.h`  | `printf`, `dprintf`, `vdprintf`, and `putchar_fd`, `putstr_fd`, `putendl_fd`, `putnbr_fd` |
| io     | `kit/io.h`     | `get_next_line` and `get_next_line_reset` |

`kit.h` includes all of them. The headers can also be used from C++.

`kit_printf` supports the conversions `c s p d i u x X %`, the flags
`- 0 . # +` and space, field width and precision (also as `*`), and the length
modifiers `hh h l ll z j t`.

## Building and testing

Requires CMake 3.21 or newer and a C11 compiler (GCC or Clang). It is tested on
Linux and macOS.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Build options:

| Option | Default | Effect |
|--------|---------|--------|
| `KIT_SANITIZE` | `OFF` | Build everything with AddressSanitizer and UndefinedBehaviorSanitizer |
| `KIT_FUZZ` | `OFF` | Build the libFuzzer targets in `fuzz/` (Clang only) |
| `KIT_GNL_BUFFER_SIZE` | `4096` | Bytes `kit_get_next_line` asks of each `read()` |
| `BUILD_SHARED_LIBS` | `OFF` | Build a shared library instead of a static one |
| `KIT_BUILD_TESTS` | `ON` when top-level | Build the tests |

For example, the sanitizer build:

```sh
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DKIT_SANITIZE=ON
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

## Using libkit in another CMake project

```cmake
include(FetchContent)
FetchContent_Declare(libkit
    GIT_REPOSITORY https://github.com/k-repo-dev/libkit---my-C-function-library.git
    GIT_TAG main)
FetchContent_MakeAvailable(libkit)

target_link_libraries(app PRIVATE kit::kit)
```

`add_subdirectory(libkit)` works too, for a copy or submodule. libkit's tests
are only built when it is the top-level project, so they don't end up in yours.

## How it is tested

- **Differential tests:** wherever libc has the same function, libkit's result
  is compared against it over wide input ranges: every character value, many
  lengths, offsets and alignments, every combination of printf flags, widths and
  precisions, and `get_next_line` against POSIX `getline()`.
- **Sanitizers:** a CI build runs every test under AddressSanitizer and
  UndefinedBehaviorSanitizer. Tests use exact-size heap buffers, so a read or
  write even one byte out of bounds fails.
- **Allocation failures:** a separate copy of the library makes the n-th
  `malloc` fail. `kit_calloc`, `kit_strdup`, `kit_split`, `kit_lstmap` and
  `kit_get_next_line` are run with each of their allocations failing in turn,
  and must return an error and leak nothing.
- **Fuzzing:** libFuzzer compares `kit_strlen` with `strlen` on random input.
- **Static checks:** `-Wall -Wextra -Wpedantic -Werror`, clang-tidy and
  clang-format in CI.
- **CI:** GCC and Clang on Linux, a sanitizer build, a shared-library build, a
  C++ build that links every header, and Clang on macOS.

## Where libkit differs from libc

These choices are deliberate, and covered by tests:

- `kit_printf` writes straight to the file descriptor, without buffering.
  Mixing it with stdio's `printf` in one program can reorder the output.
- `%s` with `NULL` prints `(null)` and `%p` with `NULL` prints `(nil)` on every
  platform.
- `kit_get_next_line` keeps unread bytes per file descriptor. Call
  `kit_get_next_line_reset(fd)` before closing an fd that wasn't read to the
  end. It isn't thread-safe.

[docs/SAFETY.md](docs/SAFETY.md) compares libkit with NASA/JPL's "Power of Ten"
rules for safety-critical code: which rules it follows, and which it breaks by
design.

## How it was built

Besides learning C at this level, a goal of libkit was to practise developing
software together with AI: planning features, turning them into precise
issues, letting an AI agent implement them, and reviewing the result. The work
went issue by issue, and every change went through a pull request, CI and my
review before it was merged. [CLAUDE.md](CLAUDE.md) holds the conventions the
agent works by, and the commit history shows how the library came together.

## Project layout

```
include/   public headers (kit.h and kit/*.h)
src/       one directory per module, one public function per file
tests/     test programs, run with CTest
fuzz/      libFuzzer targets
scripts/   generator for the ctype lookup table
docs/      SAFETY.md
```

## Contributing

After cloning, enable the pre-commit hook (git never enables hooks by itself):

```sh
git config core.hooksPath .githooks
```

The hook and CI check formatting with `clang-format-18`.

## License

MIT, see [LICENSE](LICENSE).
