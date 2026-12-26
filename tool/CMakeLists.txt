cmake_minimum_required(VERSION 3.16)

project(tool LANGUAGES C)

include(CTest)

add_executable(tool main.c)
set_target_properties(tool PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

file(TO_CMAKE_PATH "${CMAKE_C_COMPILER}" LOGIC_HOST_C_COMPILER_PATH)
file(TO_CMAKE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/course_runtime.c"
    LOGIC_RUNTIME_SOURCE_PATH)
add_executable(course_compiler course_compiler.c)
set_target_properties(course_compiler PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)
target_compile_definitions(course_compiler PRIVATE
    LOGIC_HOST_C_COMPILER_PATH="${LOGIC_HOST_C_COMPILER_PATH}"
    LOGIC_RUNTIME_SOURCE_PATH="${LOGIC_RUNTIME_SOURCE_PATH}"
    LOGIC_HOST_COMPILER_MSVC=$<BOOL:${MSVC}>
)

if(BUILD_TESTING)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/empty.logic" "")
    add_test(
        NAME logic_empty_file
        COMMAND ${CMAKE_COMMAND}
            "-DRUNNER=$<TARGET_FILE:tool>"
            "-DINPUT=${CMAKE_CURRENT_BINARY_DIR}/empty.logic"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_empty.cmake"
    )

    add_test(
        NAME logic_boolean_expression
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/boolean.logic"
    )
    set_tests_properties(logic_boolean_expression PROPERTIES
        PASS_REGULAR_EXPRESSION "true"
    )

    add_test(
        NAME logic_operator_precedence
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/precedence.logic"
    )
    set_tests_properties(logic_operator_precedence PROPERTIES
        PASS_REGULAR_EXPRESSION "false"
    )

    add_test(
        NAME logic_invalid_expression
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/invalid.logic"
    )
    set_tests_properties(logic_invalid_expression PROPERTIES WILL_FAIL TRUE)

    add_test(
        NAME logic_missing_argument
        COMMAND $<TARGET_FILE:tool>
    )
    set_tests_properties(logic_missing_argument PROPERTIES WILL_FAIL TRUE)

    add_test(
        NAME hard_real_time_logic_evaluates
        COMMAND $<TARGET_FILE:tool>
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
        COMMAND $<TARGET_FILE:tool>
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
        COMMAND $<TARGET_FILE:tool>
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
        COMMAND $<TARGET_FILE:tool>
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
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/hard-real-time/hard_real_time.logic"
            runtime_is_w=true
            program_is_w=true
            direct_logic_run=true
            this_run_counts_once=true
    )
    set_tests_properties(hard_real_time_logic_requires_inputs PROPERTIES
        WILL_FAIL TRUE
    )

    add_test(
        NAME arithmetic_data_addition
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/calculation/arithmetic.logic"
            left=12
            operator=+
            right=30
    )
    set_tests_properties(arithmetic_data_addition PROPERTIES
        PASS_REGULAR_EXPRESSION "result=42 calculations=1"
    )

    add_test(
        NAME arithmetic_data_subtraction
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/calculation/arithmetic.logic"
            left=42
            operator=-
            right=12
    )
    set_tests_properties(arithmetic_data_subtraction PROPERTIES
        PASS_REGULAR_EXPRESSION "result=30 calculations=1"
    )

    add_test(
        NAME arithmetic_data_multiplication
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/calculation/arithmetic.logic"
            left=7
            operator=*
            right=6
    )
    set_tests_properties(arithmetic_data_multiplication PROPERTIES
        PASS_REGULAR_EXPRESSION "result=42 calculations=1"
    )

    add_test(
        NAME arithmetic_data_division
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/calculation/arithmetic.logic"
            left=84
            operator=/
            right=2
    )
    set_tests_properties(arithmetic_data_division PROPERTIES
        PASS_REGULAR_EXPRESSION "result=42 calculations=1"
    )

    add_test(
        NAME arithmetic_data_division_by_zero
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/calculation/arithmetic.logic"
            left=12
            operator=/
            right=0
    )
    set_tests_properties(arithmetic_data_division_by_zero PROPERTIES
        WILL_FAIL TRUE
    )

    add_test(
        NAME arithmetic_data_requires_inputs
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/calculation/arithmetic.logic"
    )
    set_tests_properties(arithmetic_data_requires_inputs PROPERTIES
        WILL_FAIL TRUE
    )

    add_test(
        NAME deweight_calculation_values_stable_deduplication
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/calculation/de-weight.logic"
            calculation_values=12,36,12,0,-0,36
    )
    set_tests_properties(deweight_calculation_values_stable_deduplication
        PROPERTIES PASS_REGULAR_EXPRESSION
            "unique_values=\\[12,36,0\\] unique_count=3"
    )

    add_test(
        NAME deweight_calculation_values_empty_input
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/calculation/de-weight.logic"
            calculation_values=
    )
    set_tests_properties(deweight_calculation_values_empty_input
        PROPERTIES PASS_REGULAR_EXPRESSION
            "unique_values=\\[\\] unique_count=0"
    )

    add_test(
        NAME deweight_calculation_values_rejects_nonfinite_input
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/calculation/de-weight.logic"
            calculation_values=1,nan
    )
    set_tests_properties(deweight_calculation_values_rejects_nonfinite_input
        PROPERTIES WILL_FAIL TRUE
    )

    add_test(
        NAME deweight_calculation_values_requires_input
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/calculation/de-weight.logic"
    )
    set_tests_properties(deweight_calculation_values_requires_input
        PROPERTIES WILL_FAIL TRUE
    )

    add_test(
        NAME arithmetic_data_requires_count_rule
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/arithmetic_missing_count.logic"
            left=12
            operator=+
            right=30
    )
    set_tests_properties(arithmetic_data_requires_count_rule PROPERTIES
        WILL_FAIL TRUE
    )

    add_test(
        NAME arithmetic_data_requires_input_declaration
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/arithmetic_missing_input.logic"
            left=12
            operator=+
            right=30
    )
    set_tests_properties(arithmetic_data_requires_input_declaration PROPERTIES
        WILL_FAIL TRUE
    )

    add_test(
        NAME arithmetic_data_requires_output_rule
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/arithmetic_missing_output.logic"
            left=12
            operator=+
            right=30
    )
    set_tests_properties(arithmetic_data_requires_output_rule PROPERTIES
        WILL_FAIL TRUE
    )

    add_test(
        NAME state_logic_persists_latest_calculation
        COMMAND ${CMAKE_COMMAND}
            "-DRUNNER=$<TARGET_FILE:tool>"
            "-DSTATE_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/../logic/calculation/state.logic"
            "-DSTATE_DIR=${CMAKE_CURRENT_BINARY_DIR}/state-test"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_state.cmake"
    )

    add_test(
        NAME resource_logic_direct_calculation
        COMMAND ${CMAKE_COMMAND}
            "-DRUNNER=$<TARGET_FILE:tool>"
            "-DRESOURCE_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/../logic/calculation/resource.logic"
            "-DRESOURCE_DIR=${CMAKE_CURRENT_BINARY_DIR}/resource-test"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_resource.cmake"
    )

    add_test(
        NAME attribution_logic_refunds_count_on_success_and_failure
        COMMAND ${CMAKE_COMMAND}
            "-DRUNNER=$<TARGET_FILE:tool>"
            "-DATTRIBUTION_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/../logic/calculation/attribution.logic"
            "-DATTRIBUTION_DIR=${CMAKE_CURRENT_BINARY_DIR}/attribution-test"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_attribution.cmake"
    )

    add_test(
        NAME arithmetic_operator_precedence
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/arithmetic_precedence.logic"
    )
    set_tests_properties(arithmetic_operator_precedence PROPERTIES
        PASS_REGULAR_EXPRESSION "result=14 calculations=1"
    )

    add_test(
        NAME arithmetic_division_by_zero
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/division_by_zero.logic"
    )
    set_tests_properties(arithmetic_division_by_zero PROPERTIES WILL_FAIL TRUE)

    add_test(
        NAME course_logic_compiles_to_native_program
        COMMAND ${CMAKE_COMMAND}
            "-DCOMPILER=$<TARGET_FILE:course_compiler>"
            "-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/../logic/calculation/course.logic"
            "-DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/course-compiler-test/course-program"
            "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/course-compiler-test"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_course_compiler.cmake"
    )
endif()
