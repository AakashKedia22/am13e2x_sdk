/* spdm_aead.c — libspdm cryptolib AEAD backend over wolfSSL/wolfCrypt
 *
 * AES-GCM only. Chacha20-Poly1305 and SM4-GCM are not compiled into this
 * profile, so they are absent by design rather than stubbed.
 *
 * SPDM 1.2 over AEAD uses GCM with 16-byte tags; anything else is rejected
 * rather than silently truncated, since a short tag weakens authentication.
 */

#include "spdm_crypto_config.h"

#if defined(SPDM_CRYPTO_BACKEND_WOLFSSL)

#include <hal/base.h>
#include <hal/library/cryptlib/cryptlib_aead.h>
#include <wolfssl/wolfcrypt/aes.h>
#include <string.h>

#if LIBSPDM_AEAD_GCM_SUPPORT

/* SPDM permits 128/192/256-bit AES keys. */
static bool tiAesKeyOk(size_t keySize)
{
    return keySize == 16 || keySize == 24 || keySize == 32;
}

bool libspdm_aead_aes_gcm_encrypt(const uint8_t *key, size_t key_size,
                                  const uint8_t *iv, size_t iv_size,
                                  const uint8_t *a_data, size_t a_data_size,
                                  const uint8_t *data_in, size_t data_in_size,
                                  uint8_t *tag_out, size_t tag_size,
                                  uint8_t *data_out, size_t *data_out_size)
{
    Aes aes;
    int ret;

    if (key == NULL || iv == NULL || tag_out == NULL || data_out == NULL ||
        data_out_size == NULL) {
        return false;
    }
    if (!tiAesKeyOk(key_size) || tag_size == 0) {
        return false;
    }
    if (data_in_size > 0 && (data_in == NULL)) {
        return false;
    }
    if (a_data_size > 0 && (a_data == NULL)) {
        return false;
    }

    if (wc_AesInit(&aes, NULL, INVALID_DEVID) != 0) {
        return false;
    }
    if (wc_AesGcmSetKey(&aes, key, (word32)key_size) != 0) {
        wc_AesFree(&aes);
        return false;
    }

    ret = wc_AesGcmEncrypt(&aes, data_out, data_in, (word32)data_in_size,
                           iv, (word32)iv_size,
                           tag_out, (word32)tag_size,
                           a_data, (word32)a_data_size);
    wc_AesFree(&aes);

    if (ret != 0) {
        return false;
    }
    *data_out_size = data_in_size;
    return true;
}

bool libspdm_aead_aes_gcm_decrypt(const uint8_t *key, size_t key_size,
                                  const uint8_t *iv, size_t iv_size,
                                  const uint8_t *a_data, size_t a_data_size,
                                  const uint8_t *data_in, size_t data_in_size,
                                  const uint8_t *tag, size_t tag_size,
                                  uint8_t *data_out, size_t *data_out_size)
{
    Aes aes;
    int ret;

    if (key == NULL || iv == NULL || tag == NULL || data_out == NULL ||
        data_out_size == NULL) {
        return false;
    }
    if (!tiAesKeyOk(key_size) || tag_size == 0) {
        return false;
    }
    if (data_in_size > 0 && (data_in == NULL)) {
        return false;
    }
    if (a_data_size > 0 && (a_data == NULL)) {
        return false;
    }

    if (wc_AesInit(&aes, NULL, INVALID_DEVID) != 0) {
        return false;
    }
    if (wc_AesGcmSetKey(&aes, key, (word32)key_size) != 0) {
        wc_AesFree(&aes);
        return false;
    }

    /* A failed tag check is a hard failure: never report plaintext. */
    ret = wc_AesGcmDecrypt(&aes, data_out, data_in, (word32)data_in_size,
                           iv, (word32)iv_size,
                           tag, (word32)tag_size,
                           a_data, (word32)a_data_size);
    wc_AesFree(&aes);

    if (ret != 0) {
        if (data_in_size > 0) {
            memset(data_out, 0, data_in_size);
        }
        return false;
    }
    *data_out_size = data_in_size;
    return true;
}

#endif /* LIBSPDM_AEAD_GCM_SUPPORT */

#endif /* SPDM_CRYPTO_BACKEND_WOLFSSL */
