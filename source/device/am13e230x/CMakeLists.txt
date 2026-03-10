set(TARGET ${TI_SDK_DEVICE})

add_library(${TARGET})

target_sources(${TARGET} PRIVATE src/startup_${TI_SDK_CGT}.c)

target_include_directories(${TARGET} PUBLIC include include/hw)

target_compile_definitions(${TARGET} PUBLIC __DEVICE_SHORT__="${TI_SDK_DEVICE}")
target_compile_definitions(${TARGET} PUBLIC __DEVICE_LONG__="AM13E230x")

target_link_libraries(${TARGET} PUBLIC cmsis_core compiler_${TI_SDK_CPU}_${TI_SDK_CGT})

ti_sdk_copy_library_to_libs_folder(${TARGET})
