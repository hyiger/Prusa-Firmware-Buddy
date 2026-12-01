target_include_directories(firmware PRIVATE . include)

target_sources(firmware PRIVATE nozzle_cleaner.cpp)

if(HAS_INDX)
  target_sources(firmware PRIVATE tool_nozzle_cleaning.cpp)
endif()
