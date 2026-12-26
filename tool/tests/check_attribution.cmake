file(REMOVE_RECURSE "${ATTRIBUTION_DIR}")
file(MAKE_DIRECTORY "${ATTRIBUTION_DIR}")
set(logic_file "${ATTRIBUTION_DIR}/attribution.logic")
set(state_file "${ATTRIBUTION_DIR}/arithmetic.state")
configure_file("${ATTRIBUTION_SOURCE}" "${logic_file}" COPYONLY)

execute_process(
    COMMAND "${RUNNER}" "${logic_file}" left=12 operator=* right=3
    RESULT_VARIABLE success_result
    OUTPUT_VARIABLE success_output
    ERROR_VARIABLE success_error
)
if(NOT success_result STREQUAL "0")
    message(FATAL_ERROR "attribution success run failed: ${success_error}")
endif()
if(NOT success_output MATCHES
    "calculation_result=36 .*count=4 .*count_process=consume_calculate_refund .*count_before=4 count_after=4 count_refund=always_after_process")
    message(FATAL_ERROR "successful run did not return count: ${success_output}")
endif()

execute_process(
    COMMAND "${RUNNER}" "${logic_file}" left=1 operator=/ right=0
    RESULT_VARIABLE failure_result
    OUTPUT_VARIABLE failure_output
    ERROR_VARIABLE failure_error
)
if(failure_result STREQUAL "0")
    message(FATAL_ERROR "division-by-zero attribution unexpectedly succeeded")
endif()
if(NOT failure_error MATCHES "division by zero")
    message(FATAL_ERROR "calculation failure was not reported: ${failure_error}")
endif()
if(NOT failure_output STREQUAL "")
    message(FATAL_ERROR "failed run emitted success output: ${failure_output}")
endif()

file(READ "${state_file}" state)
foreach(expected
    "count=4"
    "calculations=2"
    "calculation_state_result=36"
    "run_status=failed"
    "run_phase=calculation_failed"
    "count_refund=always_after_process"
    "count_process=consume_calculate_refund"
    "count_after_run=count_returned"
    "count_before=4"
    "count_after=4"
    "calculation_elapsed_ns=")
    string(FIND "${state}" "${expected}" match_position)
    if(match_position EQUAL -1)
        message(FATAL_ERROR "failed attribution state is missing '${expected}': ${state}")
    endif()
endforeach()
if(NOT state MATCHES "calculation_elapsed_ns=[0-9]+")
    message(FATAL_ERROR "failed calculation time was not recorded: ${state}")
endif()

set(legacy_dir "${ATTRIBUTION_DIR}-legacy")
file(MAKE_DIRECTORY "${legacy_dir}")
set(legacy_logic "${legacy_dir}/attribution.logic")
set(legacy_state "${legacy_dir}/arithmetic.state")
configure_file("${ATTRIBUTION_SOURCE}" "${legacy_logic}" COPYONLY)
file(WRITE "${legacy_state}"
    "calculations=9\ncount=2\niterations=1\n"
    "count_process=consume_then_calculate\n"
    "run_status=completed\nrun_phase=calculation_completed\n"
    "calculation_elapsed_ns=1\ncalculation_state_result=6\n"
)

execute_process(
    COMMAND "${RUNNER}" "${legacy_logic}" left=1 operator=/ right=0
    RESULT_VARIABLE legacy_result
    OUTPUT_VARIABLE legacy_output
    ERROR_VARIABLE legacy_error
)
if(legacy_result STREQUAL "0")
    message(FATAL_ERROR "legacy snapshot failure case unexpectedly succeeded")
endif()
file(READ "${legacy_state}" legacy_snapshot)
foreach(expected
    "count=2"
    "calculations=10"
    "calculation_state_result=6"
    "run_status=failed"
    "count_refund=always_after_process"
    "count_process=consume_calculate_refund")
    string(FIND "${legacy_snapshot}" "${expected}" match_position)
    if(match_position EQUAL -1)
        message(FATAL_ERROR "legacy attribution state is missing '${expected}': ${legacy_snapshot}")
    endif()
endforeach()
if(NOT legacy_snapshot MATCHES "calculation_elapsed_ns=[0-9]+")
    message(FATAL_ERROR "legacy failed calculation time was not updated: ${legacy_snapshot}")
endif()

file(REMOVE_RECURSE "${ATTRIBUTION_DIR}")
file(REMOVE_RECURSE "${legacy_dir}")
