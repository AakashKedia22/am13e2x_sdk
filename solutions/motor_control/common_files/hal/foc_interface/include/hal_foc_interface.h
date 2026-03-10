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
 * \file hal_FOCInterface.h
 * \brief HAL FOC Interface definitions and functions
 *
 * \defgroup HAL_FOC_INTERFACE_MODULE HAL FOC Interface Module
 * \brief FOC-specific hardware abstraction layer interface
 * @{
 */

#ifndef HAL_CONTROLLERINTERFACE_INCLUDE_HAL_FOCINTERFACE_H_
#define HAL_CONTROLLERINTERFACE_INCLUDE_HAL_FOCINTERFACE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_obj.h"
#include "hal.h"
#include "userParams.h"
#include "dclink_ss.h"
#include "hal_gate_driver.h"

/**
 * \brief HAL FOC Data Object
 *
 * Contains FOC-specific data including current sensors, voltage sensors,
 * PWM data, and ADC data for motor control.
 */
typedef struct _HAL_FOC_Data_Obj_
{
    MotorNum_e motorNum;  //!< Motor number identifier

    uint16_t numCurrentSensors;  //!< Number of current sensors
    uint16_t numVoltageSensors;  //!< Number of voltage sensors

    Board_Kit_e boardKit;  //!< Board kit type identifier

    CURRENTSEN_Type_e currentSenseType;  //!< Current sensing type

    HAL_PWMData_t pwmData;  //!< PWM data structure

    bool flagEnableOffsetCalc;  //!< Flag to enable offset calculation

    float32_t    *pOverCurLimA;     //!< Pointer to over current limit in Amps
    float32_t     ipdCurrentLimit;  //!< IPD current limit in Amps
    HAL_ADCData_t adcData;          //!< ADC data structure

    const HAL_GD_DATA_Obj *gdDataHandle;  //!< Gate driver data handle

    uint32_t ecapIPDPulseTime;  //!< ECAP IPD pulse time measurement

} HAL_FOC_Data_Obj;

//! \brief Handle to HAL FOC Data Object
typedef struct _HAL_FOC_Data_Obj_ *HAL_FOC_Data_Handle;

/**
 * \brief HAL FOC Configuration Structure
 *
 * Contains all configuration parameters for FOC operation including
 * interrupt, PWM, ADC, comparator, and DC-link configurations.
 */
typedef struct _HAL_FOC_Config_t
{
    HAL_INT_Config_t intCfg;  //!< Interrupt configuration

    const HAL_PWM_Config_t pwmCfg;  //!< PWM configuration

    HAL_ADC_Result_Config_t adcCurrentCfg[4];  //!< ADC current sensing configuration (up to 4 channels)

    const HAL_ADC_Result_Config_t adcVoltageCfg[4];  //!< ADC voltage sensing configuration (up to 4 channels)

    const HAL_3S_CMP_Config_t cmpCfg;  //!< Comparator configuration for overcurrent protection

    const DCLINK_SS_Handle dclinkHandle;  //!< Handle to DC-link single shunt object

    const HAL_ECAP_Config_t ecapIPDConfig;  //!< ECAP configuration for IPD pulse measurement

    uint32_t dacInst;  //!< Comparator DAC configuration for Debugging
} HAL_FOC_Config_t;

//! \brief Handle to HAL FOC Configuration
typedef struct _HAL_FOC_Config_t *HAL_FOC_Config_Handle;

/**
 * \brief HAL FOC Virtual Function Table
 *
 * Defines the hardware abstraction layer (HAL) for FOC-dependent functions.
 * The HAL object contains all function pointers from the FOC to HAL interface.
 */
typedef struct _HAL_FOC_vTable_t_
{
    void (*SetPhaseVoltages)(HAL_FOC_Config_t *configHandle,
                             HAL_FOC_Data_Obj *dataHandle);  //!< Set phase voltages function pointer
    void (*ReadInverterVoltages)(HAL_FOC_Config_t *configHandle,
                                 HAL_FOC_Data_Obj *dataHandle);  //!< Read inverter voltages function pointer
    void (*ReadPhaseCurrents)(HAL_FOC_Config_t *configHandle,
                              HAL_FOC_Data_Obj *dataHandle);  //!< Read phase currents function pointer
    void (*SetCompOCLimits)(HAL_FOC_Config_t *configHandle,
                            HAL_FOC_Data_Obj *dataHandle);  //!< Set comparator overcurrent limits function pointer
    void (*Init)(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle);  //!< Initialization function pointer
    void (*RunOffsetCalInit)(
        HAL_FOC_Config_t *configHandle,
        HAL_FOC_Data_Obj *dataHandle);  //!< One-time offset calibration setup (called before ISR enable)
    uint8_t (*RunOffsetCalStep)(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle, uint32_t calibTickCnt,
                                uint32_t calibTotalCnt);  //!< Per-ISR-tick offset calibration step; returns 1 when done
    void (*ConfigPWM)(HAL_FOC_Config_t *configHandle,
                      HAL_FOC_Data_Obj *dataHandle);              //!< Configure PWM function pointer
    void (*clearMtrFaultStatus)(HAL_FOC_Config_t *configHandle);  //!< Clear motor fault status function pointer
    void (*ipdPulseConfig)(VOLTAGE_VECTOR voltageVector, HAL_FOC_Config_t *configHandle,
                           HAL_FOC_Data_Obj *dataHandle);  //!< IPD pulse configuration function pointer
    uint8_t (*ipdPulseDone)(HAL_FOC_Config_t *configHandle,
                            HAL_FOC_Data_Obj *dataHandle);  //!< IPD pulse done check function pointer
    void (*ipdInit)(HAL_FOC_Config_t *configHandle,
                    HAL_FOC_Data_Obj *dataHandle);  //!< IPD initialization function pointer
    void (*ipdExit)(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle);  //!< IPD exit function pointer

} HAL_FOC_vTable_t;

//! \brief Handle to HAL FOC Virtual Function Table
typedef struct _HAL_FOC_vTable_t_ *HAL_FOC_vTable_Handle_t;
/**
 * @brief Defines the hardware abstraction layer (HAL) interface for Field-Oriented Control (FOC)
 *
 * This structure represents the interface between the motor controller and the FOC algorithm.
 * It defines the functions and parameters that are required to control the motor using FOC.
 */
typedef struct _HAL_FOC_Interface_t_
{
    /**
     * @brief Pointer to the virtual table of functions for the FOC algorithm
     */
    const HAL_FOC_vTable_t *vFOCTable;

    /**
     * @brief Pointer to the hal configurations for the FOC algorithm
     */
    const HAL_FOC_Config_t *halFOCConfigHandle;

    /**
     * @brief pointer to the FOC Data object
     */
    HAL_FOC_Data_Obj *halFOCDataHandle;

} HAL_FOC_Interface_t;

#define DIRECT_FUNCTION_CALLS
// Direct function call optimization for time-critical ISR paths
// Define DIRECT_FUNCTION_CALLS to bypass vtable and eliminate 0.5us overhead
#ifdef DIRECT_FUNCTION_CALLS
#ifdef MOTOR_SINGLE_SHUNT
extern void HAL_1S_FOC_SetPhaseVoltages(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle);
extern void HAL_1S_FOC_ReadInverterVoltages(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle);
extern void HAL_1S_FOC_ReadPhaseCurrents(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle);

#define HAL_SetPhaseVoltages(interfaceHandle)                                              \
    HAL_1S_FOC_SetPhaseVoltages((HAL_FOC_Config_t *)(interfaceHandle)->halFOCConfigHandle, \
                                (HAL_FOC_Data_Obj *)(interfaceHandle)->halFOCDataHandle)

#define HAL_ReadInverterVoltages(interfaceHandle)                                              \
    HAL_1S_FOC_ReadInverterVoltages((HAL_FOC_Config_t *)(interfaceHandle)->halFOCConfigHandle, \
                                    (HAL_FOC_Data_Obj *)(interfaceHandle)->halFOCDataHandle)

#define HAL_ReadPhaseCurrents(interfaceHandle)                                              \
    HAL_1S_FOC_ReadPhaseCurrents((HAL_FOC_Config_t *)(interfaceHandle)->halFOCConfigHandle, \
                                 (HAL_FOC_Data_Obj *)(interfaceHandle)->halFOCDataHandle)

#elif defined(MOTOR_THREE_SHUNT)
extern void HAL_3S_FOC_SetPhaseVoltages(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle);
extern void HAL_3S_FOC_ReadInverterVoltages(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle);
extern void HAL_3S_FOC_ReadPhaseCurrents(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle);

#define HAL_SetPhaseVoltages(interfaceHandle)                                              \
    HAL_3S_FOC_SetPhaseVoltages((HAL_FOC_Config_t *)(interfaceHandle)->halFOCConfigHandle, \
                                (HAL_FOC_Data_Obj *)(interfaceHandle)->halFOCDataHandle)

#define HAL_ReadInverterVoltages(interfaceHandle)                                              \
    HAL_3S_FOC_ReadInverterVoltages((HAL_FOC_Config_t *)(interfaceHandle)->halFOCConfigHandle, \
                                    (HAL_FOC_Data_Obj *)(interfaceHandle)->halFOCDataHandle)

#define HAL_ReadPhaseCurrents(interfaceHandle)                                              \
    HAL_3S_FOC_ReadPhaseCurrents((HAL_FOC_Config_t *)(interfaceHandle)->halFOCConfigHandle, \
                                 (HAL_FOC_Data_Obj *)(interfaceHandle)->halFOCDataHandle)

#else
#error "Must define MOTOR_SINGLE_SHUNT or MOTOR_THREE_SHUNT when using DIRECT_FUNCTION_CALLS"
#endif

#else
// Standard vtable version (flexible but has 0.5us overhead per call)
__attribute__((always_inline)) static inline void HAL_SetPhaseVoltages(const HAL_FOC_Interface_t *interfaceHandle)
{
    interfaceHandle->vFOCTable->SetPhaseVoltages((HAL_FOC_Config_t *)interfaceHandle->halFOCConfigHandle,
                                                 (HAL_FOC_Data_Obj *)interfaceHandle->halFOCDataHandle);
}

__attribute__((always_inline)) static inline void HAL_ReadInverterVoltages(const HAL_FOC_Interface_t *interfaceHandle)
{
    interfaceHandle->vFOCTable->ReadInverterVoltages((HAL_FOC_Config_t *)interfaceHandle->halFOCConfigHandle,
                                                     (HAL_FOC_Data_Obj *)interfaceHandle->halFOCDataHandle);
}

__attribute__((always_inline)) static inline void HAL_ReadPhaseCurrents(const HAL_FOC_Interface_t *interfaceHandle)
{
    interfaceHandle->vFOCTable->ReadPhaseCurrents((HAL_FOC_Config_t *)interfaceHandle->halFOCConfigHandle,
                                                  (HAL_FOC_Data_Obj *)interfaceHandle->halFOCDataHandle);
}
#endif

/* Static inline functions use regular C comments per coding guidelines */

/* Sets the comparator overcurrent limits via vtable */
static inline void HAL_SetCompOCLimits(const HAL_FOC_Interface_t *interfaceHandle)
{
    interfaceHandle->vFOCTable->SetCompOCLimits((HAL_FOC_Config_t *)interfaceHandle->halFOCConfigHandle,
                                                (HAL_FOC_Data_Obj *)interfaceHandle->halFOCDataHandle);
}

/* Initializes the FOC HAL via vtable */
static inline void HAL_Init(const HAL_FOC_Interface_t *interfaceHandle)
{
    interfaceHandle->vFOCTable->Init((HAL_FOC_Config_t *)interfaceHandle->halFOCConfigHandle,
                                     (HAL_FOC_Data_Obj *)interfaceHandle->halFOCDataHandle);
}

/* Runs one-time offset calibration setup via vtable (call before ISR enable) */
static inline void HAL_RunOffsetCalInit(const HAL_FOC_Interface_t *interfaceHandle)
{
    interfaceHandle->vFOCTable->RunOffsetCalInit((HAL_FOC_Config_t *)interfaceHandle->halFOCConfigHandle,
                                                 (HAL_FOC_Data_Obj *)interfaceHandle->halFOCDataHandle);
}

/* Runs one ISR-tick step of offset calibration via vtable; returns 1 when done */
static inline uint8_t HAL_RunOffsetCalStep(const HAL_FOC_Interface_t *interfaceHandle, uint32_t calibTickCnt,
                                           uint32_t calibTotalCnt)
{
    return interfaceHandle->vFOCTable->RunOffsetCalStep((HAL_FOC_Config_t *)interfaceHandle->halFOCConfigHandle,
                                                        (HAL_FOC_Data_Obj *)interfaceHandle->halFOCDataHandle,
                                                        calibTickCnt, calibTotalCnt);
}

/* Configures PWM via vtable */
static inline void HAL_ConfigPWM(const HAL_FOC_Interface_t *interfaceHandle)
{
    interfaceHandle->vFOCTable->ConfigPWM((HAL_FOC_Config_t *)interfaceHandle->halFOCConfigHandle,
                                          (HAL_FOC_Data_Obj *)interfaceHandle->halFOCDataHandle);
}

/* Clears motor fault status via vtable */
static inline void HAL_clearMtrFaultStatus(const HAL_FOC_Interface_t *interfaceHandle)
{
    interfaceHandle->vFOCTable->clearMtrFaultStatus((HAL_FOC_Config_t *)interfaceHandle->halFOCConfigHandle);
}

/* Forces PWM outputs low for IPD */
static inline void HAL_IPDForcePWMLow(const HAL_PWM_Config_t *pwmCfg)
{
    HAL_forcePWMLow(pwmCfg);
}

/* Initializes IPD via vtable */
static inline void HAL_ipdInit(const HAL_FOC_Interface_t *interfaceHandle)
{
    interfaceHandle->vFOCTable->ipdInit((HAL_FOC_Config_t *)interfaceHandle->halFOCConfigHandle,
                                        (HAL_FOC_Data_Obj *)interfaceHandle->halFOCDataHandle);
}

/* Configures IPD pulse for specified voltage vector via vtable */
static inline void HAL_ipdPulseConfig(VOLTAGE_VECTOR voltageVector, const HAL_FOC_Interface_t *interfaceHandle)
{
    interfaceHandle->vFOCTable->ipdPulseConfig((VOLTAGE_VECTOR)voltageVector,
                                               (HAL_FOC_Config_t *)interfaceHandle->halFOCConfigHandle,
                                               (HAL_FOC_Data_Obj *)interfaceHandle->halFOCDataHandle);
}

/* Exits IPD mode via vtable */
static inline void HAL_ipdExit(const HAL_FOC_Interface_t *interfaceHandle)
{
    interfaceHandle->vFOCTable->ipdExit((HAL_FOC_Config_t *)interfaceHandle->halFOCConfigHandle,
                                        (HAL_FOC_Data_Obj *)interfaceHandle->halFOCDataHandle);
}

/* Checks if IPD pulse is done via vtable, returns 1 if done */
static inline uint8_t HAL_ipdPulseDone(const HAL_FOC_Interface_t *interfaceHandle)
{
    return (interfaceHandle->vFOCTable->ipdPulseDone((HAL_FOC_Config_t *)interfaceHandle->halFOCConfigHandle,
                                                     (HAL_FOC_Data_Obj *)interfaceHandle->halFOCDataHandle));
}
#ifdef __cplusplus
}
#endif

#endif /* HAL_CONTROLLERINTERFACE_INCLUDE_HAL_FOCINTERFACE_H_ */

/** @} */
