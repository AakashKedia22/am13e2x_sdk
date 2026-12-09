/* spdm_aead.c — libspdm cryptolib AEAD backend over TF-PSA-Crypto 1.3.0
 *
 * AES-GCM only, matching the wolfSSL hook.
 *
 * PSA's AEAD takes an imported key object rather than raw key bytes, so each
 * call imports, uses, and destroys a transient key. That is the price of PSA's
 * key-object model; there is no way to pass raw bytes to psa_aead_encrypt().
 *
 * The output buffer is expected to be data_in_size + tag_size, which is PSA's
 * single-buffer convention. libspdm passes separate buffers, so the tag is
 * split back out into tag_out afterwards.
 */

#include "spdm_crypto_config.h"

#if defined(SPDM_CRYPTO_BACKEND_TFPSA)

#include <hal/base.h>
#include <hal/library/cryptlib/cryptlib_aead.h>
#include <psa/crypto.h>
#include <string.h>

#if LIBSPDM_AEAD_GCM_SUPPORT

#ifndef LIBSPDM_MAX_AEAD_TAG_SIZE
#define LIBSPDM_MAX_AEAD_TAG_SIZE 16
#endif
#ifndef LIBSPDM_MAX_AEAD_BLOCK_SIZE
#define LIBSPDM_MAX_AEAD_BLOCK_SIZE 1456
#endif

static bool tiPsaReadyFlag;
static uint8_t mScratch[LIBSPDM_MAX_AEAD_BLOCK_SIZE + LIBSPDM_MAX_AEAD_TAG_SIZE];

static void tiPsaEnsureInit(void)
{
    if (!tiPsaReadyFlag) {
        (void)psa_crypto_init();
        tiPsaReadyFlag = true;
    }
}

static bool tiImportAesKey(const uint8_t *key, size_t keySize,
                           psa_key_usage_t usage, mbedtls_svc_key_id_t *out)
{
    psa_key_attributes_t attr;
    psa_status_t st;

    attr = psa_key_attributes_init();
    psa_set_key_type(&attr, PSA_KEY_TYPE_AES);
    psa_set_key_bits(&attr, (size_t)(keySize * 8));
    psa_set_key_usage_flags(&attr, usage);
    psa_set_key_algorithm(&attr, PSA_ALG_GCM);

    st = psa_import_key(&attr, key, keySize, out);
    psa_reset_key_attributes(&attr);
    return st == PSA_SUCCESS;
}

bool libspdm_aead_aes_gcm_encrypt(const uint8_t *key, size_t key_size,
                                  const uint8_t *iv, size_t iv_size,
                                  const uint8_t *a_data, size_t a_data_size,
                                  const uint8_t *data_in, size_t data_in_size,
                                  uint8_t *tag_out, size_t tag_size,
                                  uint8_t *data_out, size_t *data_out_size)
{
    mbedtls_svc_key_id_t kid;
    psa_status_t st;
    size_t outLen = 0;
    bool ok = false;

    if (key == NULL || iv == NULL || tag_out == NULL || data_out == NULL ||
        data_out_size == NULL) {
        return false;
    }
    if ((key_size != 16 && key_size != 24 && key_size != 32) || tag_size == 0) {
        return false;
    }
    if (data_in_size + tag_size > sizeof(mScratch)) {
        return false;      /* would overflow the scratch buffer */
    }

    tiPsaEnsureInit();
    if (!tiImportAesKey(key, key_size, PSA_KEY_USAGE_ENCRYPT, &kid)) {
        return false;
    }

    st = psa_aead_encrypt(kid, PSA_ALG_GCM,
                          iv, iv_size,
                          a_data, a_data_size,
                          data_in, data_in_size,
                          mScratch, sizeof(mScratch), &outLen);
    (void)psa_destroy_key(kid);

    if (st != PSA_SUCCESS || outLen != data_in_size + tag_size) {
        return false;
    }

    memcpy(data_out, mScratch, data_in_size);
    memcpy(tag_out, mScratch + data_in_size, tag_size);
    *data_out_size = data_in_size;
    ok = true;
    return ok;
}

bool libspdm_aead_aes_gcm_decrypt(const uint8_t *key, size_t key_size,
                                  const uint8_t *iv, size_t iv_size,
                                  const uint8_t *a_data, size_t a_data_size,
                                  const uint8_t *data_in, size_t data_in_size,
                                  const uint8_t *tag, size_t tag_size,
                                  uint8_t *data_out, size_t *data_out_size)
{
    mbedtls_svc_key_id_t kid;
    psa_status_t st;
    size_t outLen = 0;
    bool ok = false;

    if (key == NULL || iv == NULL || tag == NULL || data_out == NULL ||
        data_out_size == NULL) {
        return false;
    }
    if ((key_size != 16 && key_size != 24 && key_size != 32) || tag_size == 0) {
        return false;
    }
    if (data_in_size + tag_size > sizeof(mScratch)) {
        return false;
    }

    tiPsaEnsureInit();
    if (!tiImportAesKey(key, key_size, PSA_KEY_USAGE_DECRYPT, &kid)) {
        return false;
    }

    /* PSA expects ciphertext || tag in one buffer. */
    memcpy(mScratch, data_in, data_in_size);
    memcpy(mScratch + data_in_size, tag, tag_size);

    st = psa_aead_decrypt(kid, PSA_ALG_GCM,
                          iv, iv_size,
                          a_data, a_data_size,
                          mScratch, data_in_size + tag_size,
                          mScratch, sizeof(mScratch), &outLen);
    (void)psa_destroy_key(kid);

    if (st != PSA_SUCCESS) {
        /* Tag mismatch: never hand back plaintext. */
        if (data_in_size > 0) {
            memset(data_out, 0, data_in_size);
        }
        return false;
    }

    memcpy(data_out, mScratch, outLen);
    *data_out_size = outLen;
    ok = true;
    return ok;
}

#endif /* LIBSPDM_AEAD_GCM_SUPPORT */

#endif /* SPDM_CRYPTO_BACKEND_TFPSA */
