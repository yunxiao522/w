file(REMOVE_RECURSE "${STATE_DIR}")
set(logic_dir "${STATE_DIR}/logic/calculation")
file(MAKE_DIRECTORY "${logic_dir}")
configure_file("${STATE_SOURCE}" "${logic_dir}/state.logic" COPYONLY)
set(state_file "${logic_dir}/arithmetic.state")

execute_process(
    COMMAND "${RUNNER}" "${logic_dir}/state.logic"
        left=1 operator=+ right=1
    RESULT_VARIABLE first_result
    OUTPUT_VARIABLE first_output
    ERROR_VARIABLE first_error
)
if(NOT first_result STREQUAL "0")
    message(FATAL_ERROR "state run failed (${first_result}): ${first_error}")
endif()
if(NOT first_output STREQUAL
    "calculation_result=2 run_result=2 results=2 calculations=1 count=3\n")
    message(FATAL_ERROR "unexpected first output: ${first_output}")
endif()
file(READ "${state_file}" first_state)
set(expected_first_state
    "data_state_left=1\ndata_state_right=1\ncalculation_state_operator=+\ncalculation_state_result=2\nprocess_state_result=2\nresults=2\ncalculations=1\ncount=3\niterations=1\n")
if(NOT first_state STREQUAL expected_first_state)
    message(FATAL_ERROR "unexpected first state: ${first_state}")
endif()

execute_process(
    COMMAND "${RUNNER}" "${logic_dir}/state.logic"
        left=5 operator=+ right=6
    RESULT_VARIABLE second_result
    OUTPUT_VARIABLE second_output
    ERROR_VARIABLE second_error
)
if(NOT second_result STREQUAL "0")
    message(FATAL_ERROR "second state run failed (${second_result}): ${second_error}")
endif()
if(NOT second_output STREQUAL
    "calculation_result=11 run_result=11 results=2 calculations=2 count=2\n")
    message(FATAL_ERROR "unexpected second output: ${second_output}")
endif()
file(READ "${state_file}" second_state)
set(expected_second_state
    "data_state_left=5\ndata_state_right=6\ncalculation_state_operator=+\ncalculation_state_result=11\nprocess_state_result=11\nresults=2\ncalculations=2\ncount=2\niterations=1\n")
if(NOT second_state STREQUAL expected_second_state)
    message(FATAL_ERROR "state was not replaced with latest calculation: ${second_state}")
endif()

execute_process(
    COMMAND "${RUNNER}" "${logic_dir}/state.logic"
        left=8 operator=/ right=0
    RESULT_VARIABLE failed_result
    OUTPUT_VARIABLE failed_output
    ERROR_VARIABLE failed_error
)
if(failed_result STREQUAL "0")
    message(FATAL_ERROR "division by zero unexpectedly succeeded: ${failed_output}")
endif()
if(NOT failed_output STREQUAL "")
    message(FATAL_ERROR "failed calculation emitted a success output: ${failed_output}")
endif()
if(NOT failed_error MATCHES "division by zero")
    message(FATAL_ERROR "failed calculation did not report the cause: ${failed_error}")
endif()
file(READ "${state_file}" state_after_failure)
set(expected_failed_state
    "data_state_left=8\ndata_state_right=0\ncalculation_state_operator=/\ncalculation_state_result=11\nprocess_state_result=11\nresults=2\ncalculations=3\ncount=1\niterations=1\n")
if(NOT state_after_failure STREQUAL expected_failed_state)
    message(FATAL_ERROR "failed calculation did not update inputs and preserve results")
endif()

execute_process(
    COMMAND "${RUNNER}" "${logic_dir}/state.logic"
        left=1 operator=+ right=1
    RESULT_VARIABLE exhausted_result
    OUTPUT_VARIABLE exhausted_output
    ERROR_VARIABLE exhausted_error
)
if(NOT exhausted_result STREQUAL "0")
    message(FATAL_ERROR "last positive count failed: ${exhausted_error}")
endif()
if(NOT exhausted_output STREQUAL
    "calculation_result=2 run_result=2 results=2 calculations=4 count=0\n")
    message(FATAL_ERROR "unexpected output at zero count: ${exhausted_output}")
endif()
set(expected_zero_state
    "data_state_left=1\ndata_state_right=1\ncalculation_state_operator=+\ncalculation_state_result=2\nprocess_state_result=2\nresults=2\ncalculations=4\ncount=0\niterations=1\n")
file(READ "${state_file}" state_at_zero)
if(NOT state_at_zero STREQUAL expected_zero_state)
    message(FATAL_ERROR "zero count was not persisted")
endif()

execute_process(
    COMMAND "${RUNNER}" "${logic_dir}/state.logic"
        left=3 operator=+ right=4
    RESULT_VARIABLE exhausted_result
    OUTPUT_VARIABLE exhausted_output
    ERROR_VARIABLE exhausted_error
)
if(exhausted_result STREQUAL "0")
    message(FATAL_ERROR "zero count unexpectedly allowed a calculation")
endif()
if(NOT exhausted_output STREQUAL "")
    message(FATAL_ERROR "exhausted count emitted a success output: ${exhausted_output}")
endif()
if(NOT exhausted_error MATCHES "count must be positive")
    message(FATAL_ERROR "exhausted count did not report the cause: ${exhausted_error}")
endif()
file(READ "${state_file}" state_after_exhaustion)
if(NOT state_after_exhaustion STREQUAL expected_zero_state)
    message(FATAL_ERROR "exhausted run changed the state")
endif()

set(legacy_dir "${STATE_DIR}/legacy")
file(MAKE_DIRECTORY "${legacy_dir}")
configure_file("${STATE_SOURCE}" "${legacy_dir}/state.logic" COPYONLY)
file(WRITE "${legacy_dir}/arithmetic.state" "count=2\niterations=1\n")
execute_process(
    COMMAND "${RUNNER}" "${legacy_dir}/state.logic"
        left=4 operator=+ right=5
    RESULT_VARIABLE legacy_result
    OUTPUT_VARIABLE legacy_output
    ERROR_VARIABLE legacy_error
)
if(NOT legacy_result STREQUAL "0")
    message(FATAL_ERROR "legacy state migration failed: ${legacy_error}")
endif()
if(NOT legacy_output STREQUAL
    "calculation_result=9 run_result=9 results=2 calculations=1 count=1\n")
    message(FATAL_ERROR "unexpected legacy state output: ${legacy_output}")
endif()
file(READ "${legacy_dir}/arithmetic.state" legacy_state)
set(expected_legacy_state
    "data_state_left=4\ndata_state_right=5\ncalculation_state_operator=+\ncalculation_state_result=9\nprocess_state_result=9\nresults=2\ncalculations=1\ncount=1\niterations=1\n")
if(NOT legacy_state STREQUAL expected_legacy_state)
    message(FATAL_ERROR "legacy state did not initialize the calculation counter")
endif()

file(REMOVE_RECURSE "${STATE_DIR}")
