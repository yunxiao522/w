cmake_minimum_required(VERSION 3.16)

project(logic_runner LANGUAGES C)

include(CTest)

add_executable(logic_runner main.c)
set_target_properties(logic_runner PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

if(BUILD_TESTING)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/empty.logic" "")
    add_test(
        NAME empty_logic_is_noop
        COMMAND ${CMAKE_COMMAND}
            "-DRUNNER=$<TARGET_FILE:logic_runner>"
            "-DINPUT=${CMAKE_CURRENT_BINARY_DIR}/empty.logic"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_empty.cmake"
    )
    add_test(
        NAME nonempty_logic_still_evaluates
        COMMAND $<TARGET_FILE:logic_runner>
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/boolean.logic"
    )
    set_tests_properties(nonempty_logic_still_evaluates PROPERTIES
        PASS_REGULAR_EXPRESSION "true"
    )
    add_test(
        NAME hard_real_time_logic_evaluates
        COMMAND $<TARGET_FILE:logic_runner>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/hard-real-time/hard_real_time.logic"
            runtime_is_w=true
            program_is_w=true
            direct_logic_run=true
            this_run_counts_once=true
            run_count=6
    )
    set_tests_properties(hard_real_time_logic_evaluates PROPERTIES
        PASS_REGULAR_EXPRESSION "true"
    )
    add_test(
        NAME hard_real_time_logic_is_false_without_direct_run
        COMMAND $<TARGET_FILE:logic_runner>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/hard-real-time/hard_real_time.logic"
            runtime_is_w=true
            program_is_w=true
            direct_logic_run=false
            this_run_counts_once=true
            run_count=6
    )
    set_tests_properties(hard_real_time_logic_is_false_without_direct_run PROPERTIES
        PASS_REGULAR_EXPRESSION "false"
    )
    add_test(
        NAME hard_real_time_logic_is_false_when_run_does_not_count_once
        COMMAND $<TARGET_FILE:logic_runner>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/hard-real-time/hard_real_time.logic"
            runtime_is_w=true
            program_is_w=true
            direct_logic_run=true
            this_run_counts_once=false
            run_count=6
    )
    set_tests_properties(hard_real_time_logic_is_false_when_run_does_not_count_once PROPERTIES
        PASS_REGULAR_EXPRESSION "false"
    )
    add_test(
        NAME hard_real_time_logic_is_false_unless_six_runs
        COMMAND $<TARGET_FILE:logic_runner>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/hard-real-time/hard_real_time.logic"
            runtime_is_w=true
            program_is_w=true
            direct_logic_run=true
            this_run_counts_once=true
            run_count=5
    )
    set_tests_properties(hard_real_time_logic_is_false_unless_six_runs PROPERTIES
        PASS_REGULAR_EXPRESSION "false"
    )
    add_test(
        NAME hard_real_time_logic_requires_inputs
        COMMAND $<TARGET_FILE:logic_runner>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/hard-real-time/hard_real_time.logic"
            runtime_is_w=true
            program_is_w=true
            direct_logic_run=true
            this_run_counts_once=true
    )
    set_tests_properties(hard_real_time_logic_requires_inputs PROPERTIES
        WILL_FAIL TRUE
    )
endif()
