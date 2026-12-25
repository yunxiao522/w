file(MAKE_DIRECTORY "${WORK_DIR}")

execute_process(
    COMMAND "${COMPILER}" "${SOURCE}" -o "${PROGRAM}"
    RESULT_VARIABLE compile_result
    OUTPUT_VARIABLE compile_output
    ERROR_VARIABLE compile_error
)
if(NOT compile_result EQUAL 0)
    message(FATAL_ERROR
        "course compiler failed (${compile_result})\n"
        "${compile_output}\n${compile_error}"
    )
endif()

execute_process(
    COMMAND "${PROGRAM}"
    RESULT_VARIABLE run_result
    OUTPUT_VARIABLE run_output
    ERROR_VARIABLE run_error
)
if(NOT run_result EQUAL 0)
    message(FATAL_ERROR
        "compiled program failed: "
        "${run_result}\n${run_error}"
    )
endif()
if(NOT run_output STREQUAL "value=1\n")
    message(FATAL_ERROR
        "unexpected constant-value process output: ${run_output}"
    )
endif()

execute_process(
    COMMAND "${PROGRAM}" left=1 operator=+ right=1
    RESULT_VARIABLE unexpected_input_result
    OUTPUT_VARIABLE unexpected_input_output
    ERROR_VARIABLE unexpected_input_error
)
if(unexpected_input_result EQUAL 0 OR
   NOT unexpected_input_error MATCHES "status=error")
    message(FATAL_ERROR
        "arithmetic inputs were not rejected: "
        "${unexpected_input_output}\n${unexpected_input_error}"
    )
endif()

file(WRITE "${WORK_DIR}/invalid.logic"
    "process constant_value\n"
    "output value 2\n"
)
execute_process(
    COMMAND "${COMPILER}" "${WORK_DIR}/invalid.logic" -o "${WORK_DIR}/invalid"
    RESULT_VARIABLE invalid_result
    OUTPUT_VARIABLE invalid_output
    ERROR_VARIABLE invalid_error
)
if(invalid_result EQUAL 0 OR
   NOT invalid_error MATCHES "expected 'output value 1'")
    message(FATAL_ERROR
        "invalid course logic was not rejected: "
        "${invalid_output}\n${invalid_error}"
    )
endif()
