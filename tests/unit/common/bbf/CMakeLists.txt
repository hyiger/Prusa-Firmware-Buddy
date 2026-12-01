add_executable(bbf_tests ${CMAKE_SOURCE_DIR}/src/common/bbf.cpp bbf_tests.cpp)
target_include_directories(bbf_tests PRIVATE ${CMAKE_SOURCE_DIR}/src/common)
target_link_libraries(bbf_tests logging-mock)
add_catch_test(bbf_tests)
