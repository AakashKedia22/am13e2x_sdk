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

/**
 * \file app_log_uart_cfg.h
 * \brief Board-specific configuration for HAL UART LOG example
 *
 * This file contains board-specific configuration for the AM13E230X LaunchPad.
 * Hardware Setup:
 *   - UART TX: PA0 (UC1)
 *   - UART RX: PA1 (UC1)
 *   - These pins are connected to the on-board UART-USB converter
 *   - Terminal settings: 115200 baud, 8N1
 */

#ifndef APP_LOG_UART_CFG_H
#define APP_LOG_UART_CFG_H

#include "dl_unicomm.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================== */
/*                 Public Definitions and Macros                              */
/* ========================================================================== */

/** \brief UART instance pointer for LOG output (UC1 on AM13E230X LaunchPad) */
#define APP_LOG_UART_INSTANCE UC1_INST_PTR

/** \brief UART baudrate for LOG output in bits per second */
#define APP_LOG_UART_BAUDRATE_BPS (115200U)

/** \brief UART input clock frequency in Hz (BUSCLK = 100 MHz) */
#define APP_LOG_UART_INPUT_CLOCK_HZ SEMIMCLK_FREQ_HZ

/* ========================================================================== */
/*                 Public Functions                                           */
/* ========================================================================== */

/**
 * \brief Initialize board-specific GPIO pins for UART
 *
 * This function configures the GPIO pins for UART TX and RX.
 * On AM13E230X LaunchPad, PA0 (TX) and PA1 (RX) are connected to
 * the on-board UART-USB converter.
 */
void App_Log_Uart_PinInit(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_LOG_UART_CFG_H */
