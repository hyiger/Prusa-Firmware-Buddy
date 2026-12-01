add_executable(
  settings_backup_tests ${CMAKE_SOURCE_DIR}/src/feature/settings_backup/settings_backup_file.cpp
                        ${CMAKE_SOURCE_DIR}/src/common/crc32.cpp settings_backup_tests.cpp
  )
target_include_directories(
  settings_backup_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/stub ${CMAKE_SOURCE_DIR}/src
                                ${CMAKE_SOURCE_DIR}/src/common
  )
target_link_libraries(settings_backup_tests byte_utils)
add_catch_test(settings_backup_tests)
