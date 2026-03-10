set(TARGET hal_${TI_SDK_CONFIG})

add_library(${TARGET})

target_include_directories(${TARGET} PUBLIC ${CMAKE_CURRENT_LIST_DIR}/include)

target_sources(${TARGET} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/src/I2c/I2c_Hal_Common.c)
target_sources(${TARGET} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/src/I2c/I2c_Hal_Controller.c)
target_sources(${TARGET} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/src/I2c/I2c_Hal_Target.c)
target_sources(${TARGET} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/src/Spi/Spi_Hal.c)
target_sources(${TARGET} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/src/Uart/Uart_Hal.c)

target_link_libraries(${TARGET} ${TI_SDK_CONFIG})
target_link_libraries(${TARGET} driverlib_${TI_SDK_CONFIG})

ti_sdk_copy_library_to_libs_folder(${TARGET})
