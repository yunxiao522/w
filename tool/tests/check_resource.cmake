file(REMOVE_RECURSE "${RESOURCE_DIR}")
file(MAKE_DIRECTORY "${RESOURCE_DIR}")
set(logic_file "${RESOURCE_DIR}/resource.logic")
set(state_file "${RESOURCE_DIR}/arithmetic.state")
configure_file("${RESOURCE_SOURCE}" "${logic_file}" COPYONLY)

foreach(run_number RANGE 1 5)
    execute_process(
        COMMAND "${RUNNER}" "${logic_file}"
            left=12 operator=* right=3
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error
    )
    if(NOT result STREQUAL "0")
        message(FATAL_ERROR "resource run ${run_number} failed: ${error}")
    endif()
endforeach()

if(NOT output MATCHES
    "left=12 operator=\\* right=3 .*run_number=5 input_left=12 input_operator=\\* input_right=3 operation_type=arithmetic calculation_expression=12\\*3 output_result=36 count_before=4 count_after=3 count_reinitialized=true")
    message(FATAL_ERROR "exhausted count was not reinitialized: ${output}")
endif()

execute_process(
    COMMAND "${RUNNER}" "${logic_file}"
    RESULT_VARIABLE saved_input_result
    OUTPUT_VARIABLE saved_input_output
    ERROR_VARIABLE saved_input_error
)
if(NOT saved_input_result STREQUAL "0")
    message(FATAL_ERROR "run with saved inputs failed: ${saved_input_error}")
endif()
if(NOT saved_input_output MATCHES
    "left=12 operator=\\* right=3 .*run_number=6 .*count_before=3 count_after=2 count_reinitialized=false data_source=latest_snapshot run_structure=one_process_one_calculation_state process_instances_per_run=1 calculation_state_instances_per_process=1 calculation_instances_per_process=1 state_process_cardinality=one_to_one state_input_to_calculation=direct calculation_result_to_process=direct calculation_elapsed_ns=[0-9]+ timing_clock=monotonic timing_unit=nanoseconds hard_real_time_guarantee=none direct_input_data=left_operator_right direct_output_channel=stdout direct_output_frequency=once_on_success count_timing_scope=count_state_registration count_update_elapsed_ns=[0-9]+")
    message(FATAL_ERROR "latest saved inputs were not reused: ${saved_input_output}")
endif()

file(READ "${state_file}" state)
foreach(expected
    "count=2"
    "calculations=6"
    "run_status=completed"
    "run_number=6"
    "calculation_expression=12*3"
    "count_before=3"
    "count_after=2"
    "count_reinitialized=false"
    "data_source=latest_snapshot"
    "run_structure=one_process_one_calculation_state"
    "process_instances_per_run=1"
    "calculation_state_instances_per_process=1"
    "calculation_instances_per_process=1"
    "state_process_cardinality=one_to_one"
    "state_input_to_calculation=direct"
    "calculation_result_to_process=direct"
    "calculation_elapsed_ns="
    "timing_clock=monotonic"
    "timing_unit=nanoseconds"
    "hard_real_time_guarantee=none"
    "direct_input_data=left_operator_right"
    "direct_output_channel=stdout"
    "direct_output_frequency=once_on_success"
    "count_timing_scope=count_state_registration"
    "count_update_elapsed_ns=")
    string(FIND "${state}" "${expected}" match_position)
    if(match_position EQUAL -1)
        message(FATAL_ERROR "resource state is missing '${expected}': ${state}")
    endif()
endforeach()

file(REMOVE_RECURSE "${RESOURCE_DIR}")
