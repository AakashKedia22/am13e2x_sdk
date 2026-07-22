/*
 *  Copyright (C) 2025 Texas Instruments Incorporated
 *
 *  Redistribution and use in source and binary forms, with or without
 *  modification, are permitted provided that the following conditions
 *  are met:
 *
 *    Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 *    Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the
 *    distribution.
 *
 *    Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 *  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 *  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 *  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 *  A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 *  OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 *  SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 *  LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 *  DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 *  THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 *  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 *  OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * This example demonstrates DMA-based UART loopback using the HAL layer.
 *
 * Two UART instances are used:
 *   - TX instance (UC1): transmits data via DMA
 *   - RX instance (UC2): receives data via DMA
 *
 * The TX output is routed to the RX input through the on-chip SPGSS
 * (Signal-Path Generator Sub-System) loopback — no external jumper wires
 * are required.
 *
 * Sequence:
 *   1. Fill TX buffer with an incrementing pattern.
 *   2. Arm the RX DMA (non-blocking) so no bytes are missed.
 *   3. Start the TX DMA and wait for TX-complete callback.
 *   4. Wait for RX-complete callback.
 *   5. Compare TX and RX buffers byte-by-byte.
 *   6. Print "[SUMMARY] Example PASS !" or "[SUMMARY] Example FAIL !".
 *
 * All board-specific details (UART instances, DMA instance/channel, IRQ
 * numbers, loopback helpers) are isolated in app_cfg.h under the board
 * sub-directory.  main.c is never modified when adding a new board.
 */

/* STD includes */
#include <string.h>

/* SDK includes */
#include "Uart_Hal.h"
#include "arch_interrupt.h"
#include "device.h"
#include "log.h"

/* Board-specific configuration — resolved via compiler include path */
#include "app_cfg.h"

/* Syscfg-generated peripheral initialisation */
#include "ti_sdk_dl_config.h"

/* Example-level declarations shared with callbacks */
#include "main.h"

/* ========================================================================== */
/*                 Private Variable Declarations                              */
/* ========================================================================== */

Uart_Hal_InstanceType App_UartDma_TxInstance;
Uart_Hal_InstanceType App_UartDma_RxInstance;

static uint8 App_UartDma_TxBuffer[APP_UART_DMA_BUFFER_SIZE_BYTES];
static uint8 App_UartDma_RxBuffer[APP_UART_DMA_BUFFER_SIZE_BYTES];

volatile boolean App_UartDma_TxComplete;
volatile boolean App_UartDma_RxComplete;
volatile uint32  App_UartDma_BytesRx;

/* ========================================================================== */
/*                 Private Function Prototypes                                */
/* ========================================================================== */

static sint32 App_UartDma_Init(Uart_Hal_InstanceType *txInstancePtr, Uart_Hal_InstanceType *rxInstancePtr);
static sint32 App_UartDma_DeInit(Uart_Hal_InstanceType *txInstancePtr, Uart_Hal_InstanceType *rxInstancePtr);
static sint32 App_UartDma_StartReceive(Uart_Hal_InstanceType *instancePtr, uint8 *bufferPtr, uint32 sizeInBytes);
static sint32 App_UartDma_Transmit(Uart_Hal_InstanceType *instancePtr, const uint8 *bufferPtr, uint32 sizeInBytes);
static sint32 App_UartDma_WaitReceive(uint32 sizeInBytes);

void App_UartDma_TxUartIrqHandler(void);
void App_UartDma_RxUartIrqHandler(void);
void App_UartDma_DmaIrqHandler(void);

/* ========================================================================== */
/*                 Main Function                                              */
/* ========================================================================== */

int main(void)
{
    sint32  apiStatus;
    uint32  idx;
    boolean overallPass;

    Device_Init();
    SYSCFG_DL_init();

    overallPass = TRUE;

    do
    {
        apiStatus = App_UartDma_Init(&App_UartDma_TxInstance, &App_UartDma_RxInstance);
        if (APP_UART_DMA_FNX_PASS != apiStatus)
        {
            LOG("UART DMA Init fail\r\n");
            overallPass = FALSE;
            break;
        }

        /* Fill TX buffer with an incrementing pattern */
        for (idx = 0U; idx < APP_UART_DMA_BUFFER_SIZE_BYTES; idx++)
        {
            App_UartDma_TxBuffer[idx] = (uint8)(idx + 1U);
            App_UartDma_RxBuffer[idx] = 0U;
        }

        /* Arm RX DMA first (non-blocking) so no bytes are missed */
        apiStatus =
            App_UartDma_StartReceive(&App_UartDma_RxInstance, App_UartDma_RxBuffer, APP_UART_DMA_BUFFER_SIZE_BYTES);
        if (APP_UART_DMA_FNX_PASS != apiStatus)
        {
            LOG("UART DMA Rx start fail\r\n");
            overallPass = FALSE;
            break;
        }

        /* Transmit and wait for TX DMA to complete */
        apiStatus = App_UartDma_Transmit(&App_UartDma_TxInstance, App_UartDma_TxBuffer, APP_UART_DMA_BUFFER_SIZE_BYTES);
        if (APP_UART_DMA_FNX_PASS != apiStatus)
        {
            LOG("UART DMA Tx fail\r\n");
            overallPass = FALSE;
            break;
        }

        /* Wait for RX DMA to complete */
        apiStatus = App_UartDma_WaitReceive(APP_UART_DMA_BUFFER_SIZE_BYTES);
        if (APP_UART_DMA_FNX_PASS != apiStatus)
        {
            LOG("UART DMA Rx wait fail\r\n");
            overallPass = FALSE;
            break;
        }

        /* Verify received data matches transmitted data */
        if (0U != memcmp(App_UartDma_TxBuffer, App_UartDma_RxBuffer, APP_UART_DMA_BUFFER_SIZE_BYTES))
        {
            LOG("Mismatch in RX and TX data\r\n");
            overallPass = FALSE;
            break;
        }

        apiStatus = App_UartDma_DeInit(&App_UartDma_TxInstance, &App_UartDma_RxInstance);
        if (APP_UART_DMA_FNX_PASS != apiStatus)
        {
            LOG("UART DMA DeInit fail\r\n");
            overallPass = FALSE;
            break;
        }
    } while (0);

    if (TRUE == overallPass)
    {
        LOG("\r\n [SUMMARY] Example PASS !");
    }
    else
    {
        LOG("\r\n [SUMMARY] Example FAIL !");
    }

    return 0;
}

/* ========================================================================== */
/*                 Private Function Implementations                           */
/* ========================================================================== */

/*
 * Initialise both UART HAL instances for DMA operation and configure the
 * on-chip SPGSS loopback path (TX instance output → RX instance input).
 */
static sint32 App_UartDma_Init(Uart_Hal_InstanceType *txInstancePtr, Uart_Hal_InstanceType *rxInstancePtr)
{
    sint32                  retVal;
    sint32                  status;
    Uart_Hal_InitParamsType txParams;
    Uart_Hal_InitParamsType rxParams;

    Uart_Hal_InitParamsSetDefault(&txParams);
    txParams.HwRegsPtr     = APP_UART_DMA_TX_INSTANCE;
    txParams.BaudRateBps   = APP_UART_DMA_BAUDRATE_BPS;
    txParams.TxDmaInstance = APP_UART_DMA_DMA_INSTANCE;
    txParams.TxDmaChannel  = APP_UART_DMA_TX_DMA_CHANNEL;

    Uart_Hal_InitParamsSetDefault(&rxParams);
    rxParams.HwRegsPtr     = APP_UART_DMA_RX_INSTANCE;
    rxParams.BaudRateBps   = APP_UART_DMA_BAUDRATE_BPS;
    rxParams.RxDmaInstance = APP_UART_DMA_DMA_INSTANCE;
    rxParams.RxDmaChannel  = APP_UART_DMA_RX_DMA_CHANNEL;

    status  = Uart_Hal_Init(txInstancePtr, &txParams);
    status |= Uart_Hal_Init(rxInstancePtr, &rxParams);

    if (UART_HAL_ERROR_NONE == status)
    {
        /* Route TX instance output back to RX instance input via SPGSS */
        App_UartDma_LoopbackInit();

        /* DMA interrupt — shared by both TX and RX channels */
        Arch_Interrupt_Disable(APP_UART_DMA_DMA_IRQn);
        Arch_Interrupt_Clear(APP_UART_DMA_DMA_IRQn);
        Arch_Interrupt_RegisterHandler(APP_UART_DMA_DMA_IRQn, App_UartDma_DmaIrqHandler);
        Arch_Interrupt_Enable(APP_UART_DMA_DMA_IRQn);

        /* TX UART interrupt — needed for EOT_DONE in polling fallback */
        Arch_Interrupt_Disable(APP_UART_DMA_TX_IRQn);
        Arch_Interrupt_Clear(APP_UART_DMA_TX_IRQn);
        Arch_Interrupt_RegisterHandler(APP_UART_DMA_TX_IRQn, App_UartDma_TxUartIrqHandler);
        Arch_Interrupt_Enable(APP_UART_DMA_TX_IRQn);

        retVal = APP_UART_DMA_FNX_PASS;
    }
    else
    {
        retVal = APP_UART_DMA_FNX_FAIL;
    }

    return retVal;
}

/*
 * Disable interrupts, tear down the loopback path and de-initialise both
 * UART HAL instances.
 */
static sint32 App_UartDma_DeInit(Uart_Hal_InstanceType *txInstancePtr, Uart_Hal_InstanceType *rxInstancePtr)
{
    sint32 retVal;
    sint32 status;

    Arch_Interrupt_Disable(APP_UART_DMA_DMA_IRQn);
    Arch_Interrupt_Clear(APP_UART_DMA_DMA_IRQn);

    Arch_Interrupt_Disable(APP_UART_DMA_TX_IRQn);
    Arch_Interrupt_Clear(APP_UART_DMA_TX_IRQn);

    Arch_Interrupt_Disable(APP_UART_DMA_RX_IRQn);
    Arch_Interrupt_Clear(APP_UART_DMA_RX_IRQn);

    App_UartDma_LoopbackDeInit();

    status  = Uart_Hal_DeInit(txInstancePtr);
    status |= Uart_Hal_DeInit(rxInstancePtr);

    if (UART_HAL_ERROR_NONE == status)
    {
        retVal = APP_UART_DMA_FNX_PASS;
    }
    else
    {
        retVal = APP_UART_DMA_FNX_FAIL;
    }

    return retVal;
}

/*
 * Arm the DMA receive — non-blocking.  Returns immediately after configuring
 * the DMA channel; the caller must call App_UartDma_WaitReceive() later.
 */
static sint32 App_UartDma_StartReceive(Uart_Hal_InstanceType *instancePtr, uint8 *bufferPtr, uint32 sizeInBytes)
{
    sint32 retVal;
    sint32 status;

    App_UartDma_BytesRx    = 0U;
    App_UartDma_RxComplete = FALSE;

    status = Uart_Hal_RxDma(instancePtr, bufferPtr, sizeInBytes);

    if (UART_HAL_ERROR_NONE == status)
    {
        retVal = APP_UART_DMA_FNX_PASS;
    }
    else
    {
        retVal = APP_UART_DMA_FNX_FAIL;
    }

    return retVal;
}

/*
 * Start a DMA transmit and block until the TX-complete callback fires.
 */
static sint32 App_UartDma_Transmit(Uart_Hal_InstanceType *instancePtr, const uint8 *bufferPtr, uint32 sizeInBytes)
{
    sint32 retVal;
    sint32 status;

    App_UartDma_TxComplete = FALSE;

    /* Cast away const: the DMA engine reads the buffer but does not modify it */
    status = Uart_Hal_TxDma(instancePtr, (uint8 *)bufferPtr, sizeInBytes);

    if (UART_HAL_ERROR_NONE == status)
    {
        while (FALSE == App_UartDma_TxComplete)
        {
            /* Busy-wait for DMA TX completion callback */
        }
        retVal = APP_UART_DMA_FNX_PASS;
    }
    else
    {
        retVal = APP_UART_DMA_FNX_FAIL;
    }

    return retVal;
}

/*
 * Block until the full RX buffer has been received.
 * Must be called after App_UartDma_StartReceive() and App_UartDma_Transmit().
 * The RX callback may fire multiple times if the DMA channel size is smaller
 * than sizeInBytes, so we loop until BytesRx reaches the requested count.
 */
static sint32 App_UartDma_WaitReceive(uint32 sizeInBytes)
{
    sint32 retVal;
    sint32 status;

    status = UART_HAL_ERROR_NONE;

    do
    {
        while (FALSE == App_UartDma_RxComplete)
        {
            /* Busy-wait for DMA RX completion callback */
        }

        /* Snapshot BytesRx before clearing RxComplete to avoid a race:
         * clearing RxComplete re-opens the interrupt window; if the callback
         * fires between the clear and the Uart_Hal_RxDma call it would
         * increment BytesRx, causing the re-arm to use a stale offset. */
        uint32 bytesRxSnapshot = App_UartDma_BytesRx;

        if (bytesRxSnapshot < sizeInBytes)
        {
            /* More bytes expected — re-arm RX for the remainder */
            App_UartDma_RxComplete = FALSE;
            status                 = Uart_Hal_RxDma(&App_UartDma_RxInstance, &App_UartDma_RxBuffer[bytesRxSnapshot],
                                                    sizeInBytes - bytesRxSnapshot);
            if (UART_HAL_ERROR_NONE != status)
            {
                break;
            }
        }
    } while (App_UartDma_BytesRx < sizeInBytes);

    if (UART_HAL_ERROR_NONE == status)
    {
        retVal = APP_UART_DMA_FNX_PASS;
    }
    else
    {
        retVal = APP_UART_DMA_FNX_FAIL;
    }

    return retVal;
}

/* ========================================================================== */
/*                 Interrupt Handlers and Callbacks                           */
/* ========================================================================== */

void App_UartDma_TxUartIrqHandler(void)
{
    Uart_Hal_InterruptHandler(&App_UartDma_TxInstance);
}

void App_UartDma_RxUartIrqHandler(void)
{
    Uart_Hal_InterruptHandler(&App_UartDma_RxInstance);
}

void App_UartDma_DmaIrqHandler(void)
{
    Uart_Hal_DmaInterruptHandler(&App_UartDma_TxInstance);
    Uart_Hal_DmaInterruptHandler(&App_UartDma_RxInstance);
}

/*
 * TX-complete callback — called from interrupt context.
 * Only update the flag; do not call LOG here.
 */
void Uart_Hal_TxCompleteCallback(Uart_Hal_InstanceType *instancePtr, Uart_Hal_TxStatusType *statusPtr,
                                 void *userArgsPtr)
{
    (void)userArgsPtr;

    if (&App_UartDma_TxInstance == instancePtr)
    {
        App_UartDma_TxComplete = statusPtr->IsTxComplete;
    }
}

/*
 * RX-complete callback — called from interrupt context.
 * Accumulate the byte count; do not call LOG here.
 */
void Uart_Hal_RxCompleteCallback(Uart_Hal_InstanceType *instancePtr, Uart_Hal_RxStatusType *statusPtr,
                                 void *userArgsPtr)
{
    (void)userArgsPtr;

    if (&App_UartDma_RxInstance == instancePtr)
    {
        App_UartDma_BytesRx    += statusPtr->SizeInBytes - statusPtr->RemainingSizeInBytes;
        App_UartDma_RxComplete  = TRUE;
    }
}
