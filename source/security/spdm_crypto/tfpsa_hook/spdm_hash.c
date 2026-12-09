/* spdm_hash.c — libspdm cryptolib hash backend over TF-PSA-Crypto 1.3.0
 *
 * Mirrors wolfssl_hook/spdm_hash.c symbol for symbol, so libspdm links against
 * either backend unchanged.
 *
 * The PSA layer handles its own context allocation, but libspdm's contract is
 * void* from *_new() with no heap, so operations come from a fixed pool here.
 *
 * Note: psa_hash_* does not require psa_crypto_init() in TF-PSA-Crypto 1.3.0,
 * but psa_crypto_init() is cheap and idempotent, so we call it once lazily to
 * avoid surprising a caller that later uses a different primitive.
 */

#include "spdm_crypto_config.h"

#if defined(SPDM_CRYPTO_BACKEND_TFPSA)

#include <hal/base.h>
#include <hal/library/cryptlib/cryptlib_hash.h>
#include <psa/crypto.h>
#include <string.h>

#define POOL_SIZE 8

static psa_hash_operation_t mPool[POOL_SIZE];
static uint8_t              mUsed[POOL_SIZE];
static bool                 mPsaReady;

static void tiPsaEnsureInit(void)
{
    if (!mPsaReady) {
        (void)psa_crypto_init();
        mPsaReady = true;
    }
}

static void *tiPsaNew(void)
{
    size_t i;
    for (i = 0; i < POOL_SIZE; i++) {
        if (mUsed[i] == 0) {
            mUsed[i] = 1;
            memset(&mPool[i], 0, sizeof(psa_hash_operation_t));
            return &mPool[i];
        }
    }
    return NULL;
}

static void tiPsaFree(void *ctx)
{
    size_t i;
    if (ctx == NULL) {
        return;
    }
    i = (size_t)(((psa_hash_operation_t *)ctx) - mPool);
    if (i < POOL_SIZE) {
        (void)psa_hash_abort(&mPool[i]);
        memset(&mPool[i], 0, sizeof(psa_hash_operation_t));
        mUsed[i] = 0;
    }
}

static bool tiPsaUpdate(void *ctx, const void *data, size_t sz)
{
    if (ctx == NULL) {
        return false;
    }
    if (sz == 0) {
        return true;
    }
    return psa_hash_update((psa_hash_operation_t *)ctx, (const uint8_t *)data,
                           sz) == PSA_SUCCESS;
}

static bool tiPsaFinal(void *ctx, uint8_t *out, size_t outLen)
{
    size_t produced = 0;
    if (ctx == NULL || out == NULL) {
        return false;
    }
    return psa_hash_finish((psa_hash_operation_t *)ctx, out, outLen,
                           &produced) == PSA_SUCCESS && produced == outLen;
}

#define DEFINE_LIBSPDM_PSA_HASH(NAME, ALG, LEN)                              \
void *libspdm_##NAME##_new(void) { return tiPsaNew(); }                      \
void libspdm_##NAME##_free(void *c) { tiPsaFree(c); }                        \
bool libspdm_##NAME##_init(void *c)                                          \
{                                                                            \
    if (c == NULL) { return false; }                                         \
    tiPsaEnsureInit();                                                       \
    return psa_hash_setup((psa_hash_operation_t *)c, ALG) == PSA_SUCCESS;    \
}                                                                            \
bool libspdm_##NAME##_duplicate(const void *s, void *d)                      \
{                                                                            \
    if (s == NULL || d == NULL) { return false; }                            \
    return psa_hash_clone((const psa_hash_operation_t *)s,                   \
                          (psa_hash_operation_t *)d) == PSA_SUCCESS;         \
}                                                                            \
bool libspdm_##NAME##_update(void *c, const void *d, size_t n)               \
{ return tiPsaUpdate(c, d, n); }                                             \
bool libspdm_##NAME##_final(void *c, uint8_t *o)                             \
{ return tiPsaFinal(c, o, LEN); }                                            \
bool libspdm_##NAME##_hash_all(const void *d, size_t n, uint8_t *o)          \
{                                                                            \
    size_t produced = 0;                                                     \
    if (o == NULL) { return false; }                                         \
    tiPsaEnsureInit();                                                       \
    return psa_hash_compute(ALG, (const uint8_t *)d, n, o, LEN,              \
                            &produced) == PSA_SUCCESS && produced == LEN;    \
}

#if LIBSPDM_SHA256_SUPPORT
DEFINE_LIBSPDM_PSA_HASH(sha256, PSA_ALG_SHA_256, LIBSPDM_SHA256_DIGEST_SIZE)
#endif

#if LIBSPDM_SHA384_SUPPORT
DEFINE_LIBSPDM_PSA_HASH(sha384, PSA_ALG_SHA_384, LIBSPDM_SHA384_DIGEST_SIZE)
#endif

#if LIBSPDM_SHA512_SUPPORT
DEFINE_LIBSPDM_PSA_HASH(sha512, PSA_ALG_SHA_512, LIBSPDM_SHA512_DIGEST_SIZE)
#endif

#if LIBSPDM_SHA3_256_SUPPORT
DEFINE_LIBSPDM_PSA_HASH(sha3_256, PSA_ALG_SHA3_256, LIBSPDM_SHA3_256_DIGEST_SIZE)
#endif

#if LIBSPDM_SHA3_384_SUPPORT
DEFINE_LIBSPDM_PSA_HASH(sha3_384, PSA_ALG_SHA3_384, LIBSPDM_SHA3_384_DIGEST_SIZE)
#endif

#if LIBSPDM_SHA3_512_SUPPORT
DEFINE_LIBSPDM_PSA_HASH(sha3_512, PSA_ALG_SHA3_512, LIBSPDM_SHA3_512_DIGEST_SIZE)
#endif

#endif /* SPDM_CRYPTO_BACKEND_TFPSA */
