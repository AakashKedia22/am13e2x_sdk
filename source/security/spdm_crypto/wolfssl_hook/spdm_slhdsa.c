/* spdm_slhdsa.c — libspdm cryptolib SLH-DSA backend over wolfSSL/wolfCrypt
 *
 * SLH-DSA (FIPS 205, ex-SPHINCS+). Twelve parameter sets: {SHA2, SHAKE} x
 * {128, 192, 256} x {s, f}.
 *
 * The public key is only 32/48/64 bytes, so its length identifies 128/192/256
 * but NOT the hash family or the s/f variant. get_public_key_from_der()
 * therefore reads the AlgorithmIdentifier OID, which is the only unambiguous
 * source for the parameter set. A key whose OID is outside the SLH-DSA arc is
 * rejected rather than guessed at.
 *
 * RAM note: SlhDsaKey embeds the key material and is sized for the largest
 * parameter set compiled in. POOL is 1 -- SPDM carries one SLH-DSA key at a
 * time, and the struct is large.
 */

#include "spdm_crypto_config.h"

#if defined(SPDM_CRYPTO_BACKEND_WOLFSSL)

#include <hal/base.h>
#include <hal/library/cryptlib.h>
#include <hal/library/cryptlib/cryptlib_slhdsa.h>
#include <wolfssl/wolfcrypt/wc_slhdsa.h>
#include "spdm_backend_internal.h"
#include "spdm_der.h"
#include <string.h>

#define POOL 1

typedef struct {
    SlhDsaKey key;
    int       param;
    bool      in_use;
    bool      have_pub;
    bool      have_priv;
} tiSlhSlot;

static tiSlhSlot mPool[POOL];

static bool tiNidToParam(size_t nid, int *param)
{
    switch (nid) {
    case LIBSPDM_CRYPTO_NID_SLH_DSA_SHA2_128S:  *param = SLHDSA_SHA2_128S;  return true;
    case LIBSPDM_CRYPTO_NID_SLH_DSA_SHA2_128F:  *param = SLHDSA_SHA2_128F;  return true;
    case LIBSPDM_CRYPTO_NID_SLH_DSA_SHA2_192S:  *param = SLHDSA_SHA2_192S;  return true;
    case LIBSPDM_CRYPTO_NID_SLH_DSA_SHA2_192F:  *param = SLHDSA_SHA2_192F;  return true;
    case LIBSPDM_CRYPTO_NID_SLH_DSA_SHA2_256S:  *param = SLHDSA_SHA2_256S;  return true;
    case LIBSPDM_CRYPTO_NID_SLH_DSA_SHA2_256F:  *param = SLHDSA_SHA2_256F;  return true;
    case LIBSPDM_CRYPTO_NID_SLH_DSA_SHAKE_128S: *param = SLHDSA_SHAKE128S;  return true;
    case LIBSPDM_CRYPTO_NID_SLH_DSA_SHAKE_128F: *param = SLHDSA_SHAKE128F;  return true;
    case LIBSPDM_CRYPTO_NID_SLH_DSA_SHAKE_192S: *param = SLHDSA_SHAKE192S;  return true;
    case LIBSPDM_CRYPTO_NID_SLH_DSA_SHAKE_192F: *param = SLHDSA_SHAKE192F;  return true;
    case LIBSPDM_CRYPTO_NID_SLH_DSA_SHAKE_256S: *param = SLHDSA_SHAKE256S;  return true;
    case LIBSPDM_CRYPTO_NID_SLH_DSA_SHAKE_256F: *param = SLHDSA_SHAKE256F;  return true;
    default: return false;
    }
}

/* The OID arc is 2.16.840.1.101.3.4.3.<20..31>; the final arc selects the
 * parameter set. Encoded: 60 86 48 01 65 03 04 03 xx. */
static bool tiOidToNid(const uint8_t *oid, size_t oid_len, size_t *nid)
{
    static const uint8_t prefix[8] = {0x60, 0x86, 0x48, 0x01,
                                      0x65, 0x03, 0x04, 0x03};
    if (oid_len != 9 || memcmp(oid, prefix, sizeof(prefix)) != 0) {
        return false;
    }
    switch (oid[8]) {
    case 0x14: *nid = LIBSPDM_CRYPTO_NID_SLH_DSA_SHA2_128S;  return true;
    case 0x15: *nid = LIBSPDM_CRYPTO_NID_SLH_DSA_SHA2_128F;  return true;
    case 0x16: *nid = LIBSPDM_CRYPTO_NID_SLH_DSA_SHA2_192S;  return true;
    case 0x17: *nid = LIBSPDM_CRYPTO_NID_SLH_DSA_SHA2_192F;  return true;
    case 0x18: *nid = LIBSPDM_CRYPTO_NID_SLH_DSA_SHA2_256S;  return true;
    case 0x19: *nid = LIBSPDM_CRYPTO_NID_SLH_DSA_SHA2_256F;  return true;
    case 0x1A: *nid = LIBSPDM_CRYPTO_NID_SLH_DSA_SHAKE_128S; return true;
    case 0x1B: *nid = LIBSPDM_CRYPTO_NID_SLH_DSA_SHAKE_128F; return true;
    case 0x1C: *nid = LIBSPDM_CRYPTO_NID_SLH_DSA_SHAKE_192S; return true;
    case 0x1D: *nid = LIBSPDM_CRYPTO_NID_SLH_DSA_SHAKE_192F; return true;
    case 0x1E: *nid = LIBSPDM_CRYPTO_NID_SLH_DSA_SHAKE_256S; return true;
    case 0x1F: *nid = LIBSPDM_CRYPTO_NID_SLH_DSA_SHAKE_256F; return true;
    default: return false;
    }
}

static tiSlhSlot *tiSlotOf(void *ctx)
{
    size_t i;
    if (ctx == NULL) {
        return NULL;
    }
    i = (size_t)(((tiSlhSlot *)ctx) - mPool);
    if (i >= POOL || !mPool[i].in_use) {
        return NULL;
    }
    return &mPool[i];
}

void *libspdm_slhdsa_new(size_t nid)
{
    size_t i;
    int param;

    if (!tiNidToParam(nid, &param)) {
        return NULL;
    }
    for (i = 0; i < POOL; i++) {
        if (!mPool[i].in_use) {
            memset(&mPool[i], 0, sizeof(tiSlhSlot));
            if (wc_SlhDsaKey_Init(&mPool[i].key, (enum SlhDsaParam)param,
                                  NULL, INVALID_DEVID) != 0) {
                return NULL;
            }
            mPool[i].param   = param;
            mPool[i].in_use  = true;
            return &mPool[i];
        }
    }
    return NULL;
}

void libspdm_slhdsa_free(void *dsa_context)
{
    tiSlhSlot *s = tiSlotOf(dsa_context);
    if (s == NULL) {
        return;
    }
    wc_SlhDsaKey_Free(&s->key);
    memset(s, 0, sizeof(*s));
}

bool libspdm_slhdsa_set_pubkey(void *dsa_context, const uint8_t *key_data,
                               size_t key_size)
{
    tiSlhSlot *s = tiSlotOf(dsa_context);
    if (s == NULL || key_data == NULL || key_size == 0) {
        return false;
    }
    if (wc_SlhDsaKey_ImportPublic(&s->key, key_data, (word32)key_size) != 0) {
        return false;
    }
    s->have_pub = true;
    return true;
}

bool libspdm_slhdsa_get_pubkey(void *dsa_context, uint8_t *key_data,
                               size_t *key_size)
{
    word32 out;
    int need;
    tiSlhSlot *s = tiSlotOf(dsa_context);

    if (s == NULL || key_size == NULL) {
        return false;
    }
    need = wc_SlhDsaKey_PublicSize(&s->key);
    if (need <= 0) {
        return false;
    }
    if (*key_size < (size_t)need) {
        *key_size = (size_t)need;
        return false;
    }
    if (key_data == NULL) {
        return false;
    }
    out = (word32)*key_size;
    if (wc_SlhDsaKey_ExportPublic(&s->key, key_data, &out) != 0) {
        return false;
    }
    *key_size = out;
    return true;
}

bool libspdm_slhdsa_set_privkey(void *dsa_context, const uint8_t *key_data,
                                size_t key_size)
{
    tiSlhSlot *s = tiSlotOf(dsa_context);
    if (s == NULL || key_data == NULL || key_size == 0) {
        return false;
    }
    if (wc_SlhDsaKey_ImportPrivate(&s->key, key_data, (word32)key_size) != 0) {
        return false;
    }
    s->have_priv = true;
    return true;
}

bool libspdm_slhdsa_get_public_key_from_der(const uint8_t *der_data,
                                            size_t der_size,
                                            void **dsa_context)
{
    const uint8_t *pt, *oid;
    size_t pt_len, oid_len, nid;
    void *ctx;

    if (der_data == NULL || dsa_context == NULL) {
        return false;
    }
    if (!spdm_der_spki_payload(der_data, der_size, &pt, &pt_len)) {
        return false;
    }
    if (!spdm_der_spki_algo_oid(der_data, der_size, &oid, &oid_len)) {
        return false;
    }
    /* Length alone is ambiguous for SLH-DSA: rely on the OID. */
    if (!tiOidToNid(oid, oid_len, &nid)) {
        return false;
    }
    ctx = libspdm_slhdsa_new(nid);
    if (ctx == NULL) {
        return false;
    }
    if (!libspdm_slhdsa_set_pubkey(ctx, pt, pt_len)) {
        libspdm_slhdsa_free(ctx);
        return false;
    }
    *dsa_context = ctx;
    return true;
}

static bool tiSign(void *dsa_context, const uint8_t *context,
                   size_t context_size, const uint8_t *message,
                   size_t message_size, uint8_t *signature, size_t *sig_size)
{
    tiSlhSlot *s = tiSlotOf(dsa_context);
    WC_RNG *rng;
    word32 out;
    int need;

    if (s == NULL || message == NULL || sig_size == NULL || signature == NULL ||
        !s->have_priv) {
        return false;
    }
    if (context_size > 255) {
        return false;      /* wolfSSL takes the context length as a byte */
    }
    need = wc_SlhDsaKey_SigSize(&s->key);
    if (need <= 0) {
        return false;
    }
    if (*sig_size < (size_t)need) {
        *sig_size = (size_t)need;
        return false;
    }
    rng = spdm_wolfssl_rng();
    if (rng == NULL) {
        return false;
    }
    out = (word32)*sig_size;
    if (wc_SlhDsaKey_Sign(&s->key, context, (byte)context_size,
                          message, (word32)message_size,
                          signature, &out, rng) != 0) {
        return false;
    }
    *sig_size = out;
    return true;
}

bool libspdm_slhdsa_sign(void *dsa_context, const uint8_t *context,
                         size_t context_size, const uint8_t *message,
                         size_t message_size, uint8_t *signature,
                         size_t *sig_size)
{
    return tiSign(dsa_context, context, context_size, message, message_size,
                  signature, sig_size);
}

#if LIBSPDM_FIPS_MODE
bool libspdm_slhdsa_sign_ex(void *dsa_context, const uint8_t *context,
                            size_t context_size, const uint8_t *message,
                            size_t message_size, uint8_t *signature,
                            size_t *sig_size, bool deterministic)
{
    /* wolfSSL exposes a separate deterministic entry point; the contract here
     * is one call, so route determinism explicitly when asked for. */
    tiSlhSlot *s = tiSlotOf(dsa_context);
    WC_RNG *rng;
    word32 out;
    int need;

    if (!deterministic) {
        return tiSign(dsa_context, context, context_size, message,
                      message_size, signature, sig_size);
    }
    if (s == NULL || message == NULL || sig_size == NULL || signature == NULL ||
        !s->have_priv || context_size > 255) {
        return false;
    }
    need = wc_SlhDsaKey_SigSize(&s->key);
    if (need <= 0 || *sig_size < (size_t)need) {
        if (need > 0) {
            *sig_size = (size_t)need;
        }
        return false;
    }
    out = (word32)*sig_size;
    if (wc_SlhDsaKey_SignDeterministic(&s->key, context, (byte)context_size,
                                       message, (word32)message_size,
                                       signature, &out) != 0) {
        return false;
    }
    *sig_size = out;
    return true;
}
#endif

bool libspdm_slhdsa_verify(void *dsa_context, const uint8_t *context,
                           size_t context_size, const uint8_t *message,
                           size_t message_size, const uint8_t *signature,
                           size_t sig_size)
{
    tiSlhSlot *s = tiSlotOf(dsa_context);

    if (s == NULL || message == NULL || signature == NULL || !s->have_pub) {
        return false;
    }
    if (context_size > 255) {
        return false;
    }
    return wc_SlhDsaKey_Verify(&s->key, context, (byte)context_size,
                               message, (word32)message_size,
                               signature, (word32)sig_size) == 0;
}

#endif /* SPDM_CRYPTO_BACKEND_WOLFSSL */
