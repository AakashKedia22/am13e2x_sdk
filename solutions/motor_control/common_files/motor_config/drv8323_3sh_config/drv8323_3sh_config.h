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
 * \file drv8323_3SH_motorConfig_M1.h
 * \brief Motor configuration for DRV8323 three-shunt (3SH) gate driver
 *
 * \defgroup DRV8323_3SH_MOTOR_CONFIG DRV8323 Three-Shunt Motor Configuration
 * \brief Configuration module for Motor 1 with DRV8323 gate driver in three-shunt mode
 * @{
 */

#ifndef MOTOR_CONFIG_H
#define MOTOR_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_foc_interface.h"
#include "hal_gate_driver.h"
#include "drv8323rh_interface.h"

/**
 * \anchor DRV8323_3SH_EXTERN_DECL
 * \name External Declarations for DRV8323 Three-Shunt Configuration
 * @{
 */

/** \brief Gate driver function table for DRV8323 */
extern const HAL_GD_vTable_t halDRV8323FnTable;

/** \brief Gate driver data object for Motor 1 */
extern const HAL_GD_DATA_Obj drv8323Data_M1;

/** \brief DRV8323 instance object for Motor 1 */
extern const HAL_DRV8323_Obj drv8323Inst_M1;

/** \brief FOC function table for three-shunt configuration */
extern const HAL_FOC_vTable_t hal3SFOCFnTable;

/** \brief FOC configuration for Motor 1 */
extern const HAL_FOC_Config_t halFOCConfig_M1;

/** \brief Gate driver interface instance for Motor 1 (const — enables LTO const-propagation) */
extern const HAL_GD_Interface_t halGDInst;

/** \brief FOC interface instance for Motor 1 (const — enables LTO const-propagation) */
extern const HAL_FOC_Interface_t halFOCInterface;

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* MOTOR_CONFIG_H */

/** @} */
