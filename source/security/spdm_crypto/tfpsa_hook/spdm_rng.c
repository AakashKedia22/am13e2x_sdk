/* spdm_rng.c — libspdm cryptolib RNG backend over TF-PSA-Crypto 1.3.0
 *
 * psa_generate_random() draws from the PSA entropy source and DRBG. Unlike
 * wolfSSL there is no context to hold or seed: PSA initialises its own
 * entropy pool on first use via psa_crypto_init().
 */

#include "spdm_crypto_config.h"

#if defined(SPDM_CRYPTO_BACKEND_TFPSA)

#include <hal/base.h>
#include <hal/library/cryptlib/cryptlib_rng.h>
#include <psa/crypto.h>
#include <stddef.h>

static bool mPsaReady;

static bool tiPsaEnsure(void)
{
    if (!mPsaReady) {
        if (psa_crypto_init() != PSA_SUCCESS) {
            return false;
        }
        mPsaReady = true;
    }
    return true;
}

bool libspdm_random_bytes(uint8_t *output, size_t size)
{
    if (output == NULL) {
        return false;
    }
    if (size == 0) {
        return true;
    }
    if (!tiPsaEnsure()) {
        return false;
    }
    return psa_generate_random(output, size) == PSA_SUCCESS;
}

#endif /* SPDM_CRYPTO_BACKEND_TFPSA */
