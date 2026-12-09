/* spdm_mac.c — libspdm cryptolib HMAC backend over TF-PSA-Crypto 1.3.0
 *
 * PSA has no "HMAC context" primitive: an operation is bound to an imported
 * key object. libspdm's contract, though, is set_key() then update()/final()
 * on a context pointer, so the key has to be held between calls.
 *
 * Design: each pool slot owns a PSA key id. set_key() imports the key, and the
 * slot's key is destroyed on free() or when set_key() is called again. PSA
 * keeps key material inside its own store, so the raw key never sits in our
 * pool struct.
 *
 * psa_mac_compute() is the one-shot path; it imports, computes, destroys in a
 * single call and touches no pool state.
 */

#include "spdm_crypto_config.h"

#if defined(SPDM_CRYPTO_BACKEND_TFPSA)

#include <hal/base.h>
#include <hal/library/cryptlib/cryptlib_mac.h>
/* cryptlib_mac.h does not pull in the digest-size macros; the HMAC wrappers
 * need them for the output length. */
#include <hal/library/cryptlib/cryptlib_hash.h>
#include <psa/crypto.h>
#include <string.h>

#define POOL 8

typedef struct {
    psa_mac_operation_t op;
    mbedtls_svc_key_id_t key;
    psa_algorithm_t      alg;       /* remembered so update() can start the op */
    bool key_valid;
    bool op_active;
} tiMacSlot;

static tiMacSlot mPool[POOL];
static bool      mUsed[POOL];
static bool      mPsaReady;

static void tiPsaEnsureInit(void)
{
    if (!mPsaReady) {
        (void)psa_crypto_init();
        mPsaReady = true;
    }
}

static void tiSlotReset(tiMacSlot *s)
{
    if (s->op_active) {
        (void)psa_mac_abort(&s->op);
        s->op_active = false;
    }
    if (s->key_valid) {
        (void)psa_destroy_key(s->key);
        s->key_valid = false;
    }
    memset(s, 0, sizeof(*s));
}

static tiMacSlot *tiMacNew(void)
{
    size_t i;
    for (i = 0; i < POOL; i++) {
        if (!mUsed[i]) {
            mUsed[i] = true;
            memset(&mPool[i], 0, sizeof(tiMacSlot));
            return &mPool[i];
        }
    }
    return NULL;
}

static void tiMacFree(void *ctx)
{
    size_t i;
    if (ctx == NULL) {
        return;
    }
    i = (size_t)(((tiMacSlot *)ctx) - mPool);
    if (i < POOL) {
        tiSlotReset(&mPool[i]);
        mUsed[i] = false;
    }
}

/* Import the raw key as an HMAC key usable for signing with hashAlg. */
static bool tiMacSetKey(void *ctx, psa_algorithm_t macAlg,
                        const uint8_t *key, size_t keySize)
{
    tiMacSlot *s = (tiMacSlot *)ctx;
    psa_key_attributes_t attr;
    psa_status_t st;

    if (s == NULL || key == NULL || keySize == 0) {
        return false;
    }
    tiPsaEnsureInit();
    tiSlotReset(s);

    attr = psa_key_attributes_init();
    psa_set_key_type(&attr, PSA_KEY_TYPE_HMAC);
    psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_SIGN_MESSAGE);
    psa_set_key_algorithm(&attr, macAlg);

    st = psa_import_key(&attr, key, keySize, &s->key);
    psa_reset_key_attributes(&attr);
    if (st != PSA_SUCCESS) {
        return false;
    }
    s->alg = macAlg;
    s->key_valid = true;
    return true;
}

static bool tiMacUpdate(void *ctx, const void *data, size_t size)
{
    tiMacSlot *s = (tiMacSlot *)ctx;
    if (s == NULL || !s->key_valid) {
        return false;
    }
    if (size == 0) {
        return true;
    }
    if (!s->op_active) {
        /* libspdm calls set_key(), then update() directly: there is no
         * explicit "start" step in its contract, so start the operation
         * here on first update. */
        if (psa_mac_sign_setup(&s->op, s->key, s->alg) != PSA_SUCCESS) {
            return false;
        }
        s->op_active = true;
    }
    return psa_mac_update(&s->op, (const uint8_t *)data, size) == PSA_SUCCESS;
}

static bool tiMacFinal(void *ctx, uint8_t *out, size_t outLen)
{
    tiMacSlot *s = (tiMacSlot *)ctx;
    size_t produced = 0;
    if (s == NULL || out == NULL) {
        return false;
    }
    if (!s->key_valid || !s->op_active) {
        return false;
    }
    psa_status_t st = psa_mac_sign_finish(&s->op, out, outLen, &produced);
    s->op_active = false;
    return st == PSA_SUCCESS && produced == outLen;
}

static bool tiMacOneShot(const void *data, size_t size, psa_algorithm_t macAlg,
                         const uint8_t *key, size_t keySize,
                         uint8_t *out, size_t outLen)
{
    psa_key_attributes_t attr;
    mbedtls_svc_key_id_t kid;
    psa_status_t st;
    size_t produced = 0;
    bool ok;

    if (out == NULL || key == NULL || keySize == 0) {
        return false;
    }
    tiPsaEnsureInit();

    attr = psa_key_attributes_init();
    psa_set_key_type(&attr, PSA_KEY_TYPE_HMAC);
    psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_SIGN_MESSAGE);
    psa_set_key_algorithm(&attr, macAlg);

    st = psa_import_key(&attr, key, keySize, &kid);
    psa_reset_key_attributes(&attr);
    if (st != PSA_SUCCESS) {
        return false;
    }

    st = psa_mac_compute(kid, macAlg, (const uint8_t *)data, size,
                         out, outLen, &produced);
    (void)psa_destroy_key(kid);

    ok = (st == PSA_SUCCESS && produced == outLen);
    return ok;
}

#define DEFINE_PSA_HMAC(NAME, ALG, LEN)                                      \
void *libspdm_##NAME##_new(void) { return tiMacNew(); }                      \
void libspdm_##NAME##_free(void *c) { tiMacFree(c); }                        \
bool libspdm_##NAME##_set_key(void *c, const uint8_t *k, size_t n)           \
{ return tiMacSetKey(c, ALG, k, n); }                                        \
bool libspdm_##NAME##_duplicate(const void *s, void *d)                      \
{                                                                            \
    (void)s; (void)d;                                                        \
    return false;   /* PSA operations are not clonable */                    \
}                                                                            \
bool libspdm_##NAME##_update(void *c, const void *d, size_t n)               \
{ return tiMacUpdate(c, d, n); }                                             \
bool libspdm_##NAME##_final(void *c, uint8_t *o)                             \
{ return tiMacFinal(c, o, LEN); }                                            \
bool libspdm_##NAME##_all(const void *d, size_t n, const uint8_t *k,         \
                          size_t kn, uint8_t *o)                             \
{ return tiMacOneShot(d, n, ALG, k, kn, o, LEN); }

#if LIBSPDM_SHA256_SUPPORT
DEFINE_PSA_HMAC(hmac_sha256, PSA_ALG_HMAC(PSA_ALG_SHA_256),
                LIBSPDM_SHA256_DIGEST_SIZE)
#endif
#if LIBSPDM_SHA384_SUPPORT
DEFINE_PSA_HMAC(hmac_sha384, PSA_ALG_HMAC(PSA_ALG_SHA_384),
                LIBSPDM_SHA384_DIGEST_SIZE)
#endif
#if LIBSPDM_SHA512_SUPPORT
DEFINE_PSA_HMAC(hmac_sha512, PSA_ALG_HMAC(PSA_ALG_SHA_512),
                LIBSPDM_SHA512_DIGEST_SIZE)
#endif
#if LIBSPDM_SHA3_256_SUPPORT
DEFINE_PSA_HMAC(hmac_sha3_256, PSA_ALG_HMAC(PSA_ALG_SHA3_256),
                LIBSPDM_SHA3_256_DIGEST_SIZE)
#endif
#if LIBSPDM_SHA3_384_SUPPORT
DEFINE_PSA_HMAC(hmac_sha3_384, PSA_ALG_HMAC(PSA_ALG_SHA3_384),
                LIBSPDM_SHA3_384_DIGEST_SIZE)
#endif
#if LIBSPDM_SHA3_512_SUPPORT
DEFINE_PSA_HMAC(hmac_sha3_512, PSA_ALG_HMAC(PSA_ALG_SHA3_512),
                LIBSPDM_SHA3_512_DIGEST_SIZE)
#endif

#endif /* SPDM_CRYPTO_BACKEND_TFPSA */
