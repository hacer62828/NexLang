if(NOT DEFINED PROGRAM OR NOT DEFINED INPUT_FILE OR NOT DEFINED EXPECTED)
  message(FATAL_ERROR "PROGRAM, INPUT_FILE, and EXPECTED are required")
endif()
execute_process(
  COMMAND "${PROGRAM}"
  INPUT_FILE "${INPUT_FILE}"
  OUTPUT_VARIABLE actual
  ERROR_VARIABLE error_output
  RESULT_VARIABLE status
)
if(NOT status EQUAL 0)
  message(FATAL_ERROR "Program exited with ${status}: ${error_output}")
endif()
string(STRIP "${actual}" actual)
if(NOT actual STREQUAL EXPECTED)
  message(FATAL_ERROR "Expected [${EXPECTED}] but received [${actual}]")
endif()
