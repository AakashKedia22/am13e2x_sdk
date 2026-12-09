/* spdm_rng.c — libspdm cryptolib RNG backend over wolfSSL/wolfCrypt
 *
 * One WC_RNG instance, initialised lazily on first use. Seed entropy comes from
 * wolfEntropy (HAVE_ENTROPY_MEMUSE) via the application-provided
 * wolfssl_am13e2_rng_seed() hook, because this part has no TRNG block.
 *
 * Thread model: SINGLE_THREADED in user_settings.h, so no lock here. If that
 * ever changes, this function is the single place needing a mutex.
 */

#include "spdm_crypto_config.h"

#if defined(SPDM_CRYPTO_BACKEND_WOLFSSL)

#include <hal/base.h>
#include <hal/library/cryptlib/cryptlib_rng.h>
#include <wolfssl/wolfcrypt/random.h>
#include "spdm_backend_internal.h"
#include <stddef.h>

static WC_RNG mRng;
static int    mRngReady;   /* 0 = not yet, 1 = ready, -1 = failed */

static bool tiRngEnsure(void)
{
    if (mRngReady == 1) {
        return true;
    }
    if (mRngReady == -1) {
        return false;      /* do not retry a failed init on every call */
    }
    if (wc_InitRng(&mRng) != 0) {
        mRngReady = -1;
        return false;
    }
    mRngReady = 1;
    return true;
}

WC_RNG *spdm_wolfssl_rng(void)
{
    return tiRngEnsure() ? &mRng : NULL;
}

bool libspdm_random_bytes(uint8_t *output, size_t size)
{
    if (output == NULL) {
        return false;
    }
    if (size == 0) {
        return true;
    }
    if (!tiRngEnsure()) {
        return false;
    }
    return wc_RNG_GenerateBlock(&mRng, output, (word32)size) == 0;
}

#endif /* SPDM_CRYPTO_BACKEND_WOLFSSL */
