/*
 * hal_3S_FOCInterface.c
 *
 *  Created on: Jul 8, 2025
 *      Author: a0132555
 */
#include <hal_foc_interface.h>
/* Syscfg includes */
#include "ti_sdk_dl_config.h"

static inline void HAL_3S_ClearCompStatus(const HAL_3S_CMP_Config_t *cmpCfg)
{
    uint8_t index = 0;
    for (; index <= 2; index++)
    {
        if (cmpCfg->compType[index] == COMP_HIGH)
        {
            HAL_clear_CMPHigh_FaultStatus(cmpCfg->cmpssHandle[index]);
        }
        else
        {
            HAL_clear_CMPLow_FaultStatus(cmpCfg->cmpssHandle[index]);
        }
    }
}

static inline void HAL_3S_setCompIlimConfig(float32_t currentLimit, const HAL_FOC_Config_t *configHandle,
                                            const HAL_FOC_Data_Obj *dataHandle)
{
    // TODO: Calibrate the Comparators and Identify the Individual Comparator Offsets

    /* Read the IPD Phase Current */

    /* Convert into the Comparator Value */
    /* If the gain is Positive , Invert the comparator direction, look for -ve current */
    uint8_t index = 0;

    for (; index <= 2; index++)
    {
        int16_t cmpValue = (int16_t)(dataHandle->adcData.offset_I_ad.value[index] -
                                     (int16_t)(currentLimit / dataHandle->adcData.current_sf));

        if (cmpValue > 4095)
        {
            cmpValue = 4095;
        }
        else if (cmpValue <= 10)
        {
            cmpValue = 10;
        }

        if (configHandle->cmpCfg.compType[index] == COMP_HIGH)
        {
            HAL_Set_PhHighCompVal(configHandle->cmpCfg.cmpssHandle[index], cmpValue);
        }
        else
        {
            HAL_Set_PhLowCompVal(configHandle->cmpCfg.cmpssHandle[index], cmpValue);
        }
    }
}
void HAL_3S_FOC_SetPhaseVoltages(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle)
{
    HAL_writePWMData(&configHandle->pwmCfg, &dataHandle->pwmData);
}
void HAL_3S_FOC_ReadPhaseCurrents(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle)
{
    float32_t value;

    // convert phase A current
    value = HAL_ControllerReadMtrCurrentAdcData((HAL_ADC_Result_Config_Handle)&configHandle->adcCurrentCfg[0]);
    dataHandle->adcData.I_A.value[0] =
        (value - dataHandle->adcData.offset_I_ad.value[0]) * dataHandle->adcData.current_sf;

    // convert phase B current
    value = HAL_ControllerReadMtrCurrentAdcData((HAL_ADC_Result_Config_Handle)&configHandle->adcCurrentCfg[1]);
    dataHandle->adcData.I_A.value[1] =
        (value - dataHandle->adcData.offset_I_ad.value[1]) * dataHandle->adcData.current_sf;

    // convert phase C current
    value = HAL_ControllerReadMtrCurrentAdcData((HAL_ADC_Result_Config_Handle)&configHandle->adcCurrentCfg[2]);
    dataHandle->adcData.I_A.value[2] =
        (value - dataHandle->adcData.offset_I_ad.value[2]) * dataHandle->adcData.current_sf;
}
void HAL_3S_FOC_ReadInverterVoltages(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle)
{
    float32_t value;

    value = HAL_ControllerReadMtrVoltageAdcData((HAL_ADC_Result_Config_Handle)&configHandle->adcVoltageCfg[0]);

    dataHandle->adcData.V_V.value[0] = value * dataHandle->adcData.voltage_sf;

    value = HAL_ControllerReadMtrVoltageAdcData((HAL_ADC_Result_Config_Handle)&configHandle->adcVoltageCfg[1]);

    dataHandle->adcData.V_V.value[1] = value * dataHandle->adcData.voltage_sf;

    value = HAL_ControllerReadMtrVoltageAdcData((HAL_ADC_Result_Config_Handle)&configHandle->adcVoltageCfg[2]);

    dataHandle->adcData.V_V.value[2] = value * dataHandle->adcData.voltage_sf;

    value = HAL_ControllerReadMtrVoltageAdcData((HAL_ADC_Result_Config_Handle)&configHandle->adcVoltageCfg[3]);

    dataHandle->adcData.VdcBus_V = value * dataHandle->adcData.voltage_sf;
}

void HAL_3S_FOC_SetCompOCLimits(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle)
{
    HAL_3S_setCompIlimConfig(*dataHandle->pOverCurLimA, configHandle, dataHandle);

    return;
}
void HAL_3S_FOC_Init(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle)
{
}

/*
 * One-time setup called from main() before ISR is enabled.
 * Sets phase current offsets to zero so that HAL_ReadPhaseCurrents() computes
 * I_A = raw_adc * current_sf (i.e. I_A carries the raw ADC signal in Amps,
 * which is the offset signal itself).  The IIR filter in RunOffsetCalStep
 * accumulates I_A into temp variables and writes the final ADC-count offset
 * at the end.  Voltage offsets are seeded from the gate driver.
 * PWM is set to 0% duty cycle and enabled so the ADC is triggered
 * synchronously once the ISR starts.
 */
void HAL_3S_FOC_RunOffsetCalInit(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle)
{
    /* Zero phase current offsets so ReadPhaseCurrents gives I_A = raw * current_sf */
    dataHandle->adcData.offset_I_ad.value[0] = 0.0f;
    dataHandle->adcData.offset_I_ad.value[1] = 0.0f;
    dataHandle->adcData.offset_I_ad.value[2] = 0.0f;

    /* Seed phase voltage scale-factor offsets from gate driver */
    dataHandle->adcData.offset_V_sf.value[0] = dataHandle->gdDataHandle->gdVolSF;
    dataHandle->adcData.offset_V_sf.value[1] = dataHandle->gdDataHandle->gdVolSF;
    dataHandle->adcData.offset_V_sf.value[2] = dataHandle->gdDataHandle->gdVolSF;

    /* Set PWM outputs to 0% duty cycle (zero voltage vector) */
    dataHandle->pwmData.Vabc_pu.value[0] = 0.0f;
    dataHandle->pwmData.Vabc_pu.value[1] = 0.0f;
    dataHandle->pwmData.Vabc_pu.value[2] = 0.0f;

    /* Write 0% duty cycle to PWM compare registers */
    HAL_writePWMData(&configHandle->pwmCfg, &dataHandle->pwmData);

    /* Clear any latched comparator fault status before enabling PWM */
    HAL_3S_ClearCompStatus(&configHandle->cmpCfg);

    /* Enable PWM outputs so ADC is triggered synchronously once ISR starts */
    HAL_enablePWM(&configHandle->pwmCfg, &dataHandle->pwmData);
}

/*
 * Single ISR-tick step of the offset calibration IIR filter.
 * Called once per ADC interrupt tick while in MOTOR_OFFSET_CALIB state.
 *
 * Because offset_I_ad was zeroed in Init, HAL_ReadPhaseCurrents() computes:
 *   I_A[n] = raw_adc[n] * current_sf
 * so I_A carries the raw ADC signal in Amps (the offset signal).
 * This function accumulates I_A into local static IIR accumulators (in Amps).
 * The warm-up period (first 10% of ticks) is skipped to let ADC/PWM settle.
 * On completion the IIR result is converted back to ADC counts and written
 * to offset_I_ad, and PWM is disabled.
 *
 * \param[inout] configHandle  HAL FOC configuration handle
 * \param[inout] dataHandle    HAL FOC data handle
 * \param[in]    calibTickCnt  Current calibration tick counter (0-based)
 * \param[in]    calibTotalCnt Total number of calibration ticks
 * \return 1 when calibration is complete, 0 while still running
 */
uint8_t HAL_3S_FOC_RunOffsetCalStep(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle, uint32_t calibTickCnt,
                                    uint32_t calibTotalCnt)
{
    /* IIR filter coefficients: fc = 0.05 Hz, T = 1/20000 s => K1=0.05/(T+0.05), K2=T/(T+0.05) */
    static const float32_t offsetK1 = 0.998001f;
    static const float32_t offsetK2 = 0.001999f;

    /* IIR accumulators in Amps - separate from offset_I_ad so ReadPhaseCurrents
     * continues to use offset_I_ad = 0 throughout calibration */
    static float32_t iirAccI0 = 0.0f;
    static float32_t iirAccI1 = 0.0f;
    static float32_t iirAccI2 = 0.0f;

    /* Warm-up: skip the first 10% of ticks to let ADC/PWM settle */
    uint32_t warmupTicks = calibTotalCnt / 10U;

    uint8_t retVal = 0U;

    /* Reset IIR accumulators at the start of calibration */
    if (calibTickCnt == 0U)
    {
        iirAccI0 = 0.0f;
        iirAccI1 = 0.0f;
        iirAccI2 = 0.0f;
    }
    else
    {
        /* Nothing to do - accumulators already reset */
    }

    if (calibTickCnt >= warmupTicks)
    {
        float32_t invVdcbus;

        /* Accumulate raw phase current (in Amps) into IIR accumulators.
         * I_A = raw * current_sf because offset_I_ad = 0 during calibration. */
        iirAccI0 = offsetK1 * iirAccI0 + offsetK2 * dataHandle->adcData.I_A.value[0];
        iirAccI1 = offsetK1 * iirAccI1 + offsetK2 * dataHandle->adcData.I_A.value[1];
        iirAccI2 = offsetK1 * iirAccI2 + offsetK2 * dataHandle->adcData.I_A.value[2];

        invVdcbus = 1.0f / dataHandle->adcData.VdcBus_V;

        /* Accumulate phase voltage scale-factor offsets using IIR filter */
        dataHandle->adcData.offset_V_sf.value[0] = offsetK1 * dataHandle->adcData.offset_V_sf.value[0] +
                                                   offsetK2 * (invVdcbus * dataHandle->adcData.V_V.value[0]);

        dataHandle->adcData.offset_V_sf.value[1] = offsetK1 * dataHandle->adcData.offset_V_sf.value[1] +
                                                   offsetK2 * (invVdcbus * dataHandle->adcData.V_V.value[1]);

        dataHandle->adcData.offset_V_sf.value[2] = offsetK1 * dataHandle->adcData.offset_V_sf.value[2] +
                                                   offsetK2 * (invVdcbus * dataHandle->adcData.V_V.value[2]);
    }
    else
    {
        /* Nothing to do during warm-up; PWM already enabled by Init */
        (void)configHandle;
    }

    if (calibTickCnt >= (calibTotalCnt - 1U))
    {
        /* Calibration complete: convert IIR result from Amps to ADC counts
         * and write to offset_I_ad for use by HAL_ReadPhaseCurrents() */
        float32_t invCurrentSf = 1.0f / dataHandle->adcData.current_sf;

        dataHandle->adcData.offset_I_ad.value[0] = iirAccI0 * invCurrentSf;
        dataHandle->adcData.offset_I_ad.value[1] = iirAccI1 * invCurrentSf;
        dataHandle->adcData.offset_I_ad.value[2] = iirAccI2 * invCurrentSf;

        /* Disable PWM outputs - upper layer will transition to MOTOR_STOP_IDLE */
        HAL_disablePWM(&configHandle->pwmCfg, &dataHandle->pwmData);

        retVal = 1U;
    }
    else
    {
        /* Calibration still in progress */
    }

    return retVal;
} /* end of HAL_3S_FOC_RunOffsetCalStep() */
//! \brief      Configuration of PWM's Period and Compare Units
//! \details    Provides the correct timing to enable the gate driver
//! \param[in]  handle  The Gate Driver hardware abstraction layer (HAL) handle

void HAL_3S_FOC_ConfigPWM(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle)
{
    HAL_setupPWMs(&configHandle->pwmCfg);

    HAL_SetupThreeShuntPWMConfig(&configHandle->pwmCfg);

    HAL_StartIPDPulseCount(&configHandle->ecapIPDConfig);
}

void HAL_3S_FOC_clearMtrFaultStatus(HAL_FOC_Config_t *configHandle)
{
    HAL_clearPWMFaultStatus(&configHandle->pwmCfg);
    HAL_3S_ClearCompStatus(&configHandle->cmpCfg);
}

void HAL_3S_IPDExit(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle)
{
    HAL_StopIPDPulseCount(&configHandle->ecapIPDConfig);
    HAL_ResetPWM(&configHandle->pwmCfg, &dataHandle->pwmData);
    HAL_clearPWMFaultStatus(&configHandle->pwmCfg);
    HAL_enablePWM(&configHandle->pwmCfg, &dataHandle->pwmData);
    HAL_3S_setCompIlimConfig(*dataHandle->pOverCurLimA, configHandle, dataHandle);
}
void HAL_3S_IPDPulseConfig(VOLTAGE_VECTOR voltageVector, HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle)
{
    HAL_ResetIPDPulseCount(&configHandle->ecapIPDConfig);
    HAL_clearPWMFaultStatus(&configHandle->pwmCfg);
    HAL_forceVoltageSector(voltageVector, &configHandle->pwmCfg);
    HAL_StartIPDPulseCount(&configHandle->ecapIPDConfig);
}
void HAL_3S_IPDInit(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle)
{
    /* Clear the 3 Phase trips */
    HAL_IPDForcePWMLow(&configHandle->pwmCfg);

    HAL_3S_ClearCompStatus(&configHandle->cmpCfg);

    HAL_clearPWMFaultStatus(&configHandle->pwmCfg);

    HAL_3S_setCompIlimConfig(dataHandle->ipdCurrentLimit, configHandle, dataHandle);

    HAL_StopIPDPulseCount(&configHandle->ecapIPDConfig);
}
uint8_t HAL_3S_IPDPulseDone(HAL_FOC_Config_t *configHandle, HAL_FOC_Data_Obj *dataHandle)
{
    if (HAL_getMtrTripFaults(&configHandle->pwmCfg))
    {
        HAL_IPDForcePWMLow(&configHandle->pwmCfg);
        dataHandle->ecapIPDPulseTime = HAL_getIPDPulseTime(&configHandle->ecapIPDConfig);
        HAL_3S_ClearCompStatus(&configHandle->cmpCfg);
        HAL_StopIPDPulseCount(&configHandle->ecapIPDConfig);

        return 1;
    }
    else
    {
        return 0;
    }
}
const HAL_FOC_vTable_t hal3SFOCFnTable = {
    .Init                 = HAL_3S_FOC_Init,
    .SetPhaseVoltages     = HAL_3S_FOC_SetPhaseVoltages,
    .ReadPhaseCurrents    = HAL_3S_FOC_ReadPhaseCurrents,
    .ReadInverterVoltages = HAL_3S_FOC_ReadInverterVoltages,
    .SetCompOCLimits      = HAL_3S_FOC_SetCompOCLimits,
    .RunOffsetCalInit     = HAL_3S_FOC_RunOffsetCalInit,
    .RunOffsetCalStep     = HAL_3S_FOC_RunOffsetCalStep,
    .ConfigPWM            = HAL_3S_FOC_ConfigPWM,
    .clearMtrFaultStatus  = HAL_3S_FOC_clearMtrFaultStatus,
    .ipdInit              = HAL_3S_IPDInit,
    .ipdExit              = HAL_3S_IPDExit,
    .ipdPulseConfig       = HAL_3S_IPDPulseConfig,
    .ipdPulseDone         = HAL_3S_IPDPulseDone,
};
