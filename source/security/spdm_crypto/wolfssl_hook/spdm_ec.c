/* spdm_ec.c — libspdm cryptolib EC backend over wolfSSL/wolfCrypt
 *
 * Unlike hash/mac, libspdm's EC API is curve-agnostic: the curve is bound once
 * in libspdm_ec_new_by_nid(), so one implementation serves P-256/384/521.
 *
 * Signature format is the important difference. libspdm wants raw r||s
 * (fixed-width, 2 * scalar_size bytes). wolfSSL produces and consumes DER
 * SEQUENCE{r,s}. Every sign/verify therefore converts at the boundary rather
 * than changing the on-wire format SPDM mandates.
 */

#include "spdm_crypto_config.h"

#if defined(SPDM_CRYPTO_BACKEND_WOLFSSL)

#include <hal/base.h>
#include <hal/library/cryptlib.h>
#include <hal/library/cryptlib/cryptlib_ec.h>
#include <wolfssl/wolfcrypt/ecc.h>
#include <wolfssl/wolfcrypt/asn_public.h>
#include "spdm_backend_internal.h"
#include <string.h>

#define POOL 4

typedef struct {
    ecc_key key;
    int     curve_id;
    size_t  key_size;   /* bytes per scalar: 32 / 48 / 66 */
    bool    in_use;
    bool    have_key;
} tiEcSlot;

static tiEcSlot mPool[POOL];

/* Map a libspdm NID to wolfSSL's curve id and scalar width. */
static bool tiNidToCurve(size_t nid, int *curve_id, size_t *key_size)
{
    switch (nid) {
    case LIBSPDM_CRYPTO_NID_ECDSA_NIST_P256:
        *curve_id = ECC_SECP256R1; *key_size = 32; return true;
    case LIBSPDM_CRYPTO_NID_ECDSA_NIST_P384:
        *curve_id = ECC_SECP384R1; *key_size = 48; return true;
    case LIBSPDM_CRYPTO_NID_ECDSA_NIST_P521:
        *curve_id = ECC_SECP521R1; *key_size = 66; return true;
    default:
        return false;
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

void *libspdm_ec_new_by_nid(size_t nid)
{
    size_t i;
    int curve_id;
    size_t key_size;

    if (!tiNidToCurve(nid, &curve_id, &key_size)) {
        return NULL;
    }
    for (i = 0; i < POOL; i++) {
        if (!mPool[i].in_use) {
            memset(&mPool[i], 0, sizeof(tiEcSlot));
            if (wc_ecc_init_ex(&mPool[i].key, NULL, INVALID_DEVID) != 0) {
                return NULL;
            }
            if (wc_ecc_set_curve(&mPool[i].key, (int)key_size, curve_id) != 0) {
                wc_ecc_free(&mPool[i].key);
                return NULL;
            }
            mPool[i].curve_id = curve_id;
            mPool[i].key_size = key_size;
            mPool[i].in_use = true;
            return &mPool[i];
        }
    }
    return NULL;
}

void libspdm_ec_free(void *ec_context)
{
    tiEcSlot *s = tiEcSlotOf(ec_context);
    if (s == NULL) {
        return;
    }
    wc_ecc_free(&s->key);
    memset(s, 0, sizeof(*s));   /* clears the private scalar */
}

#if LIBSPDM_FIPS_MODE
bool libspdm_ec_set_priv_key(void *ec_context, const uint8_t *private_key,
                             size_t private_key_size)
{
    tiEcSlot *s = tiEcSlotOf(ec_context);
    if (s == NULL || private_key == NULL || private_key_size != s->key_size) {
        return false;
    }
    if (wc_ecc_import_private_key_ex(private_key, (word32)private_key_size,
                                     NULL, 0, &s->key, s->curve_id) != 0) {
        return false;
    }
    s->have_key = true;
    return true;
}

bool libspdm_ec_set_pub_key(void *ec_context, const uint8_t *public_key,
                            size_t public_key_size)
{
    uint8_t x963[1 + 2 * 66];
    tiEcSlot *s = tiEcSlotOf(ec_context);

    if (s == NULL || public_key == NULL || public_key_size != 2 * s->key_size) {
        return false;
    }
    /* wolfSSL imports SEC1 uncompressed points, which carry a 0x04 prefix
     * that libspdm strips. */
    x963[0] = 0x04;
    memcpy(x963 + 1, public_key, public_key_size);
    if (wc_ecc_import_x963(x963, (word32)(1 + public_key_size), &s->key) != 0) {
        return false;
    }
    s->have_key = true;
    return true;
}
#endif /* LIBSPDM_FIPS_MODE */

#if LIBSPDM_ECDHE_SUPPORT
bool libspdm_ec_generate_key(void *ec_context, uint8_t *public_key,
                             size_t *public_key_size)
{
    uint8_t x963[1 + 2 * 66];
    word32  x963_len = sizeof(x963);
    tiEcSlot *s = tiEcSlotOf(ec_context);
    WC_RNG *rng;

    if (s == NULL || public_key_size == NULL) {
        return false;
    }
    if (*public_key_size < 2 * s->key_size) {
        *public_key_size = 2 * s->key_size;
        return false;
    }
    if (public_key == NULL) {
        return false;
    }
    rng = spdm_wolfssl_rng();
    if (rng == NULL) {
        return false;
    }
    if (wc_ecc_make_key_ex(rng, (int)s->key_size, &s->key, s->curve_id) != 0) {
        return false;
    }
    if (wc_ecc_export_x963(&s->key, x963, &x963_len) != 0) {
        return false;
    }
    /* Drop the 0x04 SEC1 prefix: libspdm carries bare X||Y. */
    if (x963_len != 1 + 2 * s->key_size) {
        return false;
    }
    memcpy(public_key, x963 + 1, 2 * s->key_size);
    *public_key_size = 2 * s->key_size;
    s->have_key = true;
    return true;
}

bool libspdm_ec_compute_key(void *ec_context, const uint8_t *peer_public,
                            size_t peer_public_size, uint8_t *key,
                            size_t *key_size)
{
    uint8_t x963[1 + 2 * 66];
    ecc_key peer;
    word32  out_len;
    bool    ok = false;
    tiEcSlot *s = tiEcSlotOf(ec_context);

    if (s == NULL || peer_public == NULL || key == NULL || key_size == NULL) {
        return false;
    }
    if (peer_public_size != 2 * s->key_size) {
        return false;
    }
    if (*key_size < s->key_size) {
        *key_size = s->key_size;
        return false;
    }

    x963[0] = 0x04;
    memcpy(x963 + 1, peer_public, peer_public_size);

    if (wc_ecc_init_ex(&peer, NULL, INVALID_DEVID) != 0) {
        return false;
    }
    if (wc_ecc_import_x963(x963, (word32)(1 + peer_public_size), &peer) == 0) {
        out_len = (word32)*key_size;
        if (wc_ecc_shared_secret(&s->key, &peer, key, &out_len) == 0) {
            *key_size = out_len;
            ok = true;
        }
    }
    wc_ecc_free(&peer);
    return ok;
}
#endif /* LIBSPDM_ECDHE_SUPPORT */

#if LIBSPDM_ECDSA_SUPPORT
bool libspdm_ec_get_public_key_from_der(const uint8_t *der_data, size_t der_size,
                                        void **ec_context)
{
    void *ctx;
    word32 idx = 0;
    tiEcSlot *s;

    if (der_data == NULL || ec_context == NULL) {
        return false;
    }
    /* The curve is not known until the DER is parsed, so size the slot from
     * the decoded key afterwards. */
    ctx = libspdm_ec_new_by_nid(LIBSPDM_CRYPTO_NID_ECDSA_NIST_P256);
    if (ctx == NULL) {
        return false;
    }
    s = tiEcSlotOf(ctx);
    if (wc_EccPublicKeyDecode(der_data, &idx, &s->key, (word32)der_size) != 0) {
        libspdm_ec_free(ctx);
        return false;
    }
    /* The DER told us which curve it was; re-narrow the slot to match so a
     * later sign/verify sizes r||s correctly. */
    switch (wc_ecc_size(&s->key)) {
    case 32: s->curve_id = ECC_SECP256R1; s->key_size = 32; break;
    case 48: s->curve_id = ECC_SECP384R1; s->key_size = 48; break;
    case 66: s->curve_id = ECC_SECP521R1; s->key_size = 66; break;
    default:
        libspdm_ec_free(ctx);
        return false;
    }
    s->have_key = true;
    *ec_context = ctx;
    return true;
}

bool libspdm_ecdsa_sign(void *ec_context, size_t hash_nid,
                        const uint8_t *message_hash, size_t hash_size,
                        uint8_t *signature, size_t *sig_size)
{
    uint8_t der[2 * 66 + 16];
    word32  der_len = sizeof(der);
    uint8_t r[66], s_buf[66];
    word32  r_len = sizeof(r), s_len = sizeof(s_buf);
    tiEcSlot *s = tiEcSlotOf(ec_context);
    WC_RNG *rng;

    (void)hash_nid;   /* wolfSSL signs the digest; the NID only sizes it */
    if (s == NULL || message_hash == NULL || sig_size == NULL) {
        return false;
    }
    if (*sig_size < 2 * s->key_size) {
        *sig_size = 2 * s->key_size;
        return false;
    }
    if (signature == NULL || !s->have_key) {
        return false;
    }
    rng = spdm_wolfssl_rng();
    if (rng == NULL) {
        return false;
    }
    if (wc_ecc_sign_hash(message_hash, (word32)hash_size, der, &der_len,
                         rng, &s->key) != 0) {
        return false;
    }
    if (wc_ecc_sig_to_rs(der, der_len, r, &r_len, s_buf, &s_len) != 0) {
        return false;
    }
    if (r_len > s->key_size || s_len > s->key_size) {
        return false;
    }
    /* Left-pad each scalar to key_size; libspdm requires fixed width. */
    memset(signature, 0, 2 * s->key_size);
    memcpy(signature + (s->key_size - r_len), r, r_len);
    memcpy(signature + s->key_size + (s->key_size - s_len), s_buf, s_len);
    *sig_size = 2 * s->key_size;
    return true;
}

bool libspdm_ecdsa_verify(void *ec_context, size_t hash_nid,
                          const uint8_t *message_hash, size_t hash_size,
                          const uint8_t *signature, size_t sig_size)
{
    uint8_t der[2 * 66 + 16];
    word32  der_len = sizeof(der);
    int     res = 0;
    tiEcSlot *s = tiEcSlotOf(ec_context);

    (void)hash_nid;
    if (s == NULL || message_hash == NULL || signature == NULL) {
        return false;
    }
    if (sig_size != 2 * s->key_size || !s->have_key) {
        return false;
    }
    if (wc_ecc_rs_raw_to_sig(signature, (word32)s->key_size,
                             signature + s->key_size, (word32)s->key_size,
                             der, &der_len) != 0) {
        return false;
    }
    if (wc_ecc_verify_hash(der, der_len, message_hash, (word32)hash_size,
                           &res, &s->key) != 0) {
        return false;
    }
    return res == 1;
}
#endif /* LIBSPDM_ECDSA_SUPPORT */

#endif /* SPDM_CRYPTO_BACKEND_WOLFSSL */
