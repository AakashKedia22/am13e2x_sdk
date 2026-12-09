# source/security/wolfssl_crypto/CMakeLists.txt
#
# Builds wolfSSL/wolfCrypt as a static library from the vendored submodule at
# source/third_party/wolfssl (AakashKedia22 fork, branch am13e2x-enablement).
#
# Upstream assumes a hosted POSIX environment. This part has no OS, so the
# build is driven by source/third_party/wolfssl_config/user_settings.h
# (WOLFSSL_USER_SETTINGS) and the explicit module list below.

set(TP_DIR ${CMAKE_SOURCE_DIR}/source/third_party/wolfssl)
set(CFG_DIR ${CMAKE_SOURCE_DIR}/source/third_party/wolfssl_config)

if(NOT EXISTS ${TP_DIR}/wolfcrypt/src/wolfcrypt.c
   AND NOT EXISTS ${TP_DIR}/wolfcrypt/src/hmac.c)
    message(FATAL_ERROR
        "wolfSSL submodule is not initialised. Run:\n"
        "  git submodule update --init source/third_party/wolfssl")
endif()

if(NOT EXISTS ${CFG_DIR}/user_settings.h)
    message(FATAL_ERROR
        "wolfSSL user_settings.h missing at ${CFG_DIR}. "
        "This file selects the AM13E2x feature set; see the plan doc.")
endif()
set(TARGET wolfssl_crypto_${TI_SDK_CONFIG})
add_library(${TARGET} STATIC
    ${TP_DIR}/wolfcrypt/src/sha256.c
    ${TP_DIR}/wolfcrypt/src/sha512.c
    ${TP_DIR}/wolfcrypt/src/sha3.c
    ${TP_DIR}/wolfcrypt/src/hmac.c
    ${TP_DIR}/wolfcrypt/src/cmac.c
    ${TP_DIR}/wolfcrypt/src/aes.c
    ${TP_DIR}/wolfcrypt/src/ecc.c
    ${TP_DIR}/wolfcrypt/src/rsa.c
    ${TP_DIR}/wolfcrypt/src/wc_mldsa.c
    ${TP_DIR}/wolfcrypt/src/wc_slhdsa.c
    ${TP_DIR}/wolfcrypt/src/random.c
    ${TP_DIR}/wolfcrypt/src/wolfentropy.c
    ${TP_DIR}/wolfcrypt/src/hash.c
    ${TP_DIR}/wolfcrypt/src/sha.c
    ${TP_DIR}/wolfcrypt/src/asn.c
    ${TP_DIR}/wolfcrypt/src/coding.c
    ${TP_DIR}/wolfcrypt/src/wolfmath.c
    ${TP_DIR}/wolfcrypt/src/integer.c
    ${TP_DIR}/wolfcrypt/src/sp_int.c
    ${TP_DIR}/wolfcrypt/src/sp_c32.c
    ${TP_DIR}/wolfcrypt/src/memory.c
    ${TP_DIR}/wolfcrypt/src/error.c
    ${TP_DIR}/wolfcrypt/src/wc_port.c
)

target_include_directories(${TARGET} PUBLIC
    ${CFG_DIR}      # user_settings.h
    ${TP_DIR}
)

# WOLFSSL_USER_SETTINGS makes wolfSSL include user_settings.h instead of
# generating wolfssl/options.h.
target_compile_definitions(${TARGET} PUBLIC WOLFSSL_USER_SETTINGS)

# Third-party code carries its own warning hygiene; the SDK's -Werror would
# reject it for style reasons that are not defects.
target_compile_options(${TARGET} PRIVATE -Wno-everything)

target_link_libraries(${TARGET} PUBLIC ${TI_SDK_CONFIG})
ti_sdk_copy_library_to_libs_folder(${TARGET})
