# coverage feedback from inside the kit_ functions, not just the fuzz targets
target_compile_options(kit PRIVATE -fsanitize=fuzzer-no-link)

add_executable(fuzz_strlen fuzz_strlen.c)
target_link_libraries(fuzz_strlen PRIVATE kit::kit)
set_target_properties(fuzz_strlen PROPERTIES C_STANDARD 11 C_EXTENSIONS OFF)
target_compile_options(fuzz_strlen PRIVATE -Wall -Wextra -Wpedantic -Werror
                       -fsanitize=fuzzer,address,undefined)
target_link_options(fuzz_strlen PRIVATE -fsanitize=fuzzer,address,undefined)
