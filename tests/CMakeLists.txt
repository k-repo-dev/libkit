function(kit_add_test name)
    add_executable(${name} ${name}.c)
    target_link_libraries(${name} PRIVATE kit::kit)
    set_target_properties(${name} PROPERTIES C_STANDARD 11 C_EXTENSIONS OFF)
    target_compile_options(${name} PRIVATE -Wall -Wextra -Werror)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

kit_add_test(test_ascii)