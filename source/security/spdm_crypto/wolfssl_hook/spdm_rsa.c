/* spdm_rsa.c — libspdm cryptolib RSA backend over wolfSSL/wolfCrypt
 *
 * libspdm populates an RSA context one big-number at a time
 * (LIBSPDM_RSA_KEY_N, then _E, then optionally _D/_P/_Q/...). wolfSSL's raw
 * decode wants every component at once, so the slot buffers each tag as it
 * arrives and builds the RsaKey lazily on first sign/verify.
 *
 * Buffer cost: 8 components x 512 bytes (4096-bit max) = 4 KB per slot.
 * POOL is 2, so 8 KB of RAM. SPDM carries one or two RSA keys at a time, so
 * this is sized for reality rather than the theoretical maximum.
 *
 * PKCS#1 v1.5 needs the DigestInfo prefix that wc_RsaSSL_Sign() does not add
 * itself, so sign builds it with wc_EncodeSignature() first.
 */

#include "spdm_crypto_config.h"

#if defined(SPDM_CRYPTO_BACKEND_WOLFSSL)

#include <hal/base.h>
#include <hal/library/cryptlib.h>
#include <hal/library/cryptlib/cryptlib_rsa.h>
#include <wolfssl/wolfcrypt/rsa.h>
#include <wolfssl/wolfcrypt/asn_public.h>
#include <wolfssl/wolfcrypt/hash.h>
#include "spdm_backend_internal.h"
#include <string.h>

#define POOL        2
#define MAX_BN      512     /* 4096-bit component */

typedef struct {
    uint8_t  n[MAX_BN];  size_t n_len;
    uint8_t  e[MAX_BN];  size_t e_len;
    uint8_t  d[MAX_BN];  size_t d_len;
    uint8_t  p[MAX_BN];  size_t p_len;
    uint8_t  q[MAX_BN];  size_t q_len;
    uint8_t  dp[MAX_BN]; size_t dp_len;
    uint8_t  dq[MAX_BN]; size_t dq_len;
    uint8_t  qi[MAX_BN]; size_t qi_len;
    bool     in_use;
    bool     built;
    RsaKey   key;
} tiRsaSlot;

static tiRsaSlot mPool[POOL];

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
    if (s == NULL) {
        return;
    }
    if (s->built) {
        wc_FreeRsaKey(&s->key);
    }
    memset(s, 0, sizeof(*s));   /* wipes private components */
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
    bool ok;

    if (s == NULL || big_number == NULL) {
        return false;
    }
    /* Any change invalidates a previously built key. */
    if (s->built) {
        wc_FreeRsaKey(&s->key);
        s->built = false;
    }
    switch (key_tag) {
    case LIBSPDM_RSA_KEY_N:  ok = tiStore(s->n,  &s->n_len,  big_number, bn_size); break;
    case LIBSPDM_RSA_KEY_E:  ok = tiStore(s->e,  &s->e_len,  big_number, bn_size); break;
    case LIBSPDM_RSA_KEY_D:  ok = tiStore(s->d,  &s->d_len,  big_number, bn_size); break;
    case LIBSPDM_RSA_KEY_P:  ok = tiStore(s->p,  &s->p_len,  big_number, bn_size); break;
    case LIBSPDM_RSA_KEY_Q:  ok = tiStore(s->q,  &s->q_len,  big_number, bn_size); break;
    case LIBSPDM_RSA_KEY_DP: ok = tiStore(s->dp, &s->dp_len, big_number, bn_size); break;
    case LIBSPDM_RSA_KEY_DQ: ok = tiStore(s->dq, &s->dq_len, big_number, bn_size); break;
    case LIBSPDM_RSA_KEY_Q_INV: ok = tiStore(s->qi, &s->qi_len, big_number, bn_size); break;
    default: ok = false; break;
    }
    return ok;
}

/* Build the RsaKey from whatever components have arrived. Public-only keys
 * need just N and E; signing additionally needs D (and ideally P/Q/DP/DQ/QI). */
static bool tiBuild(tiRsaSlot *s)
{
    int ret;

    if (s->built) {
        return true;
    }
    if (s->n_len == 0 || s->e_len == 0) {
        return false;
    }
    memset(&s->key, 0, sizeof(RsaKey));
    if (wc_InitRsaKey(&s->key, NULL) != 0) {
        return false;
    }

    if (s->d_len == 0) {
        ret = wc_RsaPublicKeyDecodeRaw(s->n, (word32)s->n_len,
                                       s->e, (word32)s->e_len, &s->key);
    } else {
        /* CRT params may be absent; passing NULL lets wolfSSL derive them. */
        ret = wc_RsaPrivateKeyDecodeRaw(s->n, (word32)s->n_len,
                                        s->e, (word32)s->e_len,
                                        s->d, (word32)s->d_len,
                                        s->qi_len ? s->qi : NULL, (word32)s->qi_len,
                                        s->p_len  ? s->p  : NULL, (word32)s->p_len,
                                        s->q_len  ? s->q  : NULL, (word32)s->q_len,
                                        s->dp_len ? s->dp : NULL, (word32)s->dp_len,
                                        s->dq_len ? s->dq : NULL, (word32)s->dq_len,
                                        &s->key);
    }
    if (ret != 0) {
        wc_FreeRsaKey(&s->key);
        return false;
    }
    s->built = true;
    return true;
}

bool libspdm_rsa_get_public_key_from_der(const uint8_t *der_data, size_t der_size,
                                         void **rsa_context)
{
    word32 idx = 0;
    void *ctx;
    tiRsaSlot *s;

    if (der_data == NULL || rsa_context == NULL) {
        return false;
    }
    ctx = libspdm_rsa_new();
    if (ctx == NULL) {
        return false;
    }
    s = tiRsaSlotOf(ctx);
    if (wc_InitRsaKey(&s->key, NULL) != 0) {
        libspdm_rsa_free(ctx);
        return false;
    }
    if (wc_RsaPublicKeyDecode(der_data, &idx, &s->key, (word32)der_size) != 0) {
        wc_FreeRsaKey(&s->key);
        libspdm_rsa_free(ctx);
        return false;
    }
    s->built = true;
    *rsa_context = ctx;
    return true;
}

/* Map a libspdm hash NID to wolfSSL's hash type, or WC_HASH_TYPE_NONE. */
static enum wc_HashType tiHashType(size_t nid)
{
    switch (nid) {
    case LIBSPDM_CRYPTO_NID_SHA256:   return WC_HASH_TYPE_SHA256;
    case LIBSPDM_CRYPTO_NID_SHA384:   return WC_HASH_TYPE_SHA384;
    case LIBSPDM_CRYPTO_NID_SHA512:   return WC_HASH_TYPE_SHA512;
    case LIBSPDM_CRYPTO_NID_SHA3_256: return WC_HASH_TYPE_SHA3_256;
    case LIBSPDM_CRYPTO_NID_SHA3_384: return WC_HASH_TYPE_SHA3_384;
    case LIBSPDM_CRYPTO_NID_SHA3_512: return WC_HASH_TYPE_SHA3_512;
    default:                          return WC_HASH_TYPE_NONE;
    }
}

#if LIBSPDM_RSA_SSA_SUPPORT
bool libspdm_rsa_pkcs1_sign_with_nid(void *rsa_context, size_t hash_nid,
                                     const uint8_t *message_hash,
                                     size_t hash_size, uint8_t *signature,
                                     size_t *sig_size)
{
    uint8_t digest_info[MAX_BN];
    enum wc_HashType ht = tiHashType(hash_nid);
    tiRsaSlot *s = tiRsaSlotOf(rsa_context);
    int oid, di_len, ret;
    WC_RNG *rng;

    if (s == NULL || message_hash == NULL || sig_size == NULL ||
        ht == WC_HASH_TYPE_NONE || !tiBuild(s)) {
        return false;
    }
    if (signature == NULL) {
        return false;
    }
    oid = wc_HashGetOID(ht);
    if (oid < 0) {
        return false;
    }
    di_len = (int)wc_EncodeSignature(digest_info, message_hash,
                                     (word32)hash_size, oid);
    if (di_len <= 0) {
        return false;
    }
    rng = spdm_wolfssl_rng();
    if (rng == NULL) {
        return false;
    }
    ret = wc_RsaSSL_Sign(digest_info, (word32)di_len, signature,
                         (word32)*sig_size, &s->key, rng);
    if (ret <= 0) {
        return false;
    }
    *sig_size = (size_t)ret;
    return true;
}

bool libspdm_rsa_pkcs1_verify_with_nid(void *rsa_context, size_t hash_nid,
                                       const uint8_t *message_hash,
                                       size_t hash_size, const uint8_t *signature,
                                       size_t sig_size)
{
    uint8_t recovered[MAX_BN];
    enum wc_HashType ht = tiHashType(hash_nid);
    tiRsaSlot *s = tiRsaSlotOf(rsa_context);
    int ret;

    if (s == NULL || message_hash == NULL || signature == NULL ||
        ht == WC_HASH_TYPE_NONE || !tiBuild(s)) {
        return false;
    }
    /* _ex2 validates the PKCS#1 v1.5 DigestInfo and hands back the digest. */
    ret = wc_RsaSSL_Verify_ex2(signature, (word32)sig_size, recovered,
                               sizeof(recovered), &s->key,
                               WC_RSA_PKCSV15_PAD, ht);
    if (ret < 0) {
        return false;
    }
    return (size_t)ret == hash_size &&
           memcmp(recovered, message_hash, hash_size) == 0;
}
#endif /* LIBSPDM_RSA_SSA_SUPPORT */

#if LIBSPDM_RSA_PSS_SUPPORT
static int tiMgfOf(enum wc_HashType ht)
{
    switch (ht) {
    case WC_HASH_TYPE_SHA256: return WC_MGF1SHA256;
    case WC_HASH_TYPE_SHA384: return WC_MGF1SHA384;
    case WC_HASH_TYPE_SHA512: return WC_MGF1SHA512;
    default:                  return -1;
    }
}

bool libspdm_rsa_pss_sign(void *rsa_context, size_t hash_nid,
                          const uint8_t *message_hash, size_t hash_size,
                          uint8_t *signature, size_t *sig_size)
{
    enum wc_HashType ht = tiHashType(hash_nid);
    tiRsaSlot *s = tiRsaSlotOf(rsa_context);
    int mgf, ret;
    WC_RNG *rng;

    if (s == NULL || message_hash == NULL || sig_size == NULL ||
        ht == WC_HASH_TYPE_NONE || signature == NULL || !tiBuild(s)) {
        return false;
    }
    mgf = tiMgfOf(ht);
    if (mgf < 0) {
        return false;
    }
    rng = spdm_wolfssl_rng();
    if (rng == NULL) {
        return false;
    }
    /* saltLen == hash size is the SPDM/RFC 8017 common case. */
    ret = wc_RsaPSS_Sign_ex(message_hash, (word32)hash_size, signature,
                            (word32)*sig_size, ht, mgf, (int)hash_size,
                            &s->key, rng);
    if (ret <= 0) {
        return false;
    }
    *sig_size = (size_t)ret;
    return true;
}

bool libspdm_rsa_pss_verify(void *rsa_context, size_t hash_nid,
                            const uint8_t *message_hash, size_t hash_size,
                            const uint8_t *signature, size_t sig_size)
{
    enum wc_HashType ht = tiHashType(hash_nid);
    tiRsaSlot *s = tiRsaSlotOf(rsa_context);
    uint8_t dec[MAX_BN];
    int mgf, ret;

    if (s == NULL || message_hash == NULL || signature == NULL ||
        ht == WC_HASH_TYPE_NONE || !tiBuild(s)) {
        return false;
    }
    mgf = tiMgfOf(ht);
    if (mgf < 0) {
        return false;
    }
    ret = wc_RsaPSS_Verify_ex(signature, (word32)sig_size, dec, sizeof(dec),
                              ht, mgf, (int)hash_size, &s->key);
    if (ret < 0) {
        return false;
    }
    if (wc_RsaPSS_CheckPadding(message_hash, (word32)hash_size,
                               dec, (word32)ret, ht) != 0) {
        return false;
    }
    return true;
}
#endif /* LIBSPDM_RSA_PSS_SUPPORT */

#endif /* SPDM_CRYPTO_BACKEND_WOLFSSL */
