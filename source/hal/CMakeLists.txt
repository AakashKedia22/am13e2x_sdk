set(TARGET hal_${TI_SDK_CONFIG})

add_library(${TARGET})

include(hal.cmake)

target_link_libraries(${TARGET} ${TI_SDK_CONFIG})

if(TI_SDK_INCLUDE_DRIVERLIB)
    target_link_libraries(${TARGET} driverlib_${TI_SDK_CONFIG})
endif()

ti_sdk_copy_library_to_libs_folder(${TARGET})

if(TI_SDK_CODE_COVERAGE)
    ti_sdk_add_coverage_target(${TARGET})
endif()
