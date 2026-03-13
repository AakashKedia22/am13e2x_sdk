/*
 * Copyright (c) 2021 Texas Instruments Incorporated - http://www.ti.com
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
 *
 */

/**
 * \file hal_obj.h
 * \brief Hardware Abstraction Layer (HAL) object definitions
 *
 * \defgroup HAL_OBJ HAL Object Definitions
 * \brief Structures and types for HAL peripheral configuration
 * @{
 */

#ifndef HAL_OBJ_H
#define HAL_OBJ_H

//*****************************************************************************
//
// If building with a C++ compiler, make all of the definitions in this header
// have a C binding.
//
//*****************************************************************************
#ifdef __cplusplus
extern "C" {
#endif

/* modules */
#include "hal_data.h"
#include "soc.h"

/**
 * \brief Maximum DAC value (12-bit resolution)
 */
#define DAC_MAX_VALUE 4095U

/**
 * \brief ADC interrupt number type
 * \note Placeholder type for M33 compatibility
 */
typedef uint16_t ADC_IntNumber;

/**
 * \brief ADC post-processing block number type
 * \note Placeholder type for M33 compatibility
 */
typedef uint16_t ADC_PPBNumber;

/**
 * \brief ADC start-of-conversion number type
 * \note Placeholder type for M33 compatibility
 */
typedef uint16_t ADC_SOCNumber;

/**
 * \brief ECAP events type
 * \note Placeholder type for M33 compatibility
 */
typedef uint16_t ECAP_Events;

/**
 * \brief Enumeration for supported evaluation kit boards
 */
typedef enum
{
    BOARD_BSXL8323RS_REVA  = 0, /**< \brief BOOSTXL_8323RS board */
    BOARD_BSXL8323RH_REVB  = 1, /**< \brief BOOSTXL_8323RH board */
    BOARD_BSXL8353RS_REVA  = 2, /**< \brief BOOSTXL_8353RS board */
    BOARD_BSXL3PHGAN_REVA  = 3, /**< \brief BOOSTXL_3PHGAN board */
    BOARD_HVMTRPFC_REV1P1  = 4, /**< \brief HVMTRPFC_REV1P1 board */
    BOARD_BSXL8316RT_REVA  = 5, /**< \brief BOOSTXL_8316RT board */
    BOARD_DRV8329AEVM_REVA = 6  /**< \brief BOOSTXL-DRV8329 board */
} Board_Kit_e;

/**
 * \brief Enumeration for current sensing types
 */
typedef enum
{
    CURSEN_TYPE_SINGLE_SHUNT = 0, /**< \brief Single shunt current sensing */
    CURSEN_TYPE_THREE_SHUNT  = 1, /**< \brief Three shunt current sensing */
    CURSEN_TYPE_INLINE_SHUNT = 2, /**< \brief Inline shunt with isolated amplifier */
    CURSEN_TYPE_INLINE_HALL  = 3, /**< \brief Hall effect current sensor */
    CURSEN_TYPE_INLINE_SDFM  = 4  /**< \brief Inline shunt with SDFM */
} CURRENTSEN_Type_e;

/**
 * \brief Enumeration for comparator types
 */
typedef enum
{
    COMP_LOW    = 0, /**< \brief Low comparator of instance */
    COMP_HIGH   = 1, /**< \brief High comparator of instance */
    COMP_WINDOW = 2  /**< \brief Window comparator mode */
} COMP_Type_e;

/**
 * \brief Interrupt configuration structure
 */
typedef struct _HAL_INT_Config_t_
{
    uint32_t      intPeripheralBase; /**< \brief Peripheral base address for interrupt */
    ADC_IntNumber intPeripheralNum;  /**< \brief Peripheral interrupt number */
    IRQn_Type     intNVICNum;        /**< \brief NVIC interrupt number */
} HAL_INT_Config_t;

/**
 * \brief PWM configuration structure
 *
 * Contains all PWM-related configuration including trigger sources
 * for both single-shunt and three-shunt current sensing.
 */
typedef struct _HAL_PWM_Config_t_
{
    uint32_t pwmHandle;                    /**< \brief PWM peripheral handle */
    uint32_t pwmTrigHandle;                /**< \brief PWM trigger handle for single shunt */
    uint16_t pwmPeriod;                    /**< \brief PWM period value */
    uint16_t numPWMTicksPerISRTick;        /**< \brief PWM ticks per ISR tick */
    uint16_t MotorStoptripInputXBARSource; /**< \brief Motor stop trip XBAR source */
    uint32_t overCurrentTZSouce;           /**< \brief Over-current trip zone source */
    uint32_t GateDriverFaultTZSource;      /**< \brief Gate driver fault trip zone source */
    uint32_t MotorStopTZSource;            /**< \brief Motor stop trip zone source */

    /* Triggers for Three Shunt */
    uint16_t adcTrigPWMSource; /**< \brief ADC trigger PWM source */

    /* Triggers for Single Shunt */
    uint16_t adcTrigPWMUpCountASource;   /**< \brief ADC trigger up-count A source */
    uint16_t adcTrigPWMUpCountBSource;   /**< \brief ADC trigger up-count B source */
    uint16_t adcTrigPWMDownCountASource; /**< \brief ADC trigger down-count A source */
    uint16_t adcTrigPWMDownCountBSource; /**< \brief ADC trigger down-count B source */

    /* Trigger registers for Single Shunt support */
    volatile uint32_t *pwmDownCountTriggerSource;  /**< \brief Down-count trigger register */
    volatile uint32_t *pwmUpCountTriggerSourceA;   /**< \brief Up-count trigger A register */
    volatile uint32_t *pwmUpCountTriggerSourceB;   /**< \brief Up-count trigger B register */
    volatile uint32_t *pwmDownCountTriggerSourceA; /**< \brief Down-count trigger A register */
    volatile uint32_t *pwmDownCountTriggerSourceB; /**< \brief Down-count trigger B register */
} HAL_PWM_Config_t;

/**
 * \brief Single-shunt comparator configuration structure
 */
typedef struct _HAL_1S_CMP_Config_t_
{
    uint32_t    cmpssHandle[1]; /**< \brief Comparator handle */
    COMP_Type_e compType[1];    /**< \brief Comparator type */
} HAL_1S_CMP_Config_t;

/**
 * \brief ECAP configuration structure for IPD pulse measurement
 */
typedef struct _HAL_ECAP_Config_t_
{
    uint32_t    base;      /**< \brief ECAP base address */
    ECAP_Events highEvent; /**< \brief High event capture for IPD pulse */
} HAL_ECAP_Config_t;

/**
 * \brief Three-shunt comparator configuration structure
 */
typedef struct _HAL_3S_CMP_Config_t_
{
    uint32_t    cmpssHandle[3]; /**< \brief Comparator handles for 3 phases */
    COMP_Type_e compType[3];    /**< \brief Comparator types for 3 phases */
} HAL_3S_CMP_Config_t;

/**
 * \anchor HAL_COMP_CAL_CONSTANTS
 * \brief Comparator DAC offset calibration sweep constants
 *
 * Used by HAL_3S_CompOffsetCalInit/Step and HAL_1S_CompOffsetCalInit/Step
 * to define the binary-search window for the CMPSS-Lite DAC trip-point.
 * The 12-bit DAC range is 0–4095; the window 1800–2400 covers the expected
 * zero-current operating point.
 */
/** \brief DAC sweep lower bound (inclusive), raw 12-bit counts */
#define HAL_COMP_DAC_SWEEP_LOW_COUNTS  (100)
/** \brief DAC sweep upper bound (inclusive), raw 12-bit counts */
#define HAL_COMP_DAC_SWEEP_HIGH_COUNTS (4000)
/** \brief DAC midpoint fallback value, raw 12-bit counts */
#define HAL_COMP_DAC_SWEEP_MID_COUNTS  (2048U)
/** \brief Comparator settle time in CPU cycles (2 ms at 200 MHz) */
#define HAL_COMP_DAC_SETTLE_CYCLES     (400000U)

/**
 * \brief Three-shunt comparator DAC offset calibration context
 *
 * Holds the binary-search state for all three phase comparator channels.
 * One static instance is kept per translation unit in hal_3sh_foc_interface.c.
 */
typedef struct
{
    uint16_t DacVal[3];     /**< \brief Last DAC midpoint written per channel */
    uint16_t Lo[3];         /**< \brief Binary search lower bound (inclusive) per channel */
    uint16_t Hi[3];         /**< \brief Binary search upper bound (inclusive) per channel */
    uint16_t InitStatus[3]; /**< \brief Comparator filter-output status captured at cal start */
    uint8_t  Done[3];       /**< \brief 1 = binary search converged for this channel */
} HAL_3S_CompCalCtx_t;

/**
 * \brief Single-shunt comparator DAC offset calibration context
 *
 * Holds the binary-search state for the DC-link comparator channel.
 * One static instance is kept per translation unit in hal_1sh_foc_interface.c.
 */
typedef struct
{
    uint16_t DacVal;     /**< \brief Last DAC midpoint written */
    uint16_t Lo;         /**< \brief Binary search lower bound (inclusive) */
    uint16_t Hi;         /**< \brief Binary search upper bound (inclusive) */
    uint16_t InitStatus; /**< \brief Comparator filter-output status captured at cal start */
    uint8_t  Done;       /**< \brief 1 = binary search converged */
} HAL_1S_CompCalCtx_t;

/**
 * \brief ADC result configuration structure
 */
typedef struct _HAL_ADC_Result_Config_t_
{
    uint32_t      adcResultBase; /**< \brief ADC result register base address */
    ADC_SOCNumber socNum;        /**< \brief Start-of-conversion number */
} HAL_ADC_Result_Config_t;

/**
 * \brief Handle to ADC result configuration
 */
typedef struct _HAL_ADC_Result_Config_t_ *HAL_ADC_Result_Config_Handle;

/**
 * \brief I2C slave address for EEPROM
 */
#define I2C_SLAVE_ADDRESS 0x50U

/**
 * \brief Hardware Abstraction Layer (HAL) object
 *
 * Contains all handles to peripherals. When accessing a peripheral
 * on a processor, use a HAL function along with the HAL handle
 * for that processor to access its peripherals.
 */
typedef struct _HAL_Obj_
{
    uint32_t timerHandle[1]; /**< \brief Timer peripheral handles */
} HAL_Obj;

/**
 * \brief HAL handle type
 *
 * The HAL handle is a pointer to a HAL object. In all HAL functions
 * the HAL handle is passed so that the function knows what peripherals
 * are to be accessed.
 */
typedef struct _HAL_Obj_ *HAL_Handle;

//*****************************************************************************
//
// Mark the end of the C bindings section for C++ compilers.
//
//*****************************************************************************
#ifdef __cplusplus
}
#endif

/** @} */ /* End of HAL_OBJ group */

#endif /* HAL_OBJ_H */
