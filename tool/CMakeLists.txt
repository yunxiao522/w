cmake_minimum_required(VERSION 3.16)

project(tool LANGUAGES C)

include(CTest)

add_executable(tool main.c)
set_target_properties(tool PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

if(BUILD_TESTING)
    add_test(
        NAME logic_valid_expression
        COMMAND $<TARGET_FILE:tool>
            "${CMAKE_CURRENT_SOURCE_DIR}/../logic/hard-real-time/hard_real_time.logic"
    )
    set_tests_properties(logic_valid_expression PROPERTIES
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

    add_test(NAME logic_missing_argument COMMAND $<TARGET_FILE:tool>)
    set_tests_properties(logic_missing_argument PROPERTIES WILL_FAIL TRUE)
endif()
