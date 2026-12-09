# source/security/spdm_crypto/CMakeLists.txt
#
# SPDM cryptolib shim (libspdm_libspdm_* symbols) over a selected crypto
# backend.
#
#   cmake -DSPDM_CRYPTO_BACKEND=wolfssl  ...
#   cmake -DSPDM_CRYPTO_BACKEND=tfpsa    ...
#
# Both backends expose the same libspdm cryptolib symbol set, so libspdm is
# compiled once and linked against whichever is selected. There is no runtime
# dispatch and no function-pointer table: exactly one backend is compiled in.
#
# The backend libraries themselves are built by their own sibling targets:
#   source/security/wolfssl_crypto   -> wolfssl_crypto_<cfg>
#   source/security/tfpsa_crypto     -> tfpsa_crypto_<cfg>
# This target only adds the libspdm_* shim and links one of them.

set(SPDM_CRYPTO_BACKEND "wolfssl" CACHE STRING "SPDM crypto backend: wolfssl | tfpsa")
set_property(CACHE SPDM_CRYPTO_BACKEND PROPERTY STRINGS wolfssl tfpsa)

if(SPDM_CRYPTO_BACKEND STREQUAL "wolfssl")
    set(BACKEND_TARGET  wolfssl_crypto_${TI_SDK_CONFIG})
    set(BACKEND_DEFINES SPDM_CRYPTO_BACKEND_WOLFSSL)
    set(SHIM_DIR ${CMAKE_CURRENT_LIST_DIR}/wolfssl_hook)
    set(BACKEND_AVAILABLE ${TI_SDK_INCLUDE_WOLFSSL_CRYPTO})
    message(STATUS
        "SPDM crypto backend: wolfSSL. All families except FN-DSA.")
elseif(SPDM_CRYPTO_BACKEND STREQUAL "tfpsa")
    set(BACKEND_TARGET  tfpsa_crypto_${TI_SDK_CONFIG})
    set(BACKEND_DEFINES SPDM_CRYPTO_BACKEND_TFPSA)
    set(SHIM_DIR ${CMAKE_CURRENT_LIST_DIR}/tfpsa_hook)
    set(BACKEND_AVAILABLE ${TI_SDK_INCLUDE_TFPSA_CRYPTO})
    message(STATUS
        "SPDM crypto backend: TF-PSA-Crypto 1.3.0. SLH-DSA is not implemented "
        "upstream; SPDM_CRYPTO_HAS_SLHDSA=0 and it will not be advertised.")
else()
    message(FATAL_ERROR
        "SPDM_CRYPTO_BACKEND='${SPDM_CRYPTO_BACKEND}' is invalid. "
        "Valid values: wolfssl, tfpsa.")
endif()

if(NOT BACKEND_AVAILABLE)
    message(FATAL_ERROR
        "SPDM_CRYPTO_BACKEND=${SPDM_CRYPTO_BACKEND} but the matching SDK module "
        "is disabled. Set TI_SDK_INCLUDE_WOLFSSL_CRYPTO / TI_SDK_INCLUDE_TFPSA_CRYPTO "
        "to ON.")
endif()

# ---------------------------------------------------------------------------
# SPDM cryptolib shim (our code: held to SDK warnings)
# ---------------------------------------------------------------------------
set(TARGET spdm_crypto_${TI_SDK_CONFIG})
add_library(${TARGET})

target_include_directories(${TARGET} PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/include
    ${SHIM_DIR}                 # backend-internal headers (rng accessor, DER)
    # libspdm's cryptolib contract headers. The <hal/...> prefix below is
    # libspdm's own hal/ tree, NOT the SDK's source/hal.
    ${CMAKE_SOURCE_DIR}/source/third_party/libspdm/include
)
target_compile_definitions(${TARGET} PRIVATE ${BACKEND_DEFINES})

foreach(SHIM hash mac aead rng ec rsa mldsa slhdsa)
    if(EXISTS ${SHIM_DIR}/spdm_${SHIM}.c)
        target_sources(${TARGET} PRIVATE ${SHIM_DIR}/spdm_${SHIM}.c)
    endif()
endforeach()

target_link_libraries(${TARGET} PUBLIC
    ${TI_SDK_CONFIG}
    ${BACKEND_TARGET}
)
ti_sdk_copy_library_to_libs_folder(${TARGET})
