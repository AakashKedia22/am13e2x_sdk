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
 * \file drv8329_1SH_motorConfig.c
 * \brief Motor configuration implementation for DRV8329 single-shunt gate driver
 *
 * This file contains the configuration structures and initialization data
 * for Motor 1 using the DRV8329A gate driver in single-shunt current sensing mode.
 */

#include "drv8329_1sh_config.h"
#include "mtr_config.h"
#include "application.h"

/**
 * \anchor DRV8329_1SH_INTERRUPT_DEFINES
 * \name Interrupt Configuration Defines
 * @{
 */
#define MTR1_FOC_INT1_INT ADC0_INT1_INT_IRQn   /**< \brief ADC interrupt for FOC */
#define motor1CtrlISR     ADC2_INT1_IRQHandler /**< \brief ISR handler mapping */
/** @} */

/**
 * \brief FOC configuration structure for Motor 1 (single-shunt mode)
 *
 * Contains ADC, PWM, comparator, ECAP, and interrupt configurations
 * for single-shunt DC link current sensing mode.
 */
const HAL_FOC_Config_t hal1SFOCConfig_M1 = {
    /* ADC Current Sensing Configuration (DC Link) */
    .adcCurrentCfg[0].adcResultBase = (uint32_t)MTR1_IDC1_SEN_ADC_RESULT_BASE, /**< DC link sample 1 ADC result */
    .adcCurrentCfg[1].adcResultBase = (uint32_t)MTR1_IDC2_SEN_ADC_RESULT_BASE, /**< DC link sample 2 ADC result */
    .adcCurrentCfg[2].adcResultBase = (uint32_t)MTR1_IDC3_SEN_ADC_RESULT_BASE, /**< DC link sample 3 ADC result */
    .adcCurrentCfg[3].adcResultBase = (uint32_t)MTR1_IDC4_SEN_ADC_RESULT_BASE, /**< DC link sample 4 ADC result */
    .adcCurrentCfg[0].socNum        = (uint16_t)MTR1_IDC1_SEN,                 /**< DC link sample 1 SOC number */
    .adcCurrentCfg[1].socNum        = (uint16_t)MTR1_IDC2_SEN,                 /**< DC link sample 2 SOC number */
    .adcCurrentCfg[2].socNum        = (uint16_t)MTR1_IDC3_SEN,                 /**< DC link sample 3 SOC number */
    .adcCurrentCfg[3].socNum        = (uint16_t)MTR1_IDC4_SEN,                 /**< DC link sample 4 SOC number */

    /* ADC Voltage Sensing Configuration */
    .adcVoltageCfg[0].adcResultBase = (uint32_t)MTR1_VU_SEN_ADC_RESULT_BASE,  /**< Phase U voltage ADC result */
    .adcVoltageCfg[1].adcResultBase = (uint32_t)MTR1_VV_SEN_ADC_RESULT_BASE,  /**< Phase V voltage ADC result */
    .adcVoltageCfg[2].adcResultBase = (uint32_t)MTR1_VW_SEN_ADC_RESULT_BASE,  /**< Phase W voltage ADC result */
    .adcVoltageCfg[3].adcResultBase = (uint32_t)MTR1_VDC_SEN_ADC_RESULT_BASE, /**< DC bus voltage ADC result */
    .adcVoltageCfg[0].socNum        = (uint16_t)MTR1_VU_SEN,                  /**< Phase U voltage SOC number */
    .adcVoltageCfg[1].socNum        = (uint16_t)MTR1_VV_SEN,                  /**< Phase V voltage SOC number */
    .adcVoltageCfg[2].socNum        = (uint16_t)MTR1_VW_SEN,                  /**< Phase W voltage SOC number */
    .adcVoltageCfg[3].socNum        = (uint16_t)MTR1_VDC_SEN,                 /**< DC bus voltage SOC number */

    /* PWM Configuration */
    .pwmCfg.pwmHandle                    = (uint32_t)MTR1_MCPWM_BASE_BASE,     /**< PWM peripheral base address */
    .pwmCfg.pwmTrigHandle                = (uint32_t)MTR1_SINGLE_SH_TRIG_BASE, /**< Single-shunt trigger PWM base */
    .pwmCfg.MotorStoptripInputXBARSource = (uint16_t)DL_XBAR_INPUT1,           /**< Motor stop trip XBAR source */
    .pwmCfg.overCurrentTZSouce           = (uint32_t)DL_MCPWM_TZ_SIGNAL_OST3,  /**< Overcurrent trip zone source */
    .pwmCfg.GateDriverFaultTZSource      = (uint32_t)DL_MCPWM_TZ_SIGNAL_OST2,  /**< Gate driver fault TZ source */
    .pwmCfg.MotorStopTZSource            = (uint32_t)DL_MCPWM_TZ_SIGNAL_OST1,  /**< Motor stop trip zone source */
    .pwmCfg.adcTrigPWMSource             = (DL_MCPWM_SOC_TYPE)DL_MCPWM_SOC_D,  /**< ADC trigger PWM source */

    /* Single-Shunt PWM Trigger Configuration */
    .pwmCfg.pwmUpCountTriggerSourceA = &((MCPWM_Regs *)MTR1_SINGLE_SH_TRIG_BASE)->PWM1_CMPAS, /**< Up count trigger A */
    .pwmCfg.pwmUpCountTriggerSourceB = &((MCPWM_Regs *)MTR1_SINGLE_SH_TRIG_BASE)->PWM2_CMPAS, /**< Up count trigger B */
    .pwmCfg.pwmDownCountTriggerSourceA = &((MCPWM_Regs *)MTR1_SINGLE_SH_TRIG_BASE)->CMPCS, /**< Down count trigger A */
    .pwmCfg.pwmDownCountTriggerSourceB = &((MCPWM_Regs *)MTR1_SINGLE_SH_TRIG_BASE)->CMPDS, /**< Down count trigger B */

    /* Comparator Configuration for Overcurrent Protection */
    .cmpCfg.cmpssHandle[0] = (uint32_t)MTR1_CMPSS_IDC_BASE, /**< DC link comparator base */
    .cmpCfg.compType[0]    = COMP_HIGH,                     /**< High side comparator type */

    /* ECAP Configuration for IPD */
    .ecapIPDConfig.base      = (uint32_t)IPD_CAPTURE_BASE, /**< ECAP base for IPD pulse capture */
    .ecapIPDConfig.highEvent = DL_ECAP_EVENT_1,            /**< ECAP event for IPD measurement */

    /* Interrupt Configuration */
    .intCfg.intNVICNum        = MTR1_FOC_INT1_INT,              /**< NVIC interrupt number */
    .intCfg.intPeripheralBase = (uint32_t)MTR1_VU_SEN_ADC_BASE, /**< Interrupt peripheral base */
    .intCfg.intPeripheralNum  = (uint16_t)DL_ADC_INT_NUMBER1,   /**< Interrupt number */

    /* DC Link Configuration */
    .dclinkHandle = &dcLinkObj, /**< DC link object handle */

    /* PWM Timing Configuration */
    .pwmCfg.pwmPeriod             = USER_M1_PWM_TBPRD_NUM,              /**< PWM period value */
    .pwmCfg.numPWMTicksPerISRTick = USER_M1_NUM_PWM_TICKS_PER_ISR_TICK, /**< PWM ticks per ISR */

    .dacInst = (uint32_t)MTR1_CMPSS_IDC_BASE,

};

/**
 * \brief DRV8329 gate driver instance for Motor 1
 *
 * Contains GPIO configuration for nSLEEP and driver off pins.
 */
HAL_DRV8329_Obj drv8329Inst_M1 = {
    .gateNSleepGPIO       = (uint32_t)MTR1_GATE_DRIVER_GATE_N_SLEEP_PORT_BASE, /**< nSLEEP GPIO port */
    .gateNSleepGPIONum    = (uint32_t)MTR1_GATE_DRIVER_GATE_N_SLEEP_PIN,       /**< nSLEEP GPIO pin */
    .gateDriverOffGPIO    = (uint32_t)MTR1_GATE_DRIVER_DRV_OFF_PORT_BASE,      /**< Driver off GPIO port */
    .gateDriverOffGPIONum = (uint32_t)MTR1_GATE_DRIVER_DRV_OFF_PIN,            /**< Driver off GPIO pin */
};

/**
 * \brief Gate Driver Interface instance for Motor 1
 *
 * Links the gate driver function table, instance, and data objects.
 */
const HAL_GD_Interface_t halGDInst_M1 = {
    /* const — fields known at link time for LTO propagation */
    .vGDTable     = &halDRV8329FnTable, /**< Gate driver function table */
    .halGDHandle  = &drv8329Inst_M1,    /**< Gate driver instance handle */
    .gdDataHandle = &drv8329Data_M1,    /**< Gate driver data handle */
};

/**
 * \brief FOC data object for Motor 1
 */
HAL_FOC_Data_Obj hal1SFOCDataObj_M1;

/**
 * \brief FOC Interface instance for Motor 1
 *
 * Links the FOC function table, data object, and configuration.
 */
const HAL_FOC_Interface_t halFOCInterface_M1 = {
    /* const — fields known at link time for LTO propagation */
    .vFOCTable          = &hal1SFOCFnTable,    /**< FOC function table */
    .halFOCDataHandle   = &hal1SFOCDataObj_M1, /**< FOC data handle */
    .halFOCConfigHandle = &hal1SFOCConfig_M1,  /**< FOC configuration handle */
};

/**
 * \brief Motor variables structure for Motor 1
 *
 * Contains handles to gate driver and FOC interfaces.
 */
MOTOR_Vars_t motorVars_M1 = {
    .gateDriveHandle = &halGDInst_M1,       /**< Gate driver interface handle */
    .halInterface    = &halFOCInterface_M1, /**< FOC interface handle */
};
