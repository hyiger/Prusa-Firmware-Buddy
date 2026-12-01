add_executable(
  print_history_tests ${CMAKE_SOURCE_DIR}/src/feature/print_history/print_history.cpp
                      print_history_tests.cpp
  )
target_include_directories(
  print_history_tests PRIVATE ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/include
  )
add_catch_test(print_history_tests)
