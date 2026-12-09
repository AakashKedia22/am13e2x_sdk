/* spdm_mac.c — libspdm cryptolib HMAC backend over wolfSSL/wolfCrypt
 *
 * Streaming and one-shot HMAC for SHA-2 and SHA-3 digest sizes.
 * Contexts come from a fixed pool; exhaustion returns NULL rather than
 * allocating.
 */

#include "spdm_crypto_config.h"

#if defined(SPDM_CRYPTO_BACKEND_WOLFSSL)

#include <hal/base.h>
#include <hal/library/cryptlib/cryptlib_mac.h>
#include <wolfssl/wolfcrypt/hmac.h>
#include <string.h>

#define POOL 8

static Hmac    mPool[POOL];
static uint8_t mUsed[POOL];

static void *tiMacNew(void)
{
    size_t i;
    for (i = 0; i < POOL; i++) {
        if (mUsed[i] == 0) {
            mUsed[i] = 1;
            memset(&mPool[i], 0, sizeof(Hmac));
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
    i = (size_t)(((Hmac *)ctx) - mPool);
    if (i < POOL) {
        wc_HmacFree(&mPool[i]);
        /* zero key material before returning the slot */
        memset(&mPool[i], 0, sizeof(Hmac));
        mUsed[i] = 0;
    }
}

static bool tiMacSetKey(void *ctx, int type, const uint8_t *key, size_t keySize)
{
    Hmac *h = (Hmac *)ctx;
    if (h == NULL || key == NULL || keySize == 0) {
        return false;
    }
    if (wc_HmacInit(h, NULL, INVALID_DEVID) != 0) {
        return false;
    }
    return wc_HmacSetKey(h, type, key, (word32)keySize) == 0;
}

/* ---- SHA-256 --------------------------------------------------------- */
#if LIBSPDM_SHA256_SUPPORT
void *libspdm_hmac_sha256_new(void) { return tiMacNew(); }
void libspdm_hmac_sha256_free(void *c) { tiMacFree(c); }
bool libspdm_hmac_sha256_set_key(void *c, const uint8_t *k, size_t n)
{ return tiMacSetKey(c, WC_SHA256, k, n); }
bool libspdm_hmac_sha256_duplicate(const void *s, void *d)
{
    if (s == NULL || d == NULL) { return false; }
    return wc_HmacCopy((Hmac *)s, (Hmac *)d) == 0;
}
bool libspdm_hmac_sha256_update(void *c, const void *d, size_t n)
{
    if (c == NULL) { return false; }
    if (n == 0)    { return true;  }
    return wc_HmacUpdate((Hmac *)c, (const byte *)d, (word32)n) == 0;
}
bool libspdm_hmac_sha256_final(void *c, uint8_t *o)
{
    if (c == NULL || o == NULL) { return false; }
    return wc_HmacFinal((Hmac *)c, o) == 0;
}
bool libspdm_hmac_sha256_all(const void *d, size_t n, const uint8_t *k,
                             size_t kn, uint8_t *o)
{
    Hmac h;
    if (k == NULL || o == NULL || kn == 0) { return false; }
    if (wc_HmacInit(&h, NULL, INVALID_DEVID) != 0) { return false; }
    if (wc_HmacSetKey(&h, WC_SHA256, k, (word32)kn) != 0) {
        wc_HmacFree(&h);
        return false;
    }
    if (n != 0 && wc_HmacUpdate(&h, (const byte *)d, (word32)n) != 0) {
        wc_HmacFree(&h);
        return false;
    }
    if (wc_HmacFinal(&h, o) != 0) {
        wc_HmacFree(&h);
        return false;
    }
    wc_HmacFree(&h);
    return true;
}
#endif

/* ---- SHA-384 --------------------------------------------------------- */
#if LIBSPDM_SHA384_SUPPORT
void *libspdm_hmac_sha384_new(void) { return tiMacNew(); }
void libspdm_hmac_sha384_free(void *c) { tiMacFree(c); }
bool libspdm_hmac_sha384_set_key(void *c, const uint8_t *k, size_t n)
{ return tiMacSetKey(c, WC_SHA384, k, n); }
bool libspdm_hmac_sha384_duplicate(const void *s, void *d)
{
    if (s == NULL || d == NULL) { return false; }
    return wc_HmacCopy((Hmac *)s, (Hmac *)d) == 0;
}
bool libspdm_hmac_sha384_update(void *c, const void *d, size_t n)
{
    if (c == NULL) { return false; }
    if (n == 0)    { return true;  }
    return wc_HmacUpdate((Hmac *)c, (const byte *)d, (word32)n) == 0;
}
bool libspdm_hmac_sha384_final(void *c, uint8_t *o)
{
    if (c == NULL || o == NULL) { return false; }
    return wc_HmacFinal((Hmac *)c, o) == 0;
}
bool libspdm_hmac_sha384_all(const void *d, size_t n, const uint8_t *k,
                             size_t kn, uint8_t *o)
{
    Hmac h;
    if (k == NULL || o == NULL || kn == 0) { return false; }
    if (wc_HmacInit(&h, NULL, INVALID_DEVID) != 0) { return false; }
    if (wc_HmacSetKey(&h, WC_SHA384, k, (word32)kn) != 0) {
        wc_HmacFree(&h);
        return false;
    }
    if (n != 0 && wc_HmacUpdate(&h, (const byte *)d, (word32)n) != 0) {
        wc_HmacFree(&h);
        return false;
    }
    if (wc_HmacFinal(&h, o) != 0) {
        wc_HmacFree(&h);
        return false;
    }
    wc_HmacFree(&h);
    return true;
}
#endif

/* ---- SHA-512 --------------------------------------------------------- */
#if LIBSPDM_SHA512_SUPPORT
void *libspdm_hmac_sha512_new(void) { return tiMacNew(); }
void libspdm_hmac_sha512_free(void *c) { tiMacFree(c); }
bool libspdm_hmac_sha512_set_key(void *c, const uint8_t *k, size_t n)
{ return tiMacSetKey(c, WC_SHA512, k, n); }
bool libspdm_hmac_sha512_duplicate(const void *s, void *d)
{
    if (s == NULL || d == NULL) { return false; }
    return wc_HmacCopy((Hmac *)s, (Hmac *)d) == 0;
}
bool libspdm_hmac_sha512_update(void *c, const void *d, size_t n)
{
    if (c == NULL) { return false; }
    if (n == 0)    { return true;  }
    return wc_HmacUpdate((Hmac *)c, (const byte *)d, (word32)n) == 0;
}
bool libspdm_hmac_sha512_final(void *c, uint8_t *o)
{
    if (c == NULL || o == NULL) { return false; }
    return wc_HmacFinal((Hmac *)c, o) == 0;
}
bool libspdm_hmac_sha512_all(const void *d, size_t n, const uint8_t *k,
                             size_t kn, uint8_t *o)
{
    Hmac h;
    if (k == NULL || o == NULL || kn == 0) { return false; }
    if (wc_HmacInit(&h, NULL, INVALID_DEVID) != 0) { return false; }
    if (wc_HmacSetKey(&h, WC_SHA512, k, (word32)kn) != 0) {
        wc_HmacFree(&h);
        return false;
    }
    if (n != 0 && wc_HmacUpdate(&h, (const byte *)d, (word32)n) != 0) {
        wc_HmacFree(&h);
        return false;
    }
    if (wc_HmacFinal(&h, o) != 0) {
        wc_HmacFree(&h);
        return false;
    }
    wc_HmacFree(&h);
    return true;
}
#endif

/* ---- SHA-3 -----------------------------------------------------------
 * Same shape; wolfSSL takes WC_SHA3_* as the HMAC digest selector.
 */
#define DEFINE_WOLF_HMAC_SHA3(NAME, TYPE)                                    \
void *libspdm_##NAME##_new(void) { return tiMacNew(); }                      \
void libspdm_##NAME##_free(void *c) { tiMacFree(c); }                        \
bool libspdm_##NAME##_set_key(void *c, const uint8_t *k, size_t n)           \
{ return tiMacSetKey(c, TYPE, k, n); }                                       \
bool libspdm_##NAME##_duplicate(const void *s, void *d)                      \
{                                                                            \
    if (s == NULL || d == NULL) { return false; }                            \
    return wc_HmacCopy((Hmac *)s, (Hmac *)d) == 0;                           \
}                                                                            \
bool libspdm_##NAME##_update(void *c, const void *d, size_t n)               \
{                                                                            \
    if (c == NULL) { return false; }                                         \
    if (n == 0)    { return true;  }                                         \
    return wc_HmacUpdate((Hmac *)c, (const byte *)d, (word32)n) == 0;        \
}                                                                            \
bool libspdm_##NAME##_final(void *c, uint8_t *o)                             \
{                                                                            \
    if (c == NULL || o == NULL) { return false; }                            \
    return wc_HmacFinal((Hmac *)c, o) == 0;                                  \
}                                                                            \
bool libspdm_##NAME##_all(const void *d, size_t n, const uint8_t *k,         \
                          size_t kn, uint8_t *o)                             \
{                                                                            \
    Hmac h;                                                                  \
    if (k == NULL || o == NULL || kn == 0) { return false; }                 \
    if (wc_HmacInit(&h, NULL, INVALID_DEVID) != 0) { return false; }         \
    if (wc_HmacSetKey(&h, TYPE, k, (word32)kn) != 0) {                       \
        wc_HmacFree(&h); return false;                                       \
    }                                                                        \
    if (n != 0 && wc_HmacUpdate(&h, (const byte *)d, (word32)n) != 0) {      \
        wc_HmacFree(&h); return false;                                       \
    }                                                                        \
    if (wc_HmacFinal(&h, o) != 0) { wc_HmacFree(&h); return false; }         \
    wc_HmacFree(&h);                                                         \
    return true;                                                             \
}

#if LIBSPDM_SHA3_256_SUPPORT
DEFINE_WOLF_HMAC_SHA3(hmac_sha3_256, WC_SHA3_256)
#endif
#if LIBSPDM_SHA3_384_SUPPORT
DEFINE_WOLF_HMAC_SHA3(hmac_sha3_384, WC_SHA3_384)
#endif
#if LIBSPDM_SHA3_512_SUPPORT
DEFINE_WOLF_HMAC_SHA3(hmac_sha3_512, WC_SHA3_512)
#endif

#endif /* SPDM_CRYPTO_BACKEND_WOLFSSL */
