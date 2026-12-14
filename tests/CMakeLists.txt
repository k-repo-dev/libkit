function(kit_add_test name)
    add_executable(${name} ${name}.c)
    target_link_libraries(${name} PRIVATE kit::kit)
    set_target_properties(${name} PROPERTIES C_STANDARD 11 C_EXTENSIONS OFF)
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT 10)
endfunction()

kit_add_test(test_ascii)
kit_add_test(test_string)
kit_add_test(test_memory)
kit_add_test(test_print)
kit_add_test(test_list)
kit_add_test(test_printf)
kit_add_test(test_io)

# A second, static copy of the library in which every malloc call goes to
# kit_test_malloc (defined in test_alloc_fail.c), so that test can make
# allocations fail on purpose. The real kit library is not changed.
get_target_property(KIT_SOURCES kit SOURCES)
add_library(kit_alloc_fail STATIC ${KIT_SOURCES})
target_include_directories(kit_alloc_fail PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_definitions(kit_alloc_fail PRIVATE malloc=kit_test_malloc)
set_target_properties(kit_alloc_fail PROPERTIES C_STANDARD 11 C_EXTENSIONS OFF)
target_compile_options(kit_alloc_fail PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(test_alloc_fail test_alloc_fail.c)
target_link_libraries(test_alloc_fail PRIVATE kit_alloc_fail)
set_target_properties(test_alloc_fail PROPERTIES C_STANDARD 11 C_EXTENSIONS OFF)
target_compile_options(test_alloc_fail PRIVATE -Wall -Wextra -Wpedantic -Werror)
add_test(NAME test_alloc_fail COMMAND test_alloc_fail)
set_tests_properties(test_alloc_fail PROPERTIES TIMEOUT 10)

# test_io again against copies of the library built with other read sizes,
# from one byte per read() to far more than any test file
foreach(size 1 42 9999 10000000)
    add_library(kit_bs${size} STATIC ${KIT_SOURCES})
    target_include_directories(kit_bs${size} PUBLIC ${PROJECT_SOURCE_DIR}/include)
    target_compile_definitions(kit_bs${size} PRIVATE KIT_GNL_BUFFER_SIZE=${size})
    set_target_properties(kit_bs${size} PROPERTIES C_STANDARD 11 C_EXTENSIONS OFF)
    target_compile_options(kit_bs${size} PRIVATE -Wall -Wextra -Wpedantic -Werror)

    add_executable(test_io_bs${size} test_io.c)
    target_link_libraries(test_io_bs${size} PRIVATE kit_bs${size})
    set_target_properties(test_io_bs${size} PROPERTIES C_STANDARD 11 C_EXTENSIONS OFF)
    target_compile_options(test_io_bs${size} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    add_test(NAME test_io_bs${size} COMMAND test_io_bs${size})
    set_tests_properties(test_io_bs${size} PROPERTIES TIMEOUT 10)
endforeach()

# C++ code must be able to include kit.h and link every module. Only this test
# is C++; the library itself stays C.
enable_language(CXX)
add_executable(test_cpp_linkage test_cpp_linkage.cpp)
target_link_libraries(test_cpp_linkage PRIVATE kit::kit)
set_target_properties(test_cpp_linkage PROPERTIES
    CXX_STANDARD 11
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
target_compile_options(test_cpp_linkage PRIVATE -Wall -Wextra -Wpedantic -Werror)
add_test(NAME test_cpp_linkage COMMAND test_cpp_linkage)
set_tests_properties(test_cpp_linkage PROPERTIES TIMEOUT 10)
