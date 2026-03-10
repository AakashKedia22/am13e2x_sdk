# ~~~
# This file contains device specific functions and variables
# ~~~

# List the TI SDK configurations target names
list(APPEND TI_SDK_CONFIG_LIST ti_sdk_cfg_default)

if(TI_SDK_CGT STREQUAL "ti_arm_clang")
    set(TI_SDK_INCLUDE_AI ON)
endif()
set(TI_SDK_INCLUDE_BOARD_TIDA010997 ON)
set(TI_SDK_INCLUDE_CMSIS_CORE ON)
set(TI_SDK_INCLUDE_CMSIS_DSP ON)
set(TI_SDK_INCLUDE_COMPATIBILITY_STM32G4_HAL ON)
set(TI_SDK_INCLUDE_DCL ON)
set(TI_SDK_INCLUDE_DRIVERLIB ON)
if(EXISTS ${CMAKE_SOURCE_DIR}/source/kernel/freertos/portable/${TI_SDK_CGT}/${TI_SDK_CPU})
    set(TI_SDK_INCLUDE_FREERTOS ON)
endif()
set(TI_SDK_INCLUDE_HAL ON)
set(TI_SDK_INCLUDE_MATHLIB_FASTRTS ON)
set(TI_SDK_INCLUDE_REALTIMELIB ON)
set(TI_SDK_INCLUDE_SOLUTION_MOTOR_CONTROL ON)
# Disable template build for KW builds
if(TI_SDK_KW_BUILD STREQUAL "ON")
    set(TI_SDK_INCLUDE_TEMPLATES OFF)
else()
    # Both are off as we have already checked the build for AM2Cx
    set(TI_SDK_INCLUDE_TEMPLATES OFF)
endif()

# ~~~
# Return the list of sysconfig generated .c and .h files
# ~~~
function(ti_sdk_get_sys_config_generated_files
         SYSCONFIG_OUTPUT_DIR
         SYSCONFIG_OUTPUT_C_FILES
         SYSCONFIG_OUTPUT_H_FILES)

    # returns the variables SYSCONFIG_OUTPUT_C_FILES, SYSCONFIG_OUTPUT_H_FILES set with the values to the caller
    set(SYSCONFIG_OUTPUT_C_FILES
        ${SYSCONFIG_OUTPUT_DIR}/ti_sdk_dl_config.c
        PARENT_SCOPE)
    set(SYSCONFIG_OUTPUT_H_FILES
        ${SYSCONFIG_OUTPUT_DIR}/ti_sdk_dl_config.h
        PARENT_SCOPE)

endfunction()
