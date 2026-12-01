add_executable(quiet_hours_tests quiet_hours_tests.cpp)
target_include_directories(quiet_hours_tests PRIVATE ${CMAKE_SOURCE_DIR}/src)
add_catch_test(quiet_hours_tests)
