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
   This example shows a basic usage of UART.
   UART transmission has been done using polling mode
   and UART recieve has been done using interrupt
   mode. Functions here are made such that they
   can be copy-paste into the user application.
*/

/* STD includes */
#include <string.h>

/* SDK includes */
#include "Uart_Hal.h"
#include "arch_interrupt.h"
#include "device.h"
#include "log.h"

/* Device specific configuration */
#include "app_cfg.h"

/* Syscfg includes */
#include "ti_sdk_dl_config.h"

/* ========================================================================== */
/*                 Private Definitions and Macros                             */
/* ========================================================================== */

#define APP_UART_READ_STRING_MAX_BYTES (100U)
#define APP_UART_BAUDRATE_BPS          (9600U)
#define APP_UART_FNX_FAIL              (0U)
#define APP_UART_FNX_PASS              (1U)

/* ========================================================================== */
/*                 Private Variable Declarations                              */
/* ========================================================================== */

Uart_Hal_InstanceType App_Uart_TxInstance;
Uart_Hal_InstanceType App_Uart_RxInstance;
volatile bool         App_Uart_IsRxDone;
volatile uint32       App_Uart_RxError;

/* ========================================================================== */
/*                 Private Function Prototypes                                */
/* ========================================================================== */

static sint32 App_Uart_Init(Uart_Hal_InstanceType *txInstancePtr, Uart_Hal_InstanceType *rxInstancePtr);
static sint32 App_Uart_DeInit(Uart_Hal_InstanceType *txInstancePtr, Uart_Hal_InstanceType *rxInstancePtr);
static sint32 App_Uart_SendString(Uart_Hal_InstanceType *instancePtr, const char *txString, uint16 sizeBytes);
static sint32 App_Uart_ReadString(Uart_Hal_InstanceType *instancePtr, char *rxString, uint16 sizeBytes);

/* ========================================================================== */
/*                 Main Function                                              */
/* ========================================================================== */

int main(void)
{
    volatile sint32 apiStatus;
    const char      txString[] = "Hello World !";
    char            rxString[APP_UART_READ_STRING_MAX_BYTES];

    Device_Init();

    /*Initialize SYSCTL and Flash*/

    SYSCFG_DL_init();

    bool overallPass = true;
    do
    {
        apiStatus = App_Uart_Init(&App_Uart_TxInstance, &App_Uart_RxInstance);
        if (APP_UART_FNX_PASS != apiStatus)
        {
            LOG("UART Config fail\r\n");
            overallPass = false;
            break;
        }

        apiStatus = App_Uart_SendString(&App_Uart_TxInstance, txString, strlen(txString) + 1);
        if (APP_UART_FNX_PASS != apiStatus)
        {
            LOG("UART Tx fail\r\n");
            overallPass = false;
            break;
        }

        apiStatus = App_Uart_ReadString(&App_Uart_RxInstance, rxString, strlen(txString) + 1);
        if (APP_UART_FNX_PASS != apiStatus)
        {
            LOG("UART Rx fail\r\n");
            overallPass = false;
            break;
        }

        apiStatus = App_Uart_DeInit(&App_Uart_TxInstance, &App_Uart_RxInstance);
        if (APP_UART_FNX_PASS != apiStatus)
        {
            LOG("UART Deinit fail\r\n");
            overallPass = false;
            break;
        }

        /*
            in case complete string is not recieved completely
            then in case to make strcmp correctly work add
            NULL character anyway.
        */
        rxString[strlen(txString)] = '\0';

        if (0 != App_Uart_RxError)
        {
            LOG("Rx Error\r\n");
            overallPass = false;
            break;
        }

        if (0 != strcmp(rxString, txString))
        {
            LOG("Mismatch in RX and TX data \r\n");
            overallPass = false;
            break;
        }
    } while (0);

    if (overallPass)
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

static sint32 App_Uart_Init(Uart_Hal_InstanceType *txInstancePtr, Uart_Hal_InstanceType *rxInstancePtr)
{
    sint32                  retVal;
    sint32                  status;
    Uart_Hal_InitParamsType txInitParams;
    Uart_Hal_InitParamsType rxInitParams;

    Uart_Hal_InitParamsSetDefault(&txInitParams);
    Uart_Hal_InitParamsSetDefault(&rxInitParams);
    txInitParams.BaudRateBps  = APP_UART_BAUDRATE_BPS;
    rxInitParams.BaudRateBps  = APP_UART_BAUDRATE_BPS;
    txInitParams.HwRegsPtr    = APP_UART_TX_INSTANCE;
    rxInitParams.HwRegsPtr    = APP_UART_RX_INSTANCE;
    status                    = Uart_Hal_Init(txInstancePtr, &txInitParams);
    status                   |= Uart_Hal_Init(rxInstancePtr, &rxInitParams);

    if (UART_HAL_ERROR_NONE == status)
    {
        /*
            to make this example self-contained
            2 instances have been configured in
            loopback mode using App_Uart_ExternalLoopbackInit.
            this function can be removed and
            external jumper-wires can be added
            as well.
         */
        App_Uart_ExternalLoopbackInit();

        /* enable interrupts for RX uart instance */
        Arch_Interrupt_Disable(APP_UART_RX_IRQ);
        Arch_Interrupt_Clear(APP_UART_RX_IRQ);
        Arch_Interrupt_Enable(APP_UART_RX_IRQ);
        retVal = APP_UART_FNX_PASS;
    }
    else
    {
        retVal = APP_UART_FNX_FAIL;
    }

    return retVal;
}

static sint32 App_Uart_DeInit(Uart_Hal_InstanceType *txInstancePtr, Uart_Hal_InstanceType *rxInstancePtr)
{
    sint32 retVal;
    sint32 status;

    Arch_Interrupt_Disable(APP_UART_RX_IRQ);
    Arch_Interrupt_Clear(APP_UART_RX_IRQ);

    App_Uart_ExternalLoopbackDeInit();

    status  = Uart_Hal_DeInit(txInstancePtr);
    status |= Uart_Hal_DeInit(rxInstancePtr);

    if (UART_HAL_ERROR_NONE == status)
    {
        retVal = APP_UART_FNX_PASS;
    }
    else
    {
        retVal = APP_UART_FNX_FAIL;
    }

    return retVal;
}

static sint32 App_Uart_SendString(Uart_Hal_InstanceType *instancePtr, const char *txString, uint16 sizeBytes)
{
    sint32                retVal;
    sint32                apiStatus;
    Uart_Hal_TxStatusType txStatus;

    /* Initialize txStatus to known values */
    txStatus.IsTxComplete  = FALSE;
    txStatus.ErrorCodeMask = 0U;

    retVal = APP_UART_FNX_PASS;

    apiStatus = Uart_Hal_TxPolling(instancePtr, (uint8 *)txString, sizeBytes);
    if (UART_HAL_ERROR_NONE == apiStatus)
    {
        do
        {
            apiStatus = Uart_Hal_TxContinuePolling(instancePtr, &txStatus);
        } while ((UART_HAL_ERROR_NONE == apiStatus) && (!txStatus.IsTxComplete) && (txStatus.ErrorCodeMask == 0U));
    }

    if ((txStatus.ErrorCodeMask != 0U) || (UART_HAL_ERROR_NONE != apiStatus))
    {
        retVal = APP_UART_FNX_FAIL;
    }

    return retVal;
}

static sint32 App_Uart_ReadString(Uart_Hal_InstanceType *instancePtr, char *rxString, uint16 sizeBytes)
{
    sint32 status;
    sint32 retVal;

    App_Uart_IsRxDone = false;
    App_Uart_RxError  = 0x0;
    status            = Uart_Hal_RxInterrupt(instancePtr, (uint8 *)rxString, sizeBytes);

    if (UART_HAL_ERROR_NONE == status)
    {
        while ((false == App_Uart_IsRxDone) && (0x0 == App_Uart_RxError))
            ;
        retVal = APP_UART_FNX_PASS;
    }
    else
    {
        retVal = APP_UART_FNX_FAIL;
    }

    return retVal;
}

/* ========================================================================== */
/*                 Interrupt Handlers and Callbacks                           */
/* ========================================================================== */

void App_Uart_RxIRQHandler()
{
    Uart_Hal_InterruptHandler(&App_Uart_RxInstance);
}

void Uart_Hal_TxCompleteCallback(Uart_Hal_InstanceType *instancePtr, Uart_Hal_TxStatusType *statusPtr,
                                 void *userArgsPtr)
{
}

void Uart_Hal_RxCompleteCallback(Uart_Hal_InstanceType *instancePtr, Uart_Hal_RxStatusType *statusPtr,
                                 void *userArgsPtr)
{
    if ((&App_Uart_RxInstance == instancePtr) && statusPtr->IsRxComplete)
    {
        if (statusPtr->ErrorCodeMask == 0)
        {
            App_Uart_IsRxDone = true;
        }
        else
        {
            App_Uart_RxError = statusPtr->ErrorCodeMask;
        }
    }
}
