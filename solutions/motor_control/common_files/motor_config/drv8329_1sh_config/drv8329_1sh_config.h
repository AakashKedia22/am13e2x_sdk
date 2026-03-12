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
 * \file drv8329_1SH_motorConfig.h
 * \brief Motor configuration for DRV8329 single-shunt (1SH) gate driver
 *
 * \defgroup DRV8329_1SH_MOTOR_CONFIG DRV8329 Single-Shunt Motor Configuration
 * \brief Configuration module for Motor 1 with DRV8329 gate driver in single-shunt mode
 * @{
 */

#ifndef MOTOR_CONFIG_H
#define MOTOR_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_foc_interface.h"
#include "hal_gate_driver.h"

#ifdef DRV8329AEVM_REVA

#include "drv8329a_interface.h"

/**
 * \anchor DRV8329_1SH_EXTERN_DECL
 * \name External Declarations for DRV8329 Single-Shunt Configuration
 * @{
 */

/** \brief Gate driver function table for DRV8329 */
extern const HAL_GD_vTable_t halDRV8329FnTable;

/** \brief Gate driver data object for Motor 1 */
extern const HAL_GD_DATA_Obj drv8329Data_M1;

/** \brief DRV8329 instance object for Motor 1 */
extern HAL_DRV8329_Obj drv8329Inst_M1;

/** \brief FOC function table for single-shunt configuration */
extern const HAL_FOC_vTable_t hal1SFOCFnTable;

/** \brief FOC configuration for Motor 1 */
extern const HAL_FOC_Config_t hal1SFOCConfig_M1;

/** \brief DC link single-shunt object */
extern DCLINK_SS_Obj dcLinkObj;

/** \brief Gate driver interface instance for Motor 1 (const — enables LTO const-propagation) */
extern const HAL_GD_Interface_t halGDInst_M1;

/** \brief FOC interface instance for Motor 1 (const — enables LTO const-propagation) */
extern const HAL_FOC_Interface_t halFOCInterface_M1;

/** @} */

#endif /* DRV8329AEVM_REVA */

#ifdef __cplusplus
}
#endif

#endif /* MOTOR_CONFIG_H */

/** @} */
