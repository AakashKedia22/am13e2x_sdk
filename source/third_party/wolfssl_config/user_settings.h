/* user_settings.h — wolfSSL / wolfCrypt for TI AM13E230x (Cortex-M33)
 *
 * SOFTWARE-ONLY profile. No crypto callbacks, no hardware offload of any
 * algorithm, despite the part having an AES/DTHE block. Everything below is
 * portable C compiled for ARMv8-M.
 *
 * Enabled algorithm families (as requested):
 *   AES        AES-128/256 ECB/CBC/CTR/GCM/CCM + CMAC
 *   Hash       SHA-256/384/512, SHA-3 (+SHAKE), HMAC
 *   ECDSA      ECC P-256/384 (+P-521 optional, off)
 *   RSA        2048/3072 (+4096 optional, off)
 *   ML-DSA     FIPS 204 (Dilithium), all parameter sets
 *   FN-DSA     FIPS 206 (Falcon)          -> HAVE_FALCON   [DISABLED]
 *   SLH-DSA    FIPS 205 (SPHINCS+)        -> WOLFSSL_HAVE_SLHDSA
 *
 * Every define was checked to exist in wolfSSL v5.9.4-stable.
 *
 * Part: Cortex-M33, FLASH 512 KB (2x256 KB), RAM 128 KB (96 KB + 32 KB).
 * NOTE: this profile does NOT fit in that budget. See plans doc for the
 * measured numbers and the memory strategy required.
 */

#ifndef AM13E230X_USER_SETTINGS_H
#define AM13E230X_USER_SETTINGS_H

/* ---- platform ------------------------------------------------------- */
#define WOLFSSL_ARM
#define WOLFSSL_ARM_ARCH 8            /* ARMv8-M */
#define WOLFSSL_NO_SOCK
#define NO_WRITEV              /* without this, ssl.h pulls sys/uio.h */
#define NO_FILESYSTEM
#define WOLFSSL_USER_IO
#define SINGLE_THREADED
#define WOLFSSL_SMALL_STACK

/* PQC gates (ML-DSA / FN-DSA / SLH-DSA) are still flagged experimental in
 * 5.9.4. Required or settings.h refuses to build with HAVE_FALCON etc. */
#define WOLFSSL_EXPERIMENTAL_SETTINGS

/* ---- math ----------------------------------------------------------- */
/* Full SP math gives ECC + RSA without fastmath. */
#define WOLFSSL_SP_MATH_ALL
#define SP_WORD_SIZE 32
#define WOLFSSL_HAVE_SP_ECC
#define WOLFSSL_HAVE_SP_RSA
#define WOLFSSL_KEY_GEN

/* ---- hash / mac ----------------------------------------------------- */
#define WOLFSSL_SHA256
#define WOLFSSL_SHA384
#define WOLFSSL_SHA512
#define WOLFSSL_SHA3                  /* also required by wolfEntropy + PQC */
#define WOLFSSL_SHAKE128
#define WOLFSSL_SHAKE256
#define HAVE_HMAC
#define WOLFSSL_CMAC

/* ---- symmetric ------------------------------------------------------ */
#define WOLFSSL_AES_128
#define WOLFSSL_AES_256
#define WOLFSSL_AES_COUNTER
#define HAVE_AESGCM
#define HAVE_AESCCM
#define HAVE_AES_CBC
#define WOLFSSL_AES_DIRECT           /* needed by PQC sampling paths */

/* ---- ECDSA ---------------------------------------------------------- */
#define HAVE_ECC
#define ECC_TIMING_RESISTANT
#define ALT_ECC_SIZE
#define WOLFSSL_VALIDATE_ECC_IMPORT
#define WOLFSSL_VALIDATE_ECC_KEYGEN
/* P-521 adds ~6 KB; off unless SPDM negotiation needs it. */
#define NO_ECC521

/* ---- RSA ------------------------------------------------------------ */
/* RSA is ON in this profile (contrast with the previous PSK-only plan). */
#define WC_RSA_PSS          /* wc_RsaPSS_Sign_ex/_Verify_ex/_CheckPadding */
#define WC_RSA_BLINDING
#define WOLFSSL_ASN_TEMPLATE

/* ---- ML-DSA (FIPS 204, ex-Dilithium) -------------------------------- */
/* Parent gate is HAVE_DILITHIUM, which maps to WOLFSSL_HAVE_MLDSA.
 * Set the modern name; settings.h propagates to the legacy gate. */
#define WOLFSSL_HAVE_MLDSA
#define HAVE_DILITHIUM
/* Do NOT define WOLFSSL_MLDSA_VERIFY_ONLY: wolfSSL tests it with #ifndef,
 * so even `#define ... 0` would compile out key generation and signing. */

/* ---- FN-DSA (FIPS 206, ex-Falcon) ----------------------------------- */
/* ---- FN-DSA (FIPS 206, ex-Falcon) — DISABLED ------------------------- */
/* Falcon's C fallback is the single largest module in the build (~169 KB
 * unoptimized, ~34 KB after link-time dead-code elimination) for an algorithm
 * SPDM does not require. Not enabled.
 * If re-enabling: HAVE_FALCON, and do NOT define WOLFSSL_FALCON_VERIFY_ONLY
 * (tested with #ifndef, so defining it at all removes signing). */
/* #define HAVE_FALCON */

/* ---- SLH-DSA (FIPS 205, ex-SPHINCS+) -------------------------------- */
#define WOLFSSL_HAVE_SLHDSA
/* SHA2 instantiation; SHAKE variants come from WOLFSSL_SHA3 above. */
#define WOLFSSL_SLHDSA_SHA2

/* ---- RNG / DRBG ----------------------------------------------------- */
#define HAVE_HASHDRBG
#define HAVE_ENTROPY_MEMUSE
#define WC_RNG_SEED_CB

/* Without a custom seed hook wolfSSL assumes a POSIX host, pulls in fcntl.h
 * and unistd.h, and fails to build on bare metal. CUSTOM_RAND_GENERATE_SEED
 * selects the bare-metal include path and supplies wc_GenerateSeed for us.
 * The seed bytes come from wolfEntropy via HAVE_ENTROPY_MEMUSE. */
#define CUSTOM_RAND_GENERATE_SEED wolfssl_am13e2_rng_seed

/* wolfentropy.c auto-selects the Cortex-A CP15 branch because this compiler
 * defines __arm__. Cortex-M33 has no CP15, so that instruction hard-faults.
 * Override with an application-provided SysTick counter. */
#ifdef __cplusplus
extern "C" {
#endif
unsigned long long wolfssl_am13e2_hires_timer(void);
int wolfssl_am13e2_rng_seed(unsigned char* output, unsigned int sz);
#ifdef __cplusplus
}
#endif
#define CUSTOM_ENTROPY_TIMEHIRES() wolfssl_am13e2_hires_timer()

/* Default pool is 1<<14 words = 128 KB of .data, larger than this part.
 * 1<<8 = 256 words = 2 KB, the supported minimum. */
#define ENTROPY_NUM_WORDS_BITS 8

/* ---- trim ----------------------------------------------------------- */
#define NO_DH
#define NO_DSA
#define NO_DES3
#define NO_MD4
#define NO_MD5
#define NO_RC4
#define NO_PWDBASED
#define NO_OLD_TLS

#endif /* AM13E230X_USER_SETTINGS_H */
