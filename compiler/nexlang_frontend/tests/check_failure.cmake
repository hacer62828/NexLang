if(NOT DEFINED PROGRAM OR NOT DEFINED EXPECTED)
  message(FATAL_ERROR "PROGRAM and EXPECTED are required")
endif()
execute_process(
  COMMAND "${PROGRAM}"
  RESULT_VARIABLE result
  OUTPUT_VARIABLE output
  ERROR_VARIABLE error_output
)
if(result EQUAL 0)
  message(FATAL_ERROR "Program unexpectedly succeeded")
endif()
string(FIND "${error_output}" "${EXPECTED}" found)
if(found EQUAL -1)
  message(FATAL_ERROR "Expected error containing '${EXPECTED}', received '${error_output}'")
endif()
