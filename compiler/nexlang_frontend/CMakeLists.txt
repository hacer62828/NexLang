cmake_minimum_required(VERSION 3.16)
project(NexLangFrontend VERSION 0.1 LANGUAGES CXX)

add_executable(nexlang-check src/main.cpp)
target_compile_features(nexlang-check PRIVATE cxx_std_17)

if(MSVC)
  target_compile_options(nexlang-check PRIVATE /W4 /permissive-)
else()
  target_compile_options(nexlang-check PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_test(NAME valid_hello
  COMMAND nexlang-check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/hello.nex)
add_test(NAME valid_core
  COMMAND nexlang-check ${CMAKE_CURRENT_SOURCE_DIR}/tests/valid/core.nex)

foreach(case_name IN ITEMS rust_fn rust_let rust_if rust_type rust_true)
  add_test(NAME invalid_${case_name}
    COMMAND nexlang-check ${CMAKE_CURRENT_SOURCE_DIR}/tests/invalid/${case_name}.nex)
  set_tests_properties(invalid_${case_name} PROPERTIES WILL_FAIL TRUE)
endforeach()
