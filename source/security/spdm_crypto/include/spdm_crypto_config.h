/* spdm_crypto_config.h
 *
 * Single place where the SPDM crypto backend is selected.
 *
 * Two implementations provide the identical libspdm cryptolib symbol set:
 *   SPDM_CRYPTO_BACKEND_WOLFSSL   -> wolfSSL/wolfCrypt   (all 6 families)
 *   SPDM_CRYPTO_BACKEND_TFPSA     -> TF-PSA-Crypto 1.3.0 (no SLH-DSA)
 *
 * Selected by the CMake option SPDM_CRYPTO_BACKEND. Exactly one backend
 * supplies the libspdm_* symbols at link time: there is no runtime dispatch,
 * no function-pointer table, and no vtable. That matters on a 512 KB part.
 *
 * Include this header instead of testing the CMake variable in C code.
 */

#ifndef SPDM_CRYPTO_CONFIG_H
#define SPDM_CRYPTO_CONFIG_H

/* ---- backend selection ---------------------------------------------- */
#if defined(SPDM_CRYPTO_BACKEND_WOLFSSL) && defined(SPDM_CRYPTO_BACKEND_TFPSA)
    #error "Select exactly one SPDM crypto backend, not both"
#endif

#if !defined(SPDM_CRYPTO_BACKEND_WOLFSSL) && \
    !defined(SPDM_CRYPTO_BACKEND_TFPSA)
    #error "No SPDM crypto backend selected. Define SPDM_CRYPTO_BACKEND_WOLFSSL or SPDM_CRYPTO_BACKEND_TFPSA"
#endif

/* ---- libspdm contract macros ---------------------------------------- */
/* The libspdm cryptolib headers gate every prototype on LIBSPDM_*_SUPPORT.
 * libspdm DERIVES the aggregate macros (LIBSPDM_ECDSA_SUPPORT etc.) from
 * granular per-parameter flags inside libspdm_lib_config.h, so defining the
 * aggregates ourselves is both redundant and a -Wmacro-redefined error.
 *
 * Pulling libspdm's own config in here is the correct move: it is the single
 * authority for which algorithms exist, and it makes the libspdm_* symbols
 * and the negotiation table below agree by construction.
 */
#include "internal/libspdm_lib_config.h"

/* ---- algorithm availability ----------------------------------------- */
/* SPDM negotiation must not advertise what the selected backend or the
 * libspdm configuration does not actually provide. Derived from the same
 * macros the cryptolib headers used, so they cannot drift. */

#define SPDM_CRYPTO_HAS_SHA256     LIBSPDM_SHA256_SUPPORT
#define SPDM_CRYPTO_HAS_SHA384     LIBSPDM_SHA384_SUPPORT
#define SPDM_CRYPTO_HAS_SHA512     LIBSPDM_SHA512_SUPPORT
#define SPDM_CRYPTO_HAS_SHA3       (LIBSPDM_SHA3_256_SUPPORT || \
                                    LIBSPDM_SHA3_384_SUPPORT || \
                                    LIBSPDM_SHA3_512_SUPPORT)
#define SPDM_CRYPTO_HAS_AES_GCM    LIBSPDM_AEAD_GCM_SUPPORT
#define SPDM_CRYPTO_HAS_ECDSA_P256 LIBSPDM_ECDSA_P256_SUPPORT
#define SPDM_CRYPTO_HAS_ECDSA_P384 LIBSPDM_ECDSA_P384_SUPPORT
#define SPDM_CRYPTO_HAS_RSA2048    LIBSPDM_RSA_SSA_2048_SUPPORT
#define SPDM_CRYPTO_HAS_MLDSA      LIBSPDM_ML_DSA_SUPPORT
#define SPDM_CRYPTO_HAS_SLHDSA     LIBSPDM_SLH_DSA_SUPPORT

/* FN-DSA is off in both backends for flash reasons; wolfSSL gates it behind
 * WOLFSSL_FALCON_VERIFY_ONLY which this profile does not set. */
#define SPDM_CRYPTO_HAS_FNDSA      0

/* ---- backend-specific caveats --------------------------------------- */
#if defined(SPDM_CRYPTO_BACKEND_TFPSA)
    /* TF-PSA-Crypto 1.3.0 ships no PQC implementation at all: there is no
     * PSA_ALG_ML_DSA or PSA_ALG_SLH_DSA, so neither family may be
     * advertised regardless of how libspdm is configured. */
    #undef  SPDM_CRYPTO_HAS_MLDSA
    #define SPDM_CRYPTO_HAS_MLDSA 0
    #undef  SPDM_CRYPTO_HAS_SLHDSA
    #define SPDM_CRYPTO_HAS_SLHDSA 0
#endif

#endif /* SPDM_CRYPTO_CONFIG_H */
