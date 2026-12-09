/* spdm_hash.c — libspdm cryptolib hash backend over wolfSSL/wolfCrypt
 *
 * Provides the SHA-2 and SHA-3 groups of the libspdm cryptolib contract.
 * Every libspdm_* address is populated here with real code, so an unresolved
 * symbol at link time means a genuine gap, not a placeholder left behind.
 *
 * Allocation: libspdm's *_new() functions are expected to hand back a context.
 * This part has no heap worth speaking of, so contexts come from a fixed pool.
 * Pool exhaustion returns NULL, which libspdm treats as a failed operation
 * rather than corrupting memory.
 */

#include "spdm_crypto_config.h"

#if defined(SPDM_CRYPTO_BACKEND_WOLFSSL)

#include <hal/base.h>
#include <hal/library/cryptlib/cryptlib_hash.h>
#include <wolfssl/wolfcrypt/sha256.h>
#include <wolfssl/wolfcrypt/sha512.h>
#include <wolfssl/wolfcrypt/sha3.h>
#include <string.h>

/* One pool per algorithm family. libspdm keeps at most a handful of live
 * transcripts (M1/M2, L1/L2, TH), so 4 each is ample; the counter is only a
 * safety net and never hit in normal operation. */
#define POOL_SHA256  4
#define POOL_SHA384  4
#define POOL_SHA512  4
#define POOL_SHA3    4

static wc_Sha256 mSha256Pool[POOL_SHA256];
static uint8_t   mSha256Used[POOL_SHA256];

static wc_Sha384 mSha384Pool[POOL_SHA384];
static uint8_t   mSha384Used[POOL_SHA384];

static wc_Sha512 mSha512Pool[POOL_SHA512];
static uint8_t   mSha512Used[POOL_SHA512];

static wc_Sha3   mSha3Pool[POOL_SHA3];
static uint8_t   mSha3Used[POOL_SHA3];

static void *tiPoolNew(void *pool, uint8_t *used, size_t elem, size_t count)
{
    size_t i;
    for (i = 0; i < count; i++) {
        if (used[i] == 0) {
            used[i] = 1;
            return (uint8_t *)pool + (i * elem);
        }
    }
    return NULL;
}

static size_t tiPoolIndex(void *pool, void *ctx, size_t elem)
{
    return (size_t)(((uint8_t *)ctx - (uint8_t *)pool) / elem);
}

static bool tiPoolFree(void *pool, void *ctx, uint8_t *used, size_t elem)
{
    size_t idx;
    if (ctx == NULL) {
        return false;
    }
    idx = tiPoolIndex(pool, ctx, elem);
    used[idx] = 0;
    memset(ctx, 0, elem);       /* never leave digest state in RAM */
    return true;
}

/* ---- SHA-256 --------------------------------------------------------- */
#if LIBSPDM_SHA256_SUPPORT
void *libspdm_sha256_new(void)
{
    return tiPoolNew(mSha256Pool, mSha256Used, sizeof(wc_Sha256), POOL_SHA256);
}

void libspdm_sha256_free(void *sha256_context)
{
    (void)tiPoolFree(mSha256Pool, sha256_context, mSha256Used, sizeof(wc_Sha256));
}

bool libspdm_sha256_init(void *sha256_context)
{
    if (sha256_context == NULL) {
        return false;
    }
    return wc_InitSha256((wc_Sha256 *)sha256_context) == 0;
}

bool libspdm_sha256_duplicate(const void *sha256_context, void *new_sha256_context)
{
    if (sha256_context == NULL || new_sha256_context == NULL) {
        return false;
    }
    return wc_Sha256Copy((wc_Sha256 *)sha256_context,
                         (wc_Sha256 *)new_sha256_context) == 0;
}

bool libspdm_sha256_update(void *sha256_context, const void *data, size_t data_size)
{
    if (sha256_context == NULL) {
        return false;
    }
    if (data_size == 0) {
        return true;
    }
    return wc_Sha256Update((wc_Sha256 *)sha256_context, (const byte *)data,
                           (word32)data_size) == 0;
}

bool libspdm_sha256_final(void *sha256_context, uint8_t *hash_value)
{
    if (sha256_context == NULL || hash_value == NULL) {
        return false;
    }
    return wc_Sha256Final((wc_Sha256 *)sha256_context, hash_value) == 0;
}

bool libspdm_sha256_hash_all(const void *data, size_t data_size, uint8_t *hash_value)
{
    wc_Sha256 ctx;
    if (hash_value == NULL) {
        return false;
    }
    if (wc_InitSha256(&ctx) != 0) {
        return false;
    }
    if (data_size != 0 &&
        wc_Sha256Update(&ctx, (const byte *)data, (word32)data_size) != 0) {
        return false;
    }
    return wc_Sha256Final(&ctx, hash_value) == 0;
}
#endif /* LIBSPDM_SHA256_SUPPORT */

/* ---- SHA-384 --------------------------------------------------------- */
#if LIBSPDM_SHA384_SUPPORT
void *libspdm_sha384_new(void)
{
    return tiPoolNew(mSha384Pool, mSha384Used, sizeof(wc_Sha384), POOL_SHA384);
}

void libspdm_sha384_free(void *sha384_context)
{
    (void)tiPoolFree(mSha384Pool, sha384_context, mSha384Used, sizeof(wc_Sha384));
}

bool libspdm_sha384_init(void *sha384_context)
{
    if (sha384_context == NULL) {
        return false;
    }
    return wc_InitSha384((wc_Sha384 *)sha384_context) == 0;
}

bool libspdm_sha384_duplicate(const void *sha384_context, void *new_sha384_context)
{
    if (sha384_context == NULL || new_sha384_context == NULL) {
        return false;
    }
    return wc_Sha384Copy((wc_Sha384 *)sha384_context,
                         (wc_Sha384 *)new_sha384_context) == 0;
}

bool libspdm_sha384_update(void *sha384_context, const void *data, size_t data_size)
{
    if (sha384_context == NULL) {
        return false;
    }
    if (data_size == 0) {
        return true;
    }
    return wc_Sha384Update((wc_Sha384 *)sha384_context, (const byte *)data,
                           (word32)data_size) == 0;
}

bool libspdm_sha384_final(void *sha384_context, uint8_t *hash_value)
{
    if (sha384_context == NULL || hash_value == NULL) {
        return false;
    }
    return wc_Sha384Final((wc_Sha384 *)sha384_context, hash_value) == 0;
}

bool libspdm_sha384_hash_all(const void *data, size_t data_size, uint8_t *hash_value)
{
    wc_Sha384 ctx;
    if (hash_value == NULL) {
        return false;
    }
    if (wc_InitSha384(&ctx) != 0) {
        return false;
    }
    if (data_size != 0 &&
        wc_Sha384Update(&ctx, (const byte *)data, (word32)data_size) != 0) {
        return false;
    }
    return wc_Sha384Final(&ctx, hash_value) == 0;
}
#endif /* LIBSPDM_SHA384_SUPPORT */

/* ---- SHA-512 --------------------------------------------------------- */
#if LIBSPDM_SHA512_SUPPORT
void *libspdm_sha512_new(void)
{
    return tiPoolNew(mSha512Pool, mSha512Used, sizeof(wc_Sha512), POOL_SHA512);
}

void libspdm_sha512_free(void *sha512_context)
{
    (void)tiPoolFree(mSha512Pool, sha512_context, mSha512Used, sizeof(wc_Sha512));
}

bool libspdm_sha512_init(void *sha512_context)
{
    if (sha512_context == NULL) {
        return false;
    }
    return wc_InitSha512((wc_Sha512 *)sha512_context) == 0;
}

bool libspdm_sha512_duplicate(const void *sha512_context, void *new_sha512_context)
{
    if (sha512_context == NULL || new_sha512_context == NULL) {
        return false;
    }
    return wc_Sha512Copy((wc_Sha512 *)sha512_context,
                         (wc_Sha512 *)new_sha512_context) == 0;
}

bool libspdm_sha512_update(void *sha512_context, const void *data, size_t data_size)
{
    if (sha512_context == NULL) {
        return false;
    }
    if (data_size == 0) {
        return true;
    }
    return wc_Sha512Update((wc_Sha512 *)sha512_context, (const byte *)data,
                           (word32)data_size) == 0;
}

bool libspdm_sha512_final(void *sha512_context, uint8_t *hash_value)
{
    if (sha512_context == NULL || hash_value == NULL) {
        return false;
    }
    return wc_Sha512Final((wc_Sha512 *)sha512_context, hash_value) == 0;
}

bool libspdm_sha512_hash_all(const void *data, size_t data_size, uint8_t *hash_value)
{
    wc_Sha512 ctx;
    if (hash_value == NULL) {
        return false;
    }
    if (wc_InitSha512(&ctx) != 0) {
        return false;
    }
    if (data_size != 0 &&
        wc_Sha512Update(&ctx, (const byte *)data, (word32)data_size) != 0) {
        return false;
    }
    return wc_Sha512Final(&ctx, hash_value) == 0;
}
#endif /* LIBSPDM_SHA512_SUPPORT */

/* ---- SHA-3 ------------------------------------------------------------
 * wolfSSL 5.9.4 exposes ONLY size-specific SHA-3 entry points: there is no
 * wc_InitSha3(), wc_Sha3_Update(), wc_Sha3_Final() or wc_Sha3_Copy(). Each
 * digest size therefore gets its own wrapper, generated from one macro so the
 * three groups cannot drift apart.
 *
 * wc_Sha3 is used purely as the storage type for the pool; which variant a
 * slot belongs to is fixed by the wrapper that handed it out.
 */
#if defined(LIBSPDM_SHA3_256_SUPPORT) || defined(LIBSPDM_SHA3_384_SUPPORT) || \
    defined(LIBSPDM_SHA3_512_SUPPORT)

static void *sha3New(void)
{
    size_t i;
    for (i = 0; i < POOL_SHA3; i++) {
        if (mSha3Used[i] == 0) {
            mSha3Used[i] = 1;
            return &mSha3Pool[i];
        }
    }
    return NULL;
}

#define DEFINE_LIBSPDM_SHA3(BITS)                                            \
void *libspdm_sha3_##BITS##_new(void) { return sha3New(); }                   \
void libspdm_sha3_##BITS##_free(void *c)                                      \
{                                                                             \
    (void)tiPoolFree(mSha3Pool, c, mSha3Used, sizeof(wc_Sha3));               \
}                                                                             \
bool libspdm_sha3_##BITS##_init(void *c)                                      \
{                                                                             \
    if (c == NULL) { return false; }                                          \
    return wc_InitSha3_##BITS((wc_Sha3 *)c, NULL, INVALID_DEVID) == 0;        \
}                                                                             \
bool libspdm_sha3_##BITS##_duplicate(const void *s, void *d)                  \
{                                                                             \
    if (s == NULL || d == NULL) { return false; }                             \
    return wc_Sha3_##BITS##_Copy((wc_Sha3 *)s, (wc_Sha3 *)d) == 0;            \
}                                                                             \
bool libspdm_sha3_##BITS##_update(void *c, const void *d, size_t n)           \
{                                                                             \
    if (c == NULL) { return false; }                                          \
    if (n == 0)    { return true;  }                                          \
    return wc_Sha3_##BITS##_Update((wc_Sha3 *)c, (const byte *)d,             \
                                   (word32)n) == 0;                           \
}                                                                             \
bool libspdm_sha3_##BITS##_final(void *c, uint8_t *o)                         \
{                                                                             \
    if (c == NULL || o == NULL) { return false; }                             \
    return wc_Sha3_##BITS##_Final((wc_Sha3 *)c, o) == 0;                      \
}                                                                             \
bool libspdm_sha3_##BITS##_hash_all(const void *d, size_t n, uint8_t *o)      \
{                                                                             \
    wc_Sha3 ctx;                                                              \
    if (o == NULL) { return false; }                                          \
    if (wc_InitSha3_##BITS(&ctx, NULL, INVALID_DEVID) != 0) { return false; } \
    if (n != 0 &&                                                             \
        wc_Sha3_##BITS##_Update(&ctx, (const byte *)d, (word32)n) != 0) {     \
        return false;                                                         \
    }                                                                         \
    return wc_Sha3_##BITS##_Final(&ctx, o) == 0;                              \
}

#endif /* any SHA-3 */

#if LIBSPDM_SHA3_256_SUPPORT
DEFINE_LIBSPDM_SHA3(256)
#endif

#if LIBSPDM_SHA3_384_SUPPORT
DEFINE_LIBSPDM_SHA3(384)
#endif

#if LIBSPDM_SHA3_512_SUPPORT
DEFINE_LIBSPDM_SHA3(512)
#endif

#endif /* SPDM_CRYPTO_BACKEND_WOLFSSL */
