cmake_minimum_required(VERSION 3.16)
project(NexLangFrontend VERSION 0.2 LANGUAGES CXX)

add_executable(nexlangc src/main.cpp)
target_compile_features(nexlangc PRIVATE cxx_std_17)

if(MSVC)
  target_compile_options(nexlangc PRIVATE /W4 /permissive-)
else()
  target_compile_options(nexlangc PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()

add_test(NAME valid_hello_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/hello.nexl)
add_test(NAME valid_core_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/core.nexl)
add_test(NAME valid_math_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/math.nexl)
add_test(NAME valid_word_operators_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/word_operators.nexl)
add_test(NAME native_word_operators_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/word_operators.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_word_operators_test)
add_test(NAME native_word_operators_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_word_operators_test
    "-DEXPECTED=greater-or-equal
less-or-equal
not-equal
enabled
disabled
enabled
enabled"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_word_operators_output PROPERTIES DEPENDS native_word_operators_build)
add_test(NAME valid_function_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/function.nexl)
add_test(NAME valid_overflow_runtime_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/overflow_runtime.nexl)
add_test(NAME valid_text_concat_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/text_concat.nexl)
add_test(NAME valid_empty_function_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/empty_function.nexl)
add_test(NAME example_hello_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/../../examples/hello.nexl)
add_test(NAME example_math_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/../../examples/math.nexl)
add_test(NAME example_functions_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/../../examples/functions.nexl)
add_test(NAME compiler_help
  COMMAND nexlangc --help)


add_test(NAME valid_vocabulary_expansion_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/vocabulary_expansion.nexl)
add_test(NAME native_vocabulary_expansion_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/vocabulary_expansion.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_vocabulary_expansion_test)
add_test(NAME native_vocabulary_expansion_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_vocabulary_expansion_test
    "-DEXPECTED=20
condition works
40
40
loop"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_vocabulary_expansion_output PROPERTIES DEPENDS native_vocabulary_expansion_build)












add_test(NAME valid_primitive_types_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/primitive_types.nexl)
add_test(NAME native_primitive_types_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/primitive_types.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_primitive_types_test)
add_test(NAME native_primitive_types_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_primitive_types_test
    "-DEXPECTED=255
λ
65"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_primitive_types_output PROPERTIES DEPENDS native_primitive_types_build)

add_test(NAME valid_memory_operations_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/memory_operations.nexl)
add_test(NAME native_memory_operations_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/memory_operations.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_memory_operations_test)
add_test(NAME native_memory_operations_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_memory_operations_test
    "-DEXPECTED=72
4"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_memory_operations_output PROPERTIES DEPENDS native_memory_operations_build)

add_test(NAME valid_record_operations_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/record_operations.nexl)
add_test(NAME native_record_operations_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/record_operations.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_record_operations_test)
add_test(NAME native_record_operations_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_record_operations_test
    "-DEXPECTED=ada
2
{username: ada, level: 3}"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_record_operations_output PROPERTIES DEPENDS native_record_operations_build)

add_test(NAME valid_module_import_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/module_import.nexl)
add_test(NAME native_module_import_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/module_import.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_module_import_test)
add_test(NAME native_module_import_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_module_import_test
    -DEXPECTED=126
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_module_import_output PROPERTIES DEPENDS native_module_import_build)

add_test(NAME valid_task_commands_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/task_commands.nexl)
add_test(NAME native_task_commands_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/task_commands.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_task_commands_test)
add_test(NAME native_task_commands_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_task_commands_test
    -DEXPECTED=42
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_task_commands_output PROPERTIES DEPENDS native_task_commands_build)

add_test(NAME valid_system_commands_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/system_commands.nexl)
add_test(NAME native_system_commands_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/system_commands.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_system_commands_test)

add_test(NAME valid_network_commands_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/network_commands.nexl)
add_test(NAME native_network_commands_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/network_commands.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_network_commands_test)

add_test(NAME valid_advanced_math_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/advanced_math.nexl)
add_test(NAME native_advanced_math_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/advanced_math.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_advanced_math_test)
add_test(NAME native_advanced_math_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_advanced_math_test
    "-DEXPECTED=6
6
4
[1, 1, 1]
3
disabled
enabled
inf"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_advanced_math_output PROPERTIES DEPENDS native_advanced_math_build)

add_test(NAME valid_error_handling_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/error_handling.nexl)
add_test(NAME native_error_handling_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/error_handling.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_error_handling_test)
add_test(NAME native_error_handling_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_error_handling_test
    "-DEXPECTED=caught failure
continued"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_error_handling_output PROPERTIES DEPENDS native_error_handling_build)

add_test(NAME valid_file_operations_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/file_operations.nexl)
add_test(NAME native_file_operations_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/file_operations.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_file_operations_test)
add_test(NAME native_file_operations_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_file_operations_test
    -DEXPECTED=stored-file-contents
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_file_operations_output PROPERTIES DEPENDS native_file_operations_build)

add_test(NAME valid_collections_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/collections.nexl)
add_test(NAME native_collections_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/collections.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_collections_test)
add_test(NAME native_collections_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_collections_test
    "-DEXPECTED=4
1
2
[1, 2, 3]"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_collections_output PROPERTIES DEPENDS native_collections_build)

add_test(NAME valid_text_input_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/text_input.nexl)
add_test(NAME native_text_input_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/text_input.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_text_input_test)
add_test(NAME native_text_input_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_text_input_test
    -DINPUT_FILE=${CMAKE_CURRENT_SOURCE_DIR}/tests/input.txt
    -DEXPECTED=typed-input
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_input.cmake)
set_tests_properties(native_text_input_output PROPERTIES DEPENDS native_text_input_build)

foreach(case_name IN ITEMS rust_fn rust_let rust_if rust_type rust_true type_mismatch unknown_storage wrong_function_call conditional_scope too_large_integer)
  add_test(NAME invalid_${case_name}
    COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/invalid/${case_name}.nexl)
  set_tests_properties(invalid_${case_name} PROPERTIES WILL_FAIL TRUE)
endforeach()

add_test(NAME native_math_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/math.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_math_test)
add_test(NAME native_math_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_math_test
    -DEXPECTED=22
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_math_output PROPERTIES DEPENDS native_math_build)

add_test(NAME native_core_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/core.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_core_test)

add_test(NAME native_function_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/function.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_function_test)
add_test(NAME native_function_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_function_test
    -DEXPECTED=42
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_function_output PROPERTIES DEPENDS native_function_build)

add_test(NAME native_overflow_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/overflow_runtime.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_overflow_test)
add_test(NAME native_overflow_check
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_overflow_test
    "-DEXPECTED=whole-number addition overflow"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_failure.cmake)
set_tests_properties(native_overflow_check PROPERTIES DEPENDS native_overflow_build)

add_test(NAME native_text_concat_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/text_concat.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_text_concat_test)
add_test(NAME native_text_concat_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_text_concat_test
    "-DEXPECTED=Hello NexLang!"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_text_concat_output PROPERTIES DEPENDS native_text_concat_build)

add_test(NAME native_empty_function_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/empty_function.nexl -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_empty_function_test)

add_test(NAME native_empty_function_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_empty_function_test
    -DEXPECTED=Ready
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_empty_function_output PROPERTIES DEPENDS native_empty_function_build)

add_test(NAME valid_native_abi_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/native_abi.nexl)
add_test(NAME native_abi_shared_build
  COMMAND nexlangc --shared ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/native_abi.nexl
    -o ${CMAKE_CURRENT_BINARY_DIR}/libnexlang_native_abi_test.so)
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
  add_test(NAME native_abi_external_call
    COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_native_abi.py
      ${CMAKE_CURRENT_BINARY_DIR}/libnexlang_native_abi_test.so)
  set_tests_properties(native_abi_external_call PROPERTIES DEPENDS native_abi_shared_build)
endif()
