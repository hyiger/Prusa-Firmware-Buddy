add_executable(
  print_time_correction_tests
  ${CMAKE_SOURCE_DIR}/src/feature/print_time_correction/print_time_correction.cpp
  print_time_correction_tests.cpp
  )
target_include_directories(print_time_correction_tests PRIVATE ${CMAKE_SOURCE_DIR}/src)
add_catch_test(print_time_correction_tests)
