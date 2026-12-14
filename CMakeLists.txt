cmake_minimum_required(VERSION 3.21)
project(libkit VERSION 0.1.0 LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(KIT_SANITIZE "Build with AddressSanitizer and UBSan" OFF)
if (KIT_SANITIZE)
    add_compile_options(-fsanitize=address,undefined
                        -fno-sanitize-recover=all
                        -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif() 

option(KIT_FUZZ "Build libFuzzer targets in fuzz/ (Clang only)" OFF)
if (KIT_FUZZ)
    if (NOT CMAKE_C_COMPILER_ID STREQUAL "Clang")
        message(FATAL_ERROR "KIT_FUZZ needs Clang with libFuzzer, but the C "
                            "compiler is ${CMAKE_C_COMPILER_ID}. Configure with CC=clang.")
    endif()
    # ASan and UBSan for everything, so they check the kit_ functions too
    # (coverage for the fuzzer is added to the kit target in fuzz/)
    add_compile_options(-fsanitize=address,undefined
                        -fno-sanitize-recover=all
                        -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

add_library(kit)
add_library(kit::kit ALIAS kit)

target_include_directories(kit PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(kit PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
target_compile_options(kit PRIVATE -Wall -Wextra -Wpedantic -Werror -fno-builtin)

add_subdirectory(src)

# Bytes kit_get_next_line asks of each read(). Only the io sources see it, so
# the public headers stay the same for every size.
set(KIT_GNL_BUFFER_SIZE 4096 CACHE STRING
    "Read size of kit_get_next_line, 1 to INT_MAX")
get_target_property(KIT_IO_SOURCES kit SOURCES)
list(FILTER KIT_IO_SOURCES INCLUDE REGEX "/src/io/")
set_source_files_properties(${KIT_IO_SOURCES} PROPERTIES
    COMPILE_DEFINITIONS KIT_GNL_BUFFER_SIZE=${KIT_GNL_BUFFER_SIZE})

option(KIT_BUILD_TESTS "Build libkit tests" ${PROJECT_IS_TOP_LEVEL})
if(KIT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(KIT_FUZZ)
    add_subdirectory(fuzz)
endif()
