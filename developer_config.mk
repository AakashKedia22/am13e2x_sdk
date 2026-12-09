
#
# This defines make variables which a user will likely change based
# on their day to day development needs
#

# Valid values: folder names under source/device/
TI_SDK_DEVICE?=am13e230x

#
# IMPORTANT: you MUST do `make clean` and then build for changes to this flag to take effect
#
# when ON, both libraries and executables (examples, test) are built using cmake
# when OFF, only libraries are built using cmake
#
# if you only use IDE projects you can keep this flag as OFF
#
TI_SDK_CMAKE_BUILD_EXE_TARGETS?=ON

# Valid values: ON, OFF
CMAKE_VERBOSE_MAKEFILE?=OFF

# Valid values: FATAL, ERROR, WARNING, NOTICE, STATUS, VERBOSE, DEBUG, TRACE
CMAKE_LOG_LEVEL?=NOTICE

#
# Variables below are only for TI internal use, do not modify
#

# Valid values: ON, OFF
#
# SPDM crypto stack. Three independently buildable layers:
#   TI_SDK_INCLUDE_TFPSA_CRYPTO   TF-PSA-Crypto library (submodule)
#   TI_SDK_INCLUDE_WOLFSSL_CRYPTO wolfSSL/wolfCrypt library (submodule)
#   TI_SDK_INCLUDE_SPDM_CRYPTO    libspdm cryptolib shim over one backend
# SPDM_CRYPTO_BACKEND picks which backend the shim links: wolfssl | tfpsa
TI_SDK_INCLUDE_TFPSA_CRYPTO?=OFF
TI_SDK_INCLUDE_WOLFSSL_CRYPTO?=OFF
TI_SDK_INCLUDE_SPDM_CRYPTO?=OFF
SPDM_CRYPTO_BACKEND?=wolfssl

# Valid values: OFF, ON
TI_SDK_KW_BUILD?=OFF

#
# Enable code coverage instrumentation for dynamic analysis.
# When ON, coverage variant libraries (<lib>_coverage) are built with
# instrumentation flags and tests link against them.
#
# Valid values: OFF, ON
TI_SDK_CODE_COVERAGE?=OFF