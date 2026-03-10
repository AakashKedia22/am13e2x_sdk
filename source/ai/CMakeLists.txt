set(TARGET ai_${TI_SDK_CONFIG})

add_library(${TARGET})

include(${CMAKE_CURRENT_LIST_DIR}/dap/dap.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/npu/npu.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/feature_extract/feature_extract.cmake)

ti_sdk_copy_library_to_libs_folder(${TARGET})
