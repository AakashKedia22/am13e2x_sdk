/* spdm_ec.c — libspdm cryptolib EC backend over TF-PSA-Crypto 1.3.0
 *
 * PSA binds the curve to a key object, so a slot remembers its curve and
 * re-imports key material per operation. PSA has no raw-key call; that is the
 * PSA model, not a shortcut.
 *
 * Signature format lines up for free: PSA's ECDSA output is fixed-width
 * r||s, which is exactly what libspdm wants. No DER conversion on sign or
 * verify (unlike the wolfSSL backend).
 */

#include "spdm_crypto_config.h"

#if defined(SPDM_CRYPTO_BACKEND_TFPSA)

#include <hal/base.h>
#include <hal/library/cryptlib.h>
#include <hal/library/cryptlib/cryptlib_ec.h>
#include <psa/crypto.h>
#include "spdm_der.h"
#include <string.h>

#define POOL 4

typedef struct {
    psa_ecc_family_t family;
    size_t           bits;        /* 256 / 384 / 521  */
    size_t           scalar;      /* bytes: 32 / 48 / 66 */
    bool             in_use;
    bool             have_priv;
    bool             have_pub;
    uint8_t          priv[66];
    uint8_t          pub[132];    /* bare X||Y, no 0x04 prefix */
} tiEcSlot;

static tiEcSlot mPool[POOL];
static bool     mPsaReady;

static void tiPsaInit(void)
{
    if (!mPsaReady) {
        (void)psa_crypto_init();
        mPsaReady = true;
    }
}

static bool tiNidToCurve(size_t nid, size_t *bits, size_t *scalar)
{
    switch (nid) {
    case LIBSPDM_CRYPTO_NID_ECDSA_NIST_P256: *bits = 256; *scalar = 32; return true;
    case LIBSPDM_CRYPTO_NID_ECDSA_NIST_P384: *bits = 384; *scalar = 48; return true;
    case LIBSPDM_CRYPTO_NID_ECDSA_NIST_P521: *bits = 521; *scalar = 66; return true;
    default: return false;
    }
}

static bool tiScalarToCurve(size_t scalar, size_t *bits)
{
    switch (scalar) {
    case 32: *bits = 256; return true;
    case 48: *bits = 384; return true;
    case 66: *bits = 521; return true;
    default: return false;
    }
}

static tiEcSlot *tiEcSlotOf(void *ctx)
{
    size_t i;
    if (ctx == NULL) {
        return NULL;
    }
    i = (size_t)(((tiEcSlot *)ctx) - mPool);
    if (i >= POOL || !mPool[i].in_use) {
        return NULL;
    }
    return &mPool[i];
}

static tiEcSlot *tiSlotNew(size_t bits, size_t scalar)
{
    size_t i;
    for (i = 0; i < POOL; i++) {
        if (!mPool[i].in_use) {
            memset(&mPool[i], 0, sizeof(tiEcSlot));
            mPool[i].family = PSA_ECC_FAMILY_SECP_R1;
            mPool[i].bits   = bits;
            mPool[i].scalar = scalar;
            mPool[i].in_use = true;
            return &mPool[i];
        }
    }
    return NULL;
}

void *libspdm_ec_new_by_nid(size_t nid)
{
    size_t bits, scalar;
    if (!tiNidToCurve(nid, &bits, &scalar)) {
        return NULL;
    }
    return tiSlotNew(bits, scalar);
}

void libspdm_ec_free(void *ec_context)
{
    tiEcSlot *s = tiEcSlotOf(ec_context);
    if (s != NULL) {
        memset(s, 0, sizeof(*s));   /* wipes the stored private scalar */
    }
}

/* Import the stored private scalar as a short-lived PSA key pair. */
static bool tiImportPriv(tiEcSlot *s, psa_key_usage_t usage,
                         psa_algorithm_t alg, mbedtls_svc_key_id_t *kid)
{
    psa_key_attributes_t attr;
    psa_status_t st;

    attr = psa_key_attributes_init();
    psa_set_key_type(&attr, PSA_KEY_TYPE_ECC_KEY_PAIR(s->family));
    psa_set_key_bits(&attr, s->bits);
    psa_set_key_usage_flags(&attr, usage);
    psa_set_key_algorithm(&attr, alg);

    st = psa_import_key(&attr, s->priv, s->scalar, kid);
    psa_reset_key_attributes(&attr);
    return st == PSA_SUCCESS;
}

/* Import a bare X||Y public point (adding PSA's 0x04 prefix). */
static bool tiImportPub(const uint8_t *xy, size_t xy_len, size_t bits,
                        mbedtls_svc_key_id_t *kid)
{
    uint8_t buf[1 + 132];
    psa_key_attributes_t attr;
    psa_status_t st;

    if (xy_len > sizeof(buf) - 1) {
        return false;
    }
    buf[0] = 0x04;
    memcpy(buf + 1, xy, xy_len);

    attr = psa_key_attributes_init();
    psa_set_key_type(&attr, PSA_KEY_TYPE_ECC_PUBLIC_KEY(PSA_ECC_FAMILY_SECP_R1));
    psa_set_key_bits(&attr, bits);
    psa_set_key_usage_flags(&attr, 0);
    psa_set_key_algorithm(&attr, PSA_ALG_ECDH);

    st = psa_import_key(&attr, buf, 1 + xy_len, kid);
    psa_reset_key_attributes(&attr);
    return st == PSA_SUCCESS;
}

static psa_algorithm_t tiEcdsaAlg(size_t hash_nid)
{
    switch (hash_nid) {
    case LIBSPDM_CRYPTO_NID_SHA256:   return PSA_ALG_ECDSA(PSA_ALG_SHA_256);
    case LIBSPDM_CRYPTO_NID_SHA384:   return PSA_ALG_ECDSA(PSA_ALG_SHA_384);
    case LIBSPDM_CRYPTO_NID_SHA512:   return PSA_ALG_ECDSA(PSA_ALG_SHA_512);
    case LIBSPDM_CRYPTO_NID_SHA3_256: return PSA_ALG_ECDSA(PSA_ALG_SHA3_256);
    case LIBSPDM_CRYPTO_NID_SHA3_384: return PSA_ALG_ECDSA(PSA_ALG_SHA3_384);
    case LIBSPDM_CRYPTO_NID_SHA3_512: return PSA_ALG_ECDSA(PSA_ALG_SHA3_512);
    default: return PSA_ALG_NONE;
    }
}

#if LIBSPDM_FIPS_MODE
bool libspdm_ec_set_priv_key(void *ec_context, const uint8_t *private_key,
                             size_t private_key_size)
{
    tiEcSlot *s = tiEcSlotOf(ec_context);
    const uint8_t *p = private_key;
    size_t n;

    if (s == NULL || private_key == NULL) {
        return false;
    }
    n = private_key_size;
    while (n > s->scalar && p[0] == 0x00) { p++; n--; }
    if (n != s->scalar) {
        return false;   /* wrong width: refuse rather than guess */
    }
    memcpy(s->priv, p, n);
    s->have_priv = true;
    return true;
}

bool libspdm_ec_set_pub_key(void *ec_context, const uint8_t *public_key,
                            size_t public_key_size)
{
    tiEcSlot *s = tiEcSlotOf(ec_context);
    if (s == NULL || public_key == NULL ||
        public_key_size != 2 * s->scalar) {
        return false;
    }
    memcpy(s->pub, public_key, public_key_size);
    s->have_pub = true;
    return true;
}
#endif /* LIBSPDM_FIPS_MODE */

#if LIBSPDM_ECDHE_SUPPORT
bool libspdm_ec_generate_key(void *ec_context, uint8_t *public_key,
                             size_t *public_key_size)
{
    psa_key_attributes_t attr;
    mbedtls_svc_key_id_t kid;
    psa_status_t st;
    uint8_t buf[1 + 132];
    size_t out = 0;
    bool ok = false;
    tiEcSlot *s = tiEcSlotOf(ec_context);

    if (s == NULL || public_key_size == NULL) {
        return false;
    }
    if (*public_key_size < 2 * s->scalar) {
        *public_key_size = 2 * s->scalar;
        return false;
    }
    if (public_key == NULL) {
        return false;
    }
    tiPsaInit();

    attr = psa_key_attributes_init();
    psa_set_key_type(&attr, PSA_KEY_TYPE_ECC_KEY_PAIR(s->family));
    psa_set_key_bits(&attr, s->bits);
    psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_EXPORT);
    psa_set_key_algorithm(&attr, PSA_ALG_ECDH);

    st = psa_generate_key(&attr, &kid);
    psa_reset_key_attributes(&attr);
    if (st == PSA_SUCCESS) {
        /* Private scalar first, while the key is still live. */
        out = sizeof(s->priv);
        st = psa_export_key(kid, s->priv, out, &out);
        if (st == PSA_SUCCESS && out != s->scalar) {
            st = PSA_ERROR_GENERIC_ERROR;
        }
    }
    if (st == PSA_SUCCESS) {
        out = sizeof(buf);
        st = psa_export_public_key(kid, buf, out, &out);
        if (st == PSA_SUCCESS && out == 1 + 2 * s->scalar) {
            memcpy(s->pub, buf + 1, 2 * s->scalar);   /* drop 0x04 */
            memcpy(public_key, s->pub, 2 * s->scalar);
            *public_key_size = 2 * s->scalar;
            s->have_priv = true;
            s->have_pub  = true;
            ok = true;
        }
    }
    (void)psa_destroy_key(kid);
    return ok;
}

bool libspdm_ec_compute_key(void *ec_context, const uint8_t *peer_public,
                            size_t peer_public_size, uint8_t *key,
                            size_t *key_size)
{
    uint8_t buf[1 + 132];
    mbedtls_svc_key_id_t self;
    psa_status_t st;
    size_t out;
    bool ok = false;
    tiEcSlot *s = tiEcSlotOf(ec_context);

    if (s == NULL || peer_public == NULL || key == NULL || key_size == NULL) {
        return false;
    }
    if (peer_public_size != 2 * s->scalar || !s->have_priv) {
        return false;
    }
    if (*key_size < s->scalar) {
        *key_size = s->scalar;
        return false;
    }
    tiPsaInit();

    buf[0] = 0x04;
    memcpy(buf + 1, peer_public, peer_public_size);

    if (!tiImportPriv(s, PSA_KEY_USAGE_DERIVE, PSA_ALG_ECDH, &self)) {
        return false;
    }
    out = *key_size;
    st = psa_raw_key_agreement(PSA_ALG_ECDH, self, buf, 1 + peer_public_size,
                               key, out, &out);
    (void)psa_destroy_key(self);

    if (st == PSA_SUCCESS) {
        *key_size = out;
        ok = true;
    }
    return ok;
}
#endif /* LIBSPDM_ECDHE_SUPPORT */

#if LIBSPDM_ECDSA_SUPPORT
bool libspdm_ec_get_public_key_from_der(const uint8_t *der_data, size_t der_size,
                                        void **ec_context)
{
    const uint8_t *pt;
    size_t pt_len, bits, scalar;
    tiEcSlot *s;

    if (der_data == NULL || ec_context == NULL) {
        return false;
    }
    if (!spdm_der_spki_payload(der_data, der_size, &pt, &pt_len)) {
        return false;
    }
    if (pt_len < 1 || pt[0] != 0x04) {
        return false;
    }
    /* pt_len is 1 + 2*scalar. */
    scalar = (pt_len - 1) / 2;
    if (!tiScalarToCurve(scalar, &bits)) {
        return false;
    }
    s = tiSlotNew(bits, scalar);
    if (s == NULL) {
        return false;
    }
    memcpy(s->pub, pt + 1, 2 * scalar);
    s->have_pub = true;
    *ec_context = s;
    return true;
}

bool libspdm_ecdsa_sign(void *ec_context, size_t hash_nid,
                        const uint8_t *message_hash, size_t hash_size,
                        uint8_t *signature, size_t *sig_size)
{
    mbedtls_svc_key_id_t kid;
    psa_algorithm_t alg = tiEcdsaAlg(hash_nid);
    psa_status_t st;
    size_t out = 0;
    bool ok = false;
    tiEcSlot *s = tiEcSlotOf(ec_context);

    if (s == NULL || message_hash == NULL || sig_size == NULL ||
        alg == PSA_ALG_NONE || !s->have_priv) {
        return false;
    }
    if (*sig_size < 2 * s->scalar) {
        *sig_size = 2 * s->scalar;
        return false;
    }
    if (signature == NULL) {
        return false;
    }
    tiPsaInit();
    if (!tiImportPriv(s, PSA_KEY_USAGE_SIGN_HASH, alg, &kid)) {
        return false;
    }
    /* PSA emits fixed-width r||s: exactly libspdm's format. */
    st = psa_sign_hash(kid, alg, message_hash, hash_size,
                       signature, *sig_size, &out);
    (void)psa_destroy_key(kid);

    if (st == PSA_SUCCESS && out == 2 * s->scalar) {
        *sig_size = out;
        ok = true;
    }
    return ok;
}

bool libspdm_ecdsa_verify(void *ec_context, size_t hash_nid,
                          const uint8_t *message_hash, size_t hash_size,
                          const uint8_t *signature, size_t sig_size)
{
    mbedtls_svc_key_id_t kid;
    psa_algorithm_t alg = tiEcdsaAlg(hash_nid);
    psa_status_t st;
    bool ok = false;
    tiEcSlot *s = tiEcSlotOf(ec_context);

    if (s == NULL || message_hash == NULL || signature == NULL ||
        alg == PSA_ALG_NONE || !s->have_pub) {
        return false;
    }
    if (sig_size != 2 * s->scalar) {
        return false;
    }
    tiPsaInit();
    if (!tiImportPub(s->pub, 2 * s->scalar, s->bits, &kid)) {
        return false;
    }
    st = psa_verify_hash(kid, alg, message_hash, hash_size, signature, sig_size);
    (void)psa_destroy_key(kid);
    if (st == PSA_SUCCESS) {
        ok = true;
    }
    return ok;
}
#endif /* LIBSPDM_ECDSA_SUPPORT */

#endif /* SPDM_CRYPTO_BACKEND_TFPSA */
