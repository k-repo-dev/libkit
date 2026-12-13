# libkit

A hand-written C11 reimplementation of libc functions, plus extra string, list
and fd-print helpers. Every public name starts with `kit_`. It's a learning
project: each function follows its libc manual page, edge cases included, and
is tested against the real libc function where one exists.

## Modules

| Module   | Header              | Contents |
|----------|---------------------|----------|
| ascii    | `kit/ascii.h`       | Character classes and case conversion (`kit_isalpha`, `kit_toupper`, …) |
| memory   | `kit/memory.h`      | Byte-buffer functions and allocation (`kit_memset`, `kit_memcpy`, `kit_calloc`, …) |
| string   | `kit/string.h`      | libc string functions plus extras such as `kit_substr`, `kit_split` and `kit_itoa` |
| list     | `kit/list.h`        | A singly linked list, `kit_list`, with `kit_lstnew`, `kit_lstmap`, … |
| print    | `kit/print.h`       | Write a char, string, line or number to a file descriptor |

`kit.h` includes all of them.

## Building and testing

Requires CMake 3.21 or newer and a C11 compiler (GCC or Clang).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Sanitizer build (AddressSanitizer and UndefinedBehaviorSanitizer):

```sh
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DKIT_SANITIZE=ON
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

Add `-DBUILD_SHARED_LIBS=ON` to build a shared library instead of a static one.

## Using libkit in another CMake project

Either copy or submodule the repository and add it as a subdirectory:

```cmake
add_subdirectory(libkit)
```

or fetch it at configure time:

```cmake
include(FetchContent)
FetchContent_Declare(libkit
    GIT_REPOSITORY https://github.com/k-repo-dev/libkit---my-C-function-library.git
    GIT_TAG main)
FetchContent_MakeAvailable(libkit)
```

Then link it and include `kit.h`:

```cmake
target_link_libraries(app PRIVATE kit::kit)
```

```c
#include "kit.h"
```

libkit's own tests are only built when it is the top-level project, so they
don't get added to yours. The headers also work from C++.

## Contributing

After cloning, enable the pre-commit hook (git never enables hooks by itself):

```sh
git config core.hooksPath .githooks
```

The hook and CI check formatting with `clang-format-18`, so install that
version (e.g. `sudo apt-get install clang-format-18` on Ubuntu).
