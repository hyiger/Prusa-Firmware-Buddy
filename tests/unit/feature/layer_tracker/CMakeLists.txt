add_executable(
  layer_tracker_tests ${CMAKE_SOURCE_DIR}/src/feature/layer_tracker/layer_tracker.cpp
                      layer_tracker_tests.cpp
  )
target_include_directories(layer_tracker_tests PRIVATE ${CMAKE_SOURCE_DIR}/src)
add_catch_test(layer_tracker_tests)
