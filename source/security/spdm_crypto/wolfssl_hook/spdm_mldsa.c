/* spdm_mldsa.c — libspdm cryptolib ML-DSA backend over wolfSSL/wolfCrypt
 *
 * ML-DSA (FIPS 204). libspdm passes a signing context byte string, which maps
 * directly onto wolfSSL's SignCtx/VerifyCtx entry points, so no
 * domain-separation glue is needed here.
 *
 * The parameter set is bound once in libspdm_mldsa_new() from the NID and then
 * carried by the wolfSSL key struct, so one implementation serves 44/65/87.
 *
 * RAM note: the pool holds two live wc_MlDsaKey structs. wolfSSL embeds the
 * key material in the struct unless WOLFSSL_MLDSA_DYNAMIC_KEYS is set, and
 * the struct is sized for the largest level compiled in. That is a real cost
 * on a 128 KB part; see the size report.
 */

#include "spdm_crypto_config.h"

#if defined(SPDM_CRYPTO_BACKEND_WOLFSSL)

#include <hal/base.h>
#include <hal/library/cryptlib.h>
#include <hal/library/cryptlib/cryptlib_mldsa.h>
#include <wolfssl/wolfcrypt/wc_mldsa.h>
#include "spdm_backend_internal.h"
#include "spdm_der.h"
#include <string.h>

#define POOL 2

typedef struct {
    wc_MlDsaKey key;
    byte        level;
    bool        in_use;
    bool        have_pub;
    bool        have_priv;
} tiMlDsaSlot;

static tiMlDsaSlot mPool[POOL];

static bool tiNidToLevel(size_t nid, byte *level)
{
    switch (nid) {
    case LIBSPDM_CRYPTO_NID_ML_DSA_44: *level = 2; return true;
    case LIBSPDM_CRYPTO_NID_ML_DSA_65: *level = 3; return true;
    case LIBSPDM_CRYPTO_NID_ML_DSA_87: *level = 5; return true;
    default: return false;
    }
}

static tiMlDsaSlot *tiSlotOf(void *ctx)
{
    size_t i;
    if (ctx == NULL) {
        return NULL;
    }
    i = (size_t)(((tiMlDsaSlot *)ctx) - mPool);
    if (i >= POOL || !mPool[i].in_use) {
        return NULL;
    }
    return &mPool[i];
}

void *libspdm_mldsa_new(size_t nid)
{
    size_t i;
    byte level;

    if (!tiNidToLevel(nid, &level)) {
        return NULL;
    }
    for (i = 0; i < POOL; i++) {
        if (!mPool[i].in_use) {
            memset(&mPool[i], 0, sizeof(tiMlDsaSlot));
            if (wc_MlDsaKey_Init(&mPool[i].key, NULL, INVALID_DEVID) != 0) {
                return NULL;
            }
            if (wc_MlDsaKey_SetParams(&mPool[i].key, level) != 0) {
                wc_MlDsaKey_Free(&mPool[i].key);
                return NULL;
            }
            mPool[i].level    = level;
            mPool[i].in_use   = true;
            return &mPool[i];
        }
    }
    return NULL;
}

void libspdm_mldsa_free(void *dsa_context)
{
    tiMlDsaSlot *s = tiSlotOf(dsa_context);
    if (s == NULL) {
        return;
    }
    wc_MlDsaKey_Free(&s->key);
    memset(s, 0, sizeof(*s));   /* wipes any private key material */
}

bool libspdm_mldsa_set_pubkey(void *dsa_context, const uint8_t *key_data,
                              size_t key_size)
{
    tiMlDsaSlot *s = tiSlotOf(dsa_context);
    if (s == NULL || key_data == NULL || key_size == 0) {
        return false;
    }
    if (wc_MlDsaKey_ImportPubRaw(&s->key, key_data, (word32)key_size) != 0) {
        return false;
    }
    s->have_pub = true;
    return true;
}

bool libspdm_mldsa_get_pubkey(void *dsa_context, uint8_t *key_data,
                              size_t *key_size)
{
    word32 out;
    int need;
    tiMlDsaSlot *s = tiSlotOf(dsa_context);

    if (s == NULL || key_size == NULL) {
        return false;
    }
    need = wc_MlDsaKey_PubSize(&s->key);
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
    if (wc_MlDsaKey_ExportPubRaw(&s->key, key_data, &out) != 0) {
        return false;
    }
    *key_size = out;
    return true;
}

bool libspdm_mldsa_set_privkey(void *dsa_context, const uint8_t *key_data,
                               size_t key_size)
{
    tiMlDsaSlot *s = tiSlotOf(dsa_context);
    if (s == NULL || key_data == NULL || key_size == 0) {
        return false;
    }
    if (wc_MlDsaKey_ImportPrivRaw(&s->key, key_data, (word32)key_size) != 0) {
        return false;
    }
    s->have_priv = true;
    return true;
}

bool libspdm_mldsa_get_public_key_from_der(const uint8_t *der_data,
                                           size_t der_size, void **dsa_context)
{
    const uint8_t *pt;
    size_t pt_len;
    byte level;
    void *ctx;
    tiMlDsaSlot *s;

    if (der_data == NULL || dsa_context == NULL) {
        return false;
    }
    /* The BIT STRING payload is the raw FIPS 204 public key; its length
     * identifies the parameter set (1312 / 1952 / 2592 bytes). */
    if (!spdm_der_spki_payload(der_data, der_size, &pt, &pt_len)) {
        return false;
    }
    switch (pt_len) {
    case 1312: level = 2; break;
    case 1952: level = 3; break;
    case 2592: level = 5; break;
    default: return false;
    }
    ctx = libspdm_mldsa_new(
        level == 2 ? LIBSPDM_CRYPTO_NID_ML_DSA_44 :
        level == 3 ? LIBSPDM_CRYPTO_NID_ML_DSA_65 :
                     LIBSPDM_CRYPTO_NID_ML_DSA_87);
    if (ctx == NULL) {
        return false;
    }
    s = tiSlotOf(ctx);
    if (!libspdm_mldsa_set_pubkey(ctx, pt, pt_len)) {
        (void)s;
        libspdm_mldsa_free(ctx);
        return false;
    }
    *dsa_context = ctx;
    return true;
}

static bool tiSign(void *dsa_context, const uint8_t *context,
                   size_t context_size, const uint8_t *message,
                   size_t message_size, uint8_t *signature, size_t *sig_size)
{
    tiMlDsaSlot *s = tiSlotOf(dsa_context);
    WC_RNG *rng;
    word32 out;
    int need = 0;

    if (s == NULL || message == NULL || sig_size == NULL || signature == NULL ||
        !s->have_priv) {
        return false;
    }
    /* wolfSSL takes the context length as a byte. */
    if (context_size > 255) {
        return false;
    }
    /* Reject undersized buffers before signing rather than after: the
     * caller learns the requirement from sig_size either way. */
    if (wc_MlDsaKey_GetSigLen(&s->key, &need) != 0 || need <= 0) {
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
    if (wc_MlDsaKey_SignCtx(&s->key, context, (byte)context_size,
                            signature, &out, message, (word32)message_size,
                            rng) != 0) {
        return false;
    }
    *sig_size = out;
    return true;
}

bool libspdm_mldsa_sign(void *dsa_context, const uint8_t *context,
                        size_t context_size, const uint8_t *message,
                        size_t message_size, uint8_t *signature,
                        size_t *sig_size)
{
    return tiSign(dsa_context, context, context_size, message, message_size,
                  signature, sig_size);
}

#if LIBSPDM_FIPS_MODE
bool libspdm_mldsa_sign_ex(void *dsa_context, const uint8_t *context,
                           size_t context_size, const uint8_t *message,
                           size_t message_size, uint8_t *signature,
                           size_t *sig_size, bool deterministic)
{
    /* wolfSSL's default ML-DSA signing is already deterministic (FIPS 204
     * hedged variants are separate entry points), so both paths map here. */
    (void)deterministic;
    return tiSign(dsa_context, context, context_size, message, message_size,
                  signature, sig_size);
}
#endif

bool libspdm_mldsa_verify(void *dsa_context, const uint8_t *context,
                          size_t context_size, const uint8_t *message,
                          size_t message_size, const uint8_t *signature,
                          size_t sig_size)
{
    tiMlDsaSlot *s = tiSlotOf(dsa_context);
    int res = 0;

    if (s == NULL || message == NULL || signature == NULL || !s->have_pub) {
        return false;
    }
    if (context_size > 255) {
        return false;
    }
    if (wc_MlDsaKey_VerifyCtx(&s->key, signature, (word32)sig_size,
                              context, (byte)context_size,
                              message, (word32)message_size, &res) != 0) {
        return false;
    }
    return res == 1;
}

#endif /* SPDM_CRYPTO_BACKEND_WOLFSSL */
