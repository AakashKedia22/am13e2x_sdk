/*
 * Copyright (c) 2025 Texas Instruments Incorporated - http://www.ti.com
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
 * \file hal_communication.h
 * \brief HAL Communication Interface for serial plotting and DAC output
 *
 * \defgroup HAL_COMMUNICATION_MODULE HAL Communication Module
 * \brief Communication interface for diagnostic output and DAC control
 * @{
 */

#ifndef HAL_COMMUNICATION_H
#define HAL_COMMUNICATION_H

#ifdef __cplusplus
extern "C" {
#endif

#include "motor_common.h"
#include <string.h>

/* Handles serial plot UART updates (diagnostic output)
 * NOTE: This should ideally be moved to background loop for better ISR performance
 */
static inline void HAL_updateSerialPlot(SYSTEM_Vars_t *obj)
{
    static uint8_t plotCount = 1;

    if (plotCount >= 1)
    {
        memcpy((void *)&obj->data1, (void *)obj->dacCtrl1.pDacOutAddr, sizeof(float));
        memcpy((void *)&obj->data2, (void *)obj->dacCtrl2.pDacOutAddr, sizeof(float));

        if (obj->idx >= 10)
        {
            obj->serialPlotBuffer[0] = 0xAA;
            obj->serialPlotBuffer[1] = 0x55;
            obj->serialPlotBuffer[2] = obj->data1 & 0xFF;
            obj->serialPlotBuffer[3] = obj->data1 >> 8 & 0xFF;
            obj->serialPlotBuffer[4] = obj->data1 >> 16 & 0xFF;
            obj->serialPlotBuffer[5] = obj->data1 >> 24 & 0xFF;
            obj->serialPlotBuffer[6] = obj->data2 & 0xFF;
            obj->serialPlotBuffer[7] = obj->data2 >> 8 & 0xFF;
            obj->serialPlotBuffer[8] = obj->data2 >> 16 & 0xFF;
            obj->serialPlotBuffer[9] = obj->data2 >> 24 & 0xFF;
            obj->idx                 = 0;
        }

        SCI_writeBytesNonBlocking(SERIAL_DATA_PLOT_INST, &obj->serialPlotBuffer[0], &obj->idx, 10);
        plotCount = 0;
    }
    else
    {
        plotCount++;
    }
}

/* Handles DAC output updates for oscilloscope monitoring
 * NOTE: This should ideally be moved to background loop for better ISR performance
 */
static inline void HAL_updateDACOutputs(SYSTEM_Vars_t *obj)
{
    /* Local variables to ensure defined order of volatile accesses */
    float32_t dacOutVal;
    float32_t scalingFactor;

    // DAC Channel 1
    if (obj->dacCtrl1.dacEn == 1)
    {
        /* Read volatile values into locals first to avoid Pa082 */
        dacOutVal     = *obj->dacCtrl1.pDacOutAddr;
        scalingFactor = obj->dacCtrl1.dacScalingFactor;

        if (obj->dacCtrl1.mode == 0)  // Bipolar
        {
            obj->dacCtrl1.dacData = (uint32_t)roundf((dacOutVal * scalingFactor) + 2048.0f);
        }
        else  // Unipolar
        {
            obj->dacCtrl1.dacData = (uint32_t)(dacOutVal * scalingFactor);
        }
        if (obj->dacCtrl1.dacData < 4095 && obj->dacCtrl1.dacData > 0)
        {
            DL_CMPSSLITE_setDACValueLow((CMPSS_LITE_Regs *)obj->dacInst, obj->dacCtrl1.dacData);
        }
    }

    // DAC Channel 2
    if (obj->dacCtrl2.dacEn == true)
    {
        /* Read volatile values into locals first to avoid Pa082 */
        dacOutVal     = *obj->dacCtrl2.pDacOutAddr;
        scalingFactor = obj->dacCtrl2.dacScalingFactor;

        if (obj->dacCtrl2.mode == 0)  // Bipolar
        {
            obj->dacCtrl2.dacData = (uint32_t)roundf((dacOutVal * scalingFactor) + 2048.0f);
        }
        else  // Unipolar
        {
            obj->dacCtrl2.dacData = (uint32_t)(dacOutVal * scalingFactor);
        }
        // TODO : Syscfg Dependency
        //        DL_CMPSSLITE_setDACValueLow(FOC_DAC_OUT_INST, obj->dacCtrl2.dacData);
    }
}

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMUNICATION_H */

/** @} */
