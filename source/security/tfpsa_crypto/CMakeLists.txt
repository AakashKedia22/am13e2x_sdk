# source/security/tfpsa_crypto/CMakeLists.txt
#
# Builds TF-PSA-Crypto as a static library from the vendored submodule at
# source/third_party/tf-psa-crypto (AakashKedia22 fork).
#
# Upstream's own CMakeLists assumes a hosted POSIX environment; this part has
# no OS, so the sources are listed explicitly here and only what SPDM needs is
# pulled in.

set(TP_DIR ${CMAKE_SOURCE_DIR}/source/third_party/tf-psa-crypto)

if(NOT EXISTS ${TP_DIR}/core/psa_crypto.c)
    message(FATAL_ERROR
        "TF-PSA-Crypto submodule is not initialised. Run:\n"
        "  git submodule update --init source/third_party/tf-psa-crypto")
endif()

# The driver wrappers are generated from Jinja templates and are gitignored
# inside the submodule, so a fresh clone will not have them. Generate once:
#   python3 scripts/generate_driver_wrappers.py   (needs jinja2 + jsonschema)
if(NOT EXISTS ${TP_DIR}/core/psa_crypto_driver_wrappers.h)
    message(FATAL_ERROR
        "TF-PSA-Crypto generated sources are missing. From the submodule root:\n"
        "  pip install jinja2 jsonschema\n"
        "  git submodule update --init framework\n"
        "  python3 scripts/generate_driver_wrappers.py")
endif()

set(TARGET tfpsa_crypto_${TI_SDK_CONFIG})
add_library(${TARGET} STATIC
    # --- core: PSA API surface + key store ---
    ${TP_DIR}/core/psa_crypto.c
    ${TP_DIR}/core/psa_crypto_slot_management.c
    ${TP_DIR}/core/psa_crypto_storage.c
    ${TP_DIR}/core/psa_crypto_client.c
    ${TP_DIR}/core/psa_crypto_random.c
    ${TP_DIR}/core/psa_util.c
    # Generated from scripts/generate_driver_wrappers.py (jinja templates).
    # Committed after generation so a plain SDK build needs no Python deps.
    ${TP_DIR}/core/psa_crypto_driver_wrappers_no_static.c
    # --- builtin: PSA operation wrappers ---
    ${TP_DIR}/drivers/builtin/src/psa_crypto_mac.c
    ${TP_DIR}/drivers/builtin/src/psa_crypto_aead.c
    ${TP_DIR}/drivers/builtin/src/psa_crypto_hash.c
    ${TP_DIR}/drivers/builtin/src/psa_crypto_cipher.c
    ${TP_DIR}/drivers/builtin/src/psa_crypto_rsa.c
    ${TP_DIR}/drivers/builtin/src/psa_crypto_ecp.c
    # --- builtin: primitives ---
    ${TP_DIR}/drivers/builtin/src/sha256.c
    ${TP_DIR}/drivers/builtin/src/sha512.c
    ${TP_DIR}/drivers/builtin/src/sha3.c
    ${TP_DIR}/drivers/builtin/src/aes.c
    ${TP_DIR}/drivers/builtin/src/cmac.c
    ${TP_DIR}/drivers/builtin/src/ecp.c
    ${TP_DIR}/drivers/builtin/src/ecp_curves.c
    ${TP_DIR}/drivers/builtin/src/ecdsa.c
    ${TP_DIR}/drivers/builtin/src/rsa.c
    ${TP_DIR}/drivers/builtin/src/bignum.c
    ${TP_DIR}/drivers/builtin/src/bignum_core.c
    ${TP_DIR}/drivers/builtin/src/bignum_mod.c
    ${TP_DIR}/drivers/builtin/src/bignum_mod_raw.c
    # --- builtin: entropy + DRBG ---
    ${TP_DIR}/drivers/builtin/src/entropy.c
    ${TP_DIR}/drivers/builtin/src/entropy_poll.c
    ${TP_DIR}/drivers/builtin/src/ctr_drbg.c
    ${TP_DIR}/drivers/builtin/src/hmac_drbg.c
)

target_include_directories(${TARGET} PUBLIC
    ${TP_DIR}/include
    ${TP_DIR}/core
    ${TP_DIR}/dispatch
    ${TP_DIR}/platform
    ${TP_DIR}/utilities
    ${TP_DIR}/drivers/builtin/include
    ${TP_DIR}/drivers/builtin/include/mbedtls
    ${TP_DIR}/drivers/builtin/src
    # PQCP (ML-DSA) private headers, e.g. tf-psa-crypto/private/mldsa.h,
    # which the generated driver-wrapper header pulls in unconditionally.
    ${TP_DIR}/drivers/pqcp/include
    ${TP_DIR}/extras
)

# Third-party code carries its own warning hygiene; the SDK's -Werror would
# reject it for style reasons that are not defects.
target_compile_options(${TARGET} PRIVATE -Wno-everything)

target_link_libraries(${TARGET} PUBLIC ${TI_SDK_CONFIG})
ti_sdk_copy_library_to_libs_folder(${TARGET})
