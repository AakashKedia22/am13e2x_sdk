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

#define APP_AES_KEY_SIZE_BYTES   (32U) /* AES-256 uses 256-bit (32 byte) keys */
#define APP_AES_BLOCK_SIZE_BYTES (16U) /* AES always uses 128-bit (16 byte) blocks */

/* ========================================================================== */
/*                 Private Typedefs                                           */
/* ========================================================================== */

/* ========================================================================== */
/*                 Private Function Prototype                                 */
/* ========================================================================== */

static void App_Aes_Init(void);
static void App_Aes_DeInit(void);

static void App_Aes_LoadKey(void);
static void App_Aes_EncryptBlock(void);

static void App_Aes_VerifyResults(void);

/* ========================================================================== */
/*                 Private Variable Declaration                               */
/* ========================================================================== */

/* Test vectors for AES-256 ECB encryption */
static uint8_t App_Aes_Key[APP_AES_KEY_SIZE_BYTES] = {0x60, 0x3d, 0xeb, 0x10, 0x15, 0xca, 0x71, 0xbe, 0x2b, 0x73, 0xae,
                                                      0xf0, 0x85, 0x7d, 0x77, 0x81, 0x1f, 0x35, 0x2c, 0x07, 0x3b, 0x61,
                                                      0x08, 0xd7, 0x2d, 0x98, 0x10, 0xa3, 0x09, 0x14, 0xdf, 0xf4};

static uint8_t App_Aes_Plaintext[APP_AES_BLOCK_SIZE_BYTES] = {0x6b, 0xc1, 0xbe, 0xe2, 0x2e, 0x40, 0x9f, 0x96,
                                                              0xe9, 0x3d, 0x7e, 0x11, 0x73, 0x93, 0x17, 0x2a};

static uint8_t App_Aes_Ciphertext[APP_AES_BLOCK_SIZE_BYTES] = {0};

static const uint8_t App_Aes_GoldenData[APP_AES_BLOCK_SIZE_BYTES] = {0xf3, 0xee, 0xd1, 0xbd, 0xb5, 0xd2, 0xa0, 0x3c,
                                                                     0x06, 0x4b, 0x5a, 0x7e, 0x3d, 0xb1, 0x81, 0xf8};

/* ========================================================================== */
/*                 Public Functions                                           */
/* ========================================================================== */

int main(void)
{
    /* Initialize peripheral and system configuration */
    App_Aes_Init();

    /* Load the encryption key */
    App_Aes_LoadKey();

    /* Perform encryption */
    App_Aes_EncryptBlock();

    /* Verify results */
    App_Aes_VerifyResults();

    /* Transfer completed, deinitialize gracefully and exit */
    App_Aes_DeInit();

    return 0;
}

/* ========================================================================== */
/*                 Private Functions                                          */
/* ========================================================================== */

static void App_Aes_Init(void)
{
    /* Driverlib Example Initialization Code */
    Device_Init();
    SYSCFG_DL_init();
}

static void App_Aes_LoadKey(void)
{
    DL_AES_STATUS status;

    /*
     * Load the key to the AES engine. This must be done prior to setting up
     * the AES engine for ECB encryption
     */
    status = DL_AES_setKey(AES, &App_Aes_Key[0], DL_AES_KEY_SIZE_256_BIT);

    LOG_ASSERT(status == DL_AES_STATUS_SUCCESS, "Key load failed");
}

static void App_Aes_EncryptBlock(void)
{
    DL_AES_STATUS status;

    /* Wait for engine to be ready for input */
    while (!DL_AES_isInputReady(AES))
    {
        ;
    }

    /* Load plaintext into engine */
    status = DL_AES_loadInputData(AES, &App_Aes_Plaintext[0]);

    LOG_ASSERT(status == DL_AES_STATUS_SUCCESS, "Load input data failed");

    /* Wait for engine to complete operation */
    while (!DL_AES_isOutputReady(AES))
    {
        ;
    }

    /* Get encrypted result */
    status = DL_AES_readOutputData(AES, &App_Aes_Ciphertext[0]);

    LOG_ASSERT(status == DL_AES_STATUS_SUCCESS, "Read output data failed");
}

static void App_Aes_VerifyResults(void)
{
    bool passed = true;

    /* Compare ciphertext to golden data */
    for (uint32_t i = 0U; i < APP_AES_BLOCK_SIZE_BYTES; i++)
    {
        if (App_Aes_GoldenData[i] != App_Aes_Ciphertext[i])
        {
            /* Data verification failed - report and break */
            LOG("ERROR: Ciphertext mismatch at byte %d: expected 0x%02x, got 0x%02x\n", i, App_Aes_GoldenData[i],
                App_Aes_Ciphertext[i]);
            passed = false;
            break;
        }
    }

    if (passed)
    {
        LOG("AES ECB 256 ENCRYPT : EXAMPLE PASS \n");
    }
    else
    {
        LOG("AES ECB 256 ENCRYPT : EXAMPLE FAIL \n");
    }
}

static void App_Aes_DeInit(void)
{
    /* Reset and Disable the AES engine */
    DL_AES_reset(AES);
}

/* ========================================================================== */
/*                 Private Callback Handlers                                  */
/* ========================================================================== */

/* No interrupts used in polled mode */

/* ========================================================================== */
/*                 Test/Debug/Other Sections                                  */
/* ========================================================================== */
