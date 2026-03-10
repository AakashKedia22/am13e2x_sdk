target_sources(${TARGET} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/log/src/log.c ${CMAKE_CURRENT_LIST_DIR}/log/src/log_freertos.c)

target_include_directories(${TARGET} PUBLIC ${CMAKE_CURRENT_LIST_DIR}/log/include)
