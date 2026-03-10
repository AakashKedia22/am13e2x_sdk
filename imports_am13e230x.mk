
# This file is AUTO GENERATED.
# To update defaults checked into git, update the metadata instead of editing this file directly.
# Then run "make gen-importfiles" from the root of the SDK to regenerate this file.

# ~~~
# Enable or disable toolchain's in build
# ~~~
# Following defaults are based on "enableFlag" under "getBuildCombos" in ".project/device/project_am13e230x.js"
M33_TI_ARM_CLANG_BUILD_ENABLE?=y
M33_IAR_ARM_BUILD_ENABLE?=n

# ~~~
# Tools versions
# ~~~
# Following defaults are based on "getToolsVersion" in ".project/device/project_am13e230x.js"
CCS_VERSION=ccs2050
SYSCFG_VERSION=sysconfig_1.27.0

TI_ARM_CLANG_TOOLCHAIN_VERSION=ti-cgt-armllvm_4.0.4.LTS
IAR_ARM_TOOLCHAIN_VERSION=9.70.1

# ~~~
# Tools path
# ~~~
ifeq ($(OS_NAME),WINDOWS)
    # CCS IDE Path's
    export CCS_PATH=C:/ti/$(CCS_VERSION)/ccs
    export CCS_CLI=$(CCS_PATH)/eclipse/ccs-server-cli.bat

    # SysCfg Path's
    export SYSCFG_PATH = C:/ti/$(SYSCFG_VERSION)

    # IAR IDE Path's
    export IAR_PATH=C:/iar/ewarm-$(IAR_ARM_TOOLCHAIN_VERSION)/arm
    export IAR_CLI=$(IAR_PATH)/../common/bin/iarbuild
endif
ifeq ($(OS_NAME),LINUX)
    # CCS IDE Path's
    export CCS_PATH=$(HOME)/ti/$(CCS_VERSION)/ccs
    export CCS_CLI=$(CCS_PATH)/eclipse/ccs-server-cli.sh

    # SysCfg Path's
    export SYSCFG_PATH=$(HOME)/ti/$(SYSCFG_VERSION)

    # IAR IDE Path's
    export IAR_PATH=/opt/iarsystems/bxarm-$(IAR_ARM_TOOLCHAIN_VERSION)/arm
    # TODO: need to find equivalent in linux for IAR
    export IAR_CLI=/opt/iarsystems/bxarm-$(IAR_ARM_TOOLCHAIN_VERSION)/common/bin/iarbuild
endif

# ~~~
# Toolchain path's as used by cmake
# ~~~
TI_ARM_CLANG_TOOLCHAIN_PATH=$(CCS_PATH)/tools/compiler/$(TI_ARM_CLANG_TOOLCHAIN_VERSION)
IAR_ARM_TOOLCHAIN_PATH=$(IAR_PATH)
