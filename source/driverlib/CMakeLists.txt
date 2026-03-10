set(TARGET driverlib_${TI_SDK_CONFIG})

add_library(${TARGET})

include(driverlib.cmake)

target_link_libraries(${TARGET} ${TI_SDK_CONFIG})

ti_sdk_copy_library_to_libs_folder(${TARGET})
