# CMake generated Testfile for 
# Source directory: /mnt/j/object/w/tool
# Build directory: /mnt/j/object/w/tool/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(logic_valid_expression "/mnt/j/object/w/tool/build/tool" "/mnt/j/object/w/tool/../logic/hard-real-time/hard_real_time.logic")
set_tests_properties(logic_valid_expression PROPERTIES  PASS_REGULAR_EXPRESSION "true" _BACKTRACE_TRIPLES "/mnt/j/object/w/tool/CMakeLists.txt;15;add_test;/mnt/j/object/w/tool/CMakeLists.txt;0;")
add_test(logic_operator_precedence "/mnt/j/object/w/tool/build/tool" "/mnt/j/object/w/tool/tests/precedence.logic")
set_tests_properties(logic_operator_precedence PROPERTIES  PASS_REGULAR_EXPRESSION "false" _BACKTRACE_TRIPLES "/mnt/j/object/w/tool/CMakeLists.txt;24;add_test;/mnt/j/object/w/tool/CMakeLists.txt;0;")
add_test(logic_invalid_expression "/mnt/j/object/w/tool/build/tool" "/mnt/j/object/w/tool/tests/invalid.logic")
set_tests_properties(logic_invalid_expression PROPERTIES  WILL_FAIL "TRUE" _BACKTRACE_TRIPLES "/mnt/j/object/w/tool/CMakeLists.txt;33;add_test;/mnt/j/object/w/tool/CMakeLists.txt;0;")
add_test(logic_missing_argument "/mnt/j/object/w/tool/build/tool")
set_tests_properties(logic_missing_argument PROPERTIES  WILL_FAIL "TRUE" _BACKTRACE_TRIPLES "/mnt/j/object/w/tool/CMakeLists.txt;40;add_test;/mnt/j/object/w/tool/CMakeLists.txt;0;")
