execute_process(
    COMMAND "${RUNNER}" "${INPUT}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error
)

if(NOT result STREQUAL "0")
    message(FATAL_ERROR "empty logic returned ${result}: ${error}")
endif()
if(NOT output STREQUAL "")
    message(FATAL_ERROR "empty logic produced output: ${output}")
endif()
if(NOT error STREQUAL "")
    message(FATAL_ERROR "empty logic produced an error: ${error}")
endif()
