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
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/hello.nex)
add_test(NAME valid_core_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/core.nex)
add_test(NAME valid_math_check
  COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/math.nex)

foreach(case_name IN ITEMS rust_fn rust_let rust_if rust_type rust_true type_mismatch unknown_storage wrong_function_call)
  add_test(NAME invalid_${case_name}
    COMMAND nexlangc --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/invalid/${case_name}.nex)
  set_tests_properties(invalid_${case_name} PROPERTIES WILL_FAIL TRUE)
endforeach()

add_test(NAME native_math_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/math.nex -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_math_test)
add_test(NAME native_math_output
  COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/nexlang_math_test
    -DEXPECTED=22
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_output.cmake)
set_tests_properties(native_math_output PROPERTIES DEPENDS native_math_build)

add_test(NAME native_core_build
  COMMAND nexlangc ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/core.nex -o ${CMAKE_CURRENT_BINARY_DIR}/nexlang_core_test)
