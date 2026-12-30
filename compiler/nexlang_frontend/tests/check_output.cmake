if(NOT DEFINED PROGRAM OR NOT DEFINED EXPECTED)
  message(FATAL_ERROR "PROGRAM and EXPECTED are required")
endif()
execute_process(
  COMMAND "${PROGRAM}"
  RESULT_VARIABLE result
  OUTPUT_VARIABLE output
  ERROR_VARIABLE error_output
)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "Compiled NexLang program failed: ${error_output}")
endif()
string(STRIP "${output}" output)
if(NOT output STREQUAL "${EXPECTED}")
  message(FATAL_ERROR "Expected output '${EXPECTED}', received '${output}'")
endif()
