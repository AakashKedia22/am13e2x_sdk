/*
 * Copyright (c) 2025, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/* SDK includes */
#include "device.h"
#include "log.h"
/* Syscfg includes */
#include "ti_sdk_dl_config.h"

/* ========================================================================== */
/*                 Private Definitions and Macros                             */
/* ========================================================================== */

#define APP_AES_KEY_SIZE_BYTES   (32U) /* AES-256 = 32 bytes */
#define APP_AES_BLOCK_SIZE_BYTES (16U) /* AES block = 16 bytes */
#define APP_AES_IV_SIZE_BYTES    (16U) /* IV (Nonce + Counter) = 16 bytes */
#define APP_AES_NUM_BLOCKS       (5U)  /* Process 5 blocks = 80 bytes */
#define APP_AES_TOTAL_SIZE_BYTES (APP_AES_BLOCK_SIZE_BYTES * APP_AES_NUM_BLOCKS)

/* ========================================================================== */
/*                 Private Function Prototype                                 */
/* ========================================================================== */

static void App_Aes_Init(void);
static void App_Aes_DeInit(void);

static void App_Aes_ProcessBlocks(const uint8_t *keyPtr, DL_AES_KEY_SIZE keySize, uint8_t *ivPtr, uint8_t *inputPtr,
                                  uint8_t *outputPtr);

static void App_Aes_VerifyResults(const uint8_t *expectedPtr, const uint8_t *actualPtr, const char *operationName);

/* ========================================================================== */
/*                 Private Variable Declaration                               */
/* ========================================================================== */

/* NIST CAVP AES CTR test vectors (test ID #65) - 80 bytes */
static uint8_t App_Aes_Key[APP_AES_KEY_SIZE_BYTES] = {0x72, 0x88, 0x5f, 0xdb, 0x6e, 0x72, 0xd7, 0x3f, 0xeb, 0xff, 0xd0,
                                                      0xa2, 0x7c, 0xfa, 0x28, 0xf9, 0xe2, 0xcd, 0x0f, 0x6b, 0xf1, 0xc7,
                                                      0xf7, 0x1f, 0x55, 0x86, 0x18, 0xe2, 0xb2, 0xe7, 0x20, 0xfb};

/* IV for CTR mode (16 bytes): 12-byte nonce + 4-byte counter (initial value = 1, big-endian) */
static uint8_t App_Aes_Iv[APP_AES_IV_SIZE_BYTES] = {0x3b, 0x1a, 0x4b, 0xf1, 0xe5, 0x5b, 0xe5, 0x69,
                                                    0xea, 0x3a, 0xf1, 0xa4, 0x00, 0x00, 0x00, 0x01};

/* Plaintext buffer: 5 blocks (80 bytes) from NIST CAVP test vector */
static uint8_t App_Aes_Plaintext[APP_AES_TOTAL_SIZE_BYTES] = {
    0x60, 0xba, 0x97, 0x4b, 0xfc, 0xcb, 0xcc, 0x8b, 0x8e, 0x6f, 0x9c, 0x33, 0x39, 0xa0, 0x78, 0xfe,
    0x3d, 0x97, 0x50, 0x0a, 0x36, 0x52, 0x5f, 0x09, 0xd4, 0x5c, 0xa6, 0x3a, 0xfd, 0x65, 0xaf, 0x87,
    0x33, 0x09, 0x42, 0xf4, 0xf8, 0x66, 0x91, 0x33, 0xd8, 0x45, 0xbd, 0x50, 0xd1, 0xcc, 0x7b, 0xfc,
    0xc1, 0x15, 0x48, 0x61, 0x6f, 0x53, 0x04, 0xa3, 0xae, 0x8f, 0xb2, 0x8d, 0xff, 0xa4, 0xd0, 0x4c,
    0xc0, 0x6d, 0xff, 0xb5, 0x9c, 0x39, 0x14, 0x86, 0xf8, 0xc0, 0x5e, 0x3b, 0xf5, 0x0d, 0x99, 0x86};

/* Ciphertext buffer: 5 blocks (80 bytes) */
static uint8_t App_Aes_Ciphertext[APP_AES_TOTAL_SIZE_BYTES] = {0};

/* Decrypted plaintext buffer: 5 blocks (80 bytes) */
static uint8_t App_Aes_DecryptedPlaintext[APP_AES_TOTAL_SIZE_BYTES] = {0};

/* Expected ciphertext (golden data) from NIST CAVP test vector */
static const uint8_t App_Aes_GoldenData[APP_AES_TOTAL_SIZE_BYTES] = {
    0x0d, 0xad, 0x34, 0x34, 0x6f, 0xe7, 0x62, 0x35, 0x8d, 0x02, 0xc3, 0x26, 0x60, 0x13, 0xeb, 0xbb,
    0xb9, 0x1d, 0xdd, 0x8a, 0x87, 0x18, 0x86, 0xbf, 0x47, 0x91, 0xf1, 0xd4, 0x01, 0xa6, 0xd1, 0xb2,
    0xae, 0x6f, 0x2c, 0xf4, 0x5a, 0x78, 0x92, 0x5a, 0x35, 0x98, 0x3a, 0x89, 0x0a, 0x62, 0x78, 0x47,
    0x91, 0x92, 0xc7, 0xad, 0xeb, 0x98, 0xcc, 0xc2, 0xe0, 0x1f, 0x5c, 0x6a, 0x98, 0xa0, 0x7c, 0x28,
    0xbd, 0xbb, 0x77, 0x31, 0x30, 0xb9, 0x8e, 0xd0, 0x7e, 0xfd, 0xeb, 0x3e, 0xe6, 0xfc, 0x3d, 0xd9};

/* ========================================================================== */
/*                 Public Functions                                           */
/* ========================================================================== */

int main(void)
{
    /* Initialize peripheral and system configuration (syscfg configures AES) */
    App_Aes_Init();

    /* Encrypt all blocks using polling mode */
    App_Aes_ProcessBlocks(&App_Aes_Key[0], DL_AES_KEY_SIZE_256_BIT, &App_Aes_Iv[0], App_Aes_Plaintext,
                          App_Aes_Ciphertext);

    /* Verify encryption results */
    App_Aes_VerifyResults(App_Aes_GoldenData, App_Aes_Ciphertext, "Encryption");

    /*
     * CTR mode uses the same operation for encryption and decryption.
     * Running the same process on ciphertext will decrypt it back to plaintext.
     */
    App_Aes_ProcessBlocks(&App_Aes_Key[0], DL_AES_KEY_SIZE_256_BIT, &App_Aes_Iv[0], App_Aes_Ciphertext,
                          App_Aes_DecryptedPlaintext);

    /* Verify decryption results */
    App_Aes_VerifyResults(App_Aes_Plaintext, App_Aes_DecryptedPlaintext, "Decryption");

    /* Transfer completed, deinitialize gracefully and exit */
    App_Aes_DeInit();

    return 0;
}

/* ========================================================================== */
/*                 Private Functions                                          */
/* ========================================================================== */

static void App_Aes_Init(void)
{
    /* Initialize device and syscfg (syscfg configures AES for CTR mode) */
    Device_Init();
    SYSCFG_DL_init();
}

static void App_Aes_ProcessBlocks(const uint8_t *keyPtr, DL_AES_KEY_SIZE keySize, uint8_t *ivPtr, uint8_t *inputPtr,
                                  uint8_t *outputPtr)
{
    DL_AES_STATUS status;

    /* Set encryption direction (CTR mode uses encryption for both encrypt and decrypt) */
    DL_AES_setDirection(AES, DL_AES_DIR_ENCRYPT);

    /* Load the encryption key */
    status = DL_AES_setKey(AES, keyPtr, keySize);
    LOG_ASSERT(status == DL_AES_STATUS_SUCCESS, "Key load failed");

    /* Load the IV for CTR mode */
    status = DL_AES_loadInitializationVector(AES, ivPtr);
    LOG_ASSERT(status == DL_AES_STATUS_SUCCESS, "IV load failed");

    for (uint32_t block = 0U; block < APP_AES_NUM_BLOCKS; block++)
    {
        /* Wait for AES engine to be ready for input */
        while (!DL_AES_isInputReady(AES))
        {
            /* Poll until input is ready */
        }

        /* Load input block (plaintext for encrypt, ciphertext for decrypt) */
        uint8_t *blockInputPtr = &inputPtr[block * APP_AES_BLOCK_SIZE_BYTES];
        status                 = DL_AES_loadInputData(AES, blockInputPtr);
        LOG_ASSERT(status == DL_AES_STATUS_SUCCESS, "Failed to load input data for block %d", block);

        /* Wait for AES engine to complete processing */
        while (!DL_AES_isOutputReady(AES))
        {
            /* Poll until output is ready */
        }

        /* Read output block (ciphertext for encrypt, plaintext for decrypt) */
        uint8_t *blockOutputPtr = &outputPtr[block * APP_AES_BLOCK_SIZE_BYTES];
        status                  = DL_AES_readOutputData(AES, blockOutputPtr);
        LOG_ASSERT(status == DL_AES_STATUS_SUCCESS, "Failed to read output data for block %d", block);
    }
}

static void App_Aes_VerifyResults(const uint8_t *expectedPtr, const uint8_t *actualPtr, const char *operationName)
{
    bool passed = true;

    for (uint32_t i = 0U; i < APP_AES_TOTAL_SIZE_BYTES; i++)
    {
        if (expectedPtr[i] != actualPtr[i])
        {
            LOG("ERROR: %s mismatch at byte %d: expected 0x%02x, got 0x%02x\n", operationName, i, expectedPtr[i],
                actualPtr[i]);
            passed = false;
            break;
        }
    }

    /* Report results */
    if (passed)
    {
        LOG("AES CTR 256 %s: PASS\n", operationName);
    }
    else
    {
        LOG_ASSERT(false, "AES CTR %s verification failed", operationName);
    }
}

static void App_Aes_DeInit(void)
{
    /* Reset the AES engine */
    DL_AES_reset(AES);
}

/* ========================================================================== */
/*                 Test/Debug/Other Sections                                  */
/* ========================================================================== */
