/* spdm_rsa.c — libspdm cryptolib RSA backend over TF-PSA-Crypto 1.3.0
 *
 * libspdm supplies RSA components one big-number at a time; PSA wants a
 * single DER RSAPrivateKey. The slot buffers components and encodes DER
 * lazily on first sign (see spdm_rsa_der.h).
 *
 * Verify only needs n and e, so it encodes the public key as
 * RSAPublicKey SEQUENCE{n,e} and imports that.
 */

#include "spdm_crypto_config.h"

#if defined(SPDM_CRYPTO_BACKEND_TFPSA)

#include <hal/base.h>
#include <hal/library/cryptlib.h>
#include <hal/library/cryptlib/cryptlib_rsa.h>
#include <psa/crypto.h>
#include "spdm_der.h"
#include "spdm_rsa_der.h"
#include <string.h>

#define POOL   2
#define MAX_BN 512

typedef struct {
    uint8_t n[MAX_BN];  size_t n_len;
    uint8_t e[MAX_BN];  size_t e_len;
    uint8_t d[MAX_BN];  size_t d_len;
    uint8_t p[MAX_BN];  size_t p_len;
    uint8_t q[MAX_BN];  size_t q_len;
    uint8_t dp[MAX_BN]; size_t dp_len;
    uint8_t dq[MAX_BN]; size_t dq_len;
    uint8_t qi[MAX_BN]; size_t qi_len;
    bool    in_use;
} tiRsaSlot;

static tiRsaSlot mPool[POOL];
static bool      mPsaReady;

static void tiPsaInit(void)
{
    if (!mPsaReady) {
        (void)psa_crypto_init();
        mPsaReady = true;
    }
}

static tiRsaSlot *tiRsaSlotOf(void *ctx)
{
    size_t i;
    if (ctx == NULL) {
        return NULL;
    }
    i = (size_t)(((tiRsaSlot *)ctx) - mPool);
    if (i >= POOL || !mPool[i].in_use) {
        return NULL;
    }
    return &mPool[i];
}

void *libspdm_rsa_new(void)
{
    size_t i;
    for (i = 0; i < POOL; i++) {
        if (!mPool[i].in_use) {
            memset(&mPool[i], 0, sizeof(tiRsaSlot));
            mPool[i].in_use = true;
            return &mPool[i];
        }
    }
    return NULL;
}

void libspdm_rsa_free(void *rsa_context)
{
    tiRsaSlot *s = tiRsaSlotOf(rsa_context);
    if (s != NULL) {
        memset(s, 0, sizeof(*s));
    }
}

static bool tiStore(uint8_t *dst, size_t *dst_len, const uint8_t *src, size_t n)
{
    if (src == NULL || n == 0 || n > MAX_BN) {
        return false;
    }
    memcpy(dst, src, n);
    *dst_len = n;
    return true;
}

bool libspdm_rsa_set_key(void *rsa_context, const libspdm_rsa_key_tag_t key_tag,
                         const uint8_t *big_number, size_t bn_size)
{
    tiRsaSlot *s = tiRsaSlotOf(rsa_context);
    if (s == NULL || big_number == NULL) {
        return false;
    }
    switch (key_tag) {
    case LIBSPDM_RSA_KEY_N:  return tiStore(s->n,  &s->n_len,  big_number, bn_size);
    case LIBSPDM_RSA_KEY_E:  return tiStore(s->e,  &s->e_len,  big_number, bn_size);
    case LIBSPDM_RSA_KEY_D:  return tiStore(s->d,  &s->d_len,  big_number, bn_size);
    case LIBSPDM_RSA_KEY_P:  return tiStore(s->p,  &s->p_len,  big_number, bn_size);
    case LIBSPDM_RSA_KEY_Q:  return tiStore(s->q,  &s->q_len,  big_number, bn_size);
    case LIBSPDM_RSA_KEY_DP: return tiStore(s->dp, &s->dp_len, big_number, bn_size);
    case LIBSPDM_RSA_KEY_DQ: return tiStore(s->dq, &s->dq_len, big_number, bn_size);
    case LIBSPDM_RSA_KEY_Q_INV: return tiStore(s->qi, &s->qi_len, big_number, bn_size);
    default: return false;
    }
}

/* Encode RSAPublicKey SEQUENCE{n,e} into buf. Returns length or 0. */
static size_t tiEncodePub(const tiRsaSlot *s, uint8_t *buf, size_t cap)
{
    size_t nb = spdm_der_int_body(s->n, s->n_len, NULL, 0);
    size_t eb = spdm_der_int_body(s->e, s->e_len, NULL, 0);
    size_t body, total, off = 0, w;

    if (nb == 0 || eb == 0) {
        return 0;
    }
    body = spdm_der_int_tlv(nb) + spdm_der_int_tlv(eb);
    total = 1 + spdm_der_len_bytes(body) + body;
    if (total > cap) {
        return 0;
    }
    buf[off++] = 0x30;
    off += spdm_der_put_len(buf + off, body);

    buf[off++] = 0x02;
    off += spdm_der_put_len(buf + off, nb);
    w = spdm_der_int_body(s->n, s->n_len, buf + off, cap - off);
    if (w != nb) { return 0; }
    off += w;

    buf[off++] = 0x02;
    off += spdm_der_put_len(buf + off, eb);
    w = spdm_der_int_body(s->e, s->e_len, buf + off, cap - off);
    if (w != eb) { return 0; }
    off += w;

    return off;
}

/* Encode RSAPrivateKey SEQUENCE{0,n,e,d,p,q,dp,dq,qi}. */
static size_t tiEncodePriv(const tiRsaSlot *s, uint8_t *buf, size_t cap)
{
    const uint8_t *parts[8];
    size_t         lens[8];
    size_t         body = 0, total, off = 0, w, i;

    parts[0] = s->n; lens[0] = s->n_len;
    parts[1] = s->e; lens[1] = s->e_len;
    parts[2] = s->d; lens[2] = s->d_len;
    parts[3] = s->p; lens[3] = s->p_len;
    parts[4] = s->q; lens[4] = s->q_len;
    parts[5] = s->dp; lens[5] = s->dp_len;
    parts[6] = s->dq; lens[6] = s->dq_len;
    parts[7] = s->qi; lens[7] = s->qi_len;
    for (i = 0; i < 8; i++) {
        size_t b;
        if (lens[i] == 0) {
            return 0;
        }
        b = spdm_der_int_body(parts[i], lens[i], NULL, 0);
        if (b == 0) {
            return 0;
        }
        body += spdm_der_int_tlv(b);
    }
    /* version INTEGER 0 */
    body += spdm_der_int_tlv(1);

    total = 1 + spdm_der_len_bytes(body) + body;
    if (total > cap) {
        return 0;
    }
    buf[off++] = 0x30;
    off += spdm_der_put_len(buf + off, body);

    buf[off++] = 0x02; buf[off++] = 0x01; buf[off++] = 0x00;   /* version 0 */

    for (i = 0; i < 8; i++) {
        size_t b = spdm_der_int_body(parts[i], lens[i], NULL, 0);
        buf[off++] = 0x02;
        off += spdm_der_put_len(buf + off, b);
        w = spdm_der_int_body(parts[i], lens[i], buf + off, cap - off);
        if (w != b) {
            return 0;
        }
        off += w;
    }
    return off;
}

bool libspdm_rsa_get_public_key_from_der(const uint8_t *der_data, size_t der_size,
                                         void **rsa_context)
{
    const uint8_t *pt, *n_ptr, *e_ptr;
    size_t pt_len, n_len, e_len;
    void *ctx;
    tiRsaSlot *s;

    if (der_data == NULL || rsa_context == NULL) {
        return false;
    }
    if (!spdm_der_spki_payload(der_data, der_size, &pt, &pt_len)) {
        return false;
    }
    if (!spdm_der_rsa_pub(pt, pt_len, &n_ptr, &n_len, &e_ptr, &e_len)) {
        return false;
    }
    ctx = libspdm_rsa_new();
    if (ctx == NULL) {
        return false;
    }
    s = tiRsaSlotOf(ctx);
    if (!tiStore(s->n, &s->n_len, n_ptr, n_len) ||
        !tiStore(s->e, &s->e_len, e_ptr, e_len)) {
        libspdm_rsa_free(ctx);
        return false;
    }
    *rsa_context = ctx;
    return true;
}

static psa_algorithm_t tiRsaAlg(size_t hash_nid, bool pss)
{
    if (pss) {
        switch (hash_nid) {
        case LIBSPDM_CRYPTO_NID_SHA256: return PSA_ALG_RSA_PSS(PSA_ALG_SHA_256);
        case LIBSPDM_CRYPTO_NID_SHA384: return PSA_ALG_RSA_PSS(PSA_ALG_SHA_384);
        case LIBSPDM_CRYPTO_NID_SHA512: return PSA_ALG_RSA_PSS(PSA_ALG_SHA_512);
        default: return PSA_ALG_NONE;
        }
    }
    switch (hash_nid) {
    case LIBSPDM_CRYPTO_NID_SHA256: return PSA_ALG_RSA_PKCS1V15_SIGN(PSA_ALG_SHA_256);
    case LIBSPDM_CRYPTO_NID_SHA384: return PSA_ALG_RSA_PKCS1V15_SIGN(PSA_ALG_SHA_384);
    case LIBSPDM_CRYPTO_NID_SHA512: return PSA_ALG_RSA_PKCS1V15_SIGN(PSA_ALG_SHA_512);
    default: return PSA_ALG_NONE;
    }
}

#if LIBSPDM_RSA_SSA_SUPPORT
bool libspdm_rsa_pkcs1_sign_with_nid(void *rsa_context, size_t hash_nid,
                                     const uint8_t *message_hash,
                                     size_t hash_size, uint8_t *signature,
                                     size_t *sig_size)
{
    uint8_t der[MAX_BN * 3];
    size_t  der_len, out = 0;
    psa_algorithm_t alg = tiRsaAlg(hash_nid, false);
    psa_key_attributes_t attr;
    mbedtls_svc_key_id_t kid;
    psa_status_t st;
    tiRsaSlot *s = tiRsaSlotOf(rsa_context);

    if (s == NULL || message_hash == NULL || sig_size == NULL ||
        signature == NULL || alg == PSA_ALG_NONE) {
        return false;
    }
    der_len = tiEncodePriv(s, der, sizeof(der));
    if (der_len == 0) {
        return false;
    }
    tiPsaInit();

    attr = psa_key_attributes_init();
    psa_set_key_type(&attr, PSA_KEY_TYPE_RSA_KEY_PAIR);
    psa_set_key_bits(&attr, (s->n_len > 0 ? s->n_len * 8 : 2048));
    psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_SIGN_HASH);
    psa_set_key_algorithm(&attr, alg);

    st = psa_import_key(&attr, der, der_len, &kid);
    psa_reset_key_attributes(&attr);
    if (st != PSA_SUCCESS) {
        return false;
    }
    st = psa_sign_hash(kid, alg, message_hash, hash_size,
                       signature, *sig_size, &out);
    (void)psa_destroy_key(kid);

    if (st != PSA_SUCCESS) {
        return false;
    }
    *sig_size = out;
    return true;
}

bool libspdm_rsa_pkcs1_verify_with_nid(void *rsa_context, size_t hash_nid,
                                       const uint8_t *message_hash,
                                       size_t hash_size, const uint8_t *signature,
                                       size_t sig_size)
{
    uint8_t der[MAX_BN * 3];
    size_t  der_len;
    psa_algorithm_t alg = tiRsaAlg(hash_nid, false);
    psa_key_attributes_t attr;
    mbedtls_svc_key_id_t kid;
    psa_status_t st;
    tiRsaSlot *s = tiRsaSlotOf(rsa_context);

    if (s == NULL || message_hash == NULL || signature == NULL ||
        alg == PSA_ALG_NONE) {
        return false;
    }
    der_len = tiEncodePub(s, der, sizeof(der));
    if (der_len == 0) {
        return false;
    }
    tiPsaInit();

    attr = psa_key_attributes_init();
    psa_set_key_type(&attr, PSA_KEY_TYPE_RSA_PUBLIC_KEY);
    psa_set_key_bits(&attr, (s->n_len > 0 ? s->n_len * 8 : 2048));
    psa_set_key_usage_flags(&attr, 0);
    psa_set_key_algorithm(&attr, alg);

    st = psa_import_key(&attr, der, der_len, &kid);
    psa_reset_key_attributes(&attr);
    if (st != PSA_SUCCESS) {
        return false;
    }
    st = psa_verify_hash(kid, alg, message_hash, hash_size, signature, sig_size);
    (void)psa_destroy_key(kid);
    return st == PSA_SUCCESS;
}
#endif /* LIBSPDM_RSA_SSA_SUPPORT */

#if LIBSPDM_RSA_PSS_SUPPORT
bool libspdm_rsa_pss_sign(void *rsa_context, size_t hash_nid,
                          const uint8_t *message_hash, size_t hash_size,
                          uint8_t *signature, size_t *sig_size)
{
    uint8_t der[MAX_BN * 3];
    size_t  der_len, out = 0;
    psa_algorithm_t alg = tiRsaAlg(hash_nid, true);
    psa_key_attributes_t attr;
    mbedtls_svc_key_id_t kid;
    psa_status_t st;
    tiRsaSlot *s = tiRsaSlotOf(rsa_context);

    if (s == NULL || message_hash == NULL || sig_size == NULL ||
        signature == NULL || alg == PSA_ALG_NONE) {
        return false;
    }
    der_len = tiEncodePriv(s, der, sizeof(der));
    if (der_len == 0) {
        return false;
    }
    tiPsaInit();

    attr = psa_key_attributes_init();
    psa_set_key_type(&attr, PSA_KEY_TYPE_RSA_KEY_PAIR);
    psa_set_key_bits(&attr, (s->n_len > 0 ? s->n_len * 8 : 2048));
    psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_SIGN_HASH);
    psa_set_key_algorithm(&attr, alg);

    st = psa_import_key(&attr, der, der_len, &kid);
    psa_reset_key_attributes(&attr);
    if (st != PSA_SUCCESS) {
        return false;
    }
    st = psa_sign_hash(kid, alg, message_hash, hash_size,
                       signature, *sig_size, &out);
    (void)psa_destroy_key(kid);
    if (st != PSA_SUCCESS) {
        return false;
    }
    *sig_size = out;
    return true;
}

bool libspdm_rsa_pss_verify(void *rsa_context, size_t hash_nid,
                            const uint8_t *message_hash, size_t hash_size,
                            const uint8_t *signature, size_t sig_size)
{
    uint8_t der[MAX_BN * 3];
    size_t  der_len;
    psa_algorithm_t alg = tiRsaAlg(hash_nid, true);
    psa_key_attributes_t attr;
    mbedtls_svc_key_id_t kid;
    psa_status_t st;
    tiRsaSlot *s = tiRsaSlotOf(rsa_context);

    if (s == NULL || message_hash == NULL || signature == NULL ||
        alg == PSA_ALG_NONE) {
        return false;
    }
    der_len = tiEncodePub(s, der, sizeof(der));
    if (der_len == 0) {
        return false;
    }
    tiPsaInit();

    attr = psa_key_attributes_init();
    psa_set_key_type(&attr, PSA_KEY_TYPE_RSA_PUBLIC_KEY);
    psa_set_key_bits(&attr, (s->n_len > 0 ? s->n_len * 8 : 2048));
    psa_set_key_usage_flags(&attr, 0);
    psa_set_key_algorithm(&attr, alg);

    st = psa_import_key(&attr, der, der_len, &kid);
    psa_reset_key_attributes(&attr);
    if (st != PSA_SUCCESS) {
        return false;
    }
    st = psa_verify_hash(kid, alg, message_hash, hash_size, signature, sig_size);
    (void)psa_destroy_key(kid);
    return st == PSA_SUCCESS;
}
#endif /* LIBSPDM_RSA_PSS_SUPPORT */

#endif /* SPDM_CRYPTO_BACKEND_TFPSA */
