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
 * \file Ti_Tune.h
 * \brief TI Tune motor parameter identification module
 *
 * \defgroup TITUNE_MODULE TI Tune Module
 * \brief Motor parameter identification and tuning algorithms
 * @{
 */

#ifndef LIBRARIES_TITUNE_H_
#define LIBRARIES_TITUNE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "ti_tune_ldq.h"
#include "ti_tune_j_coast.h"
#include "ti_tune_rs.h"

#include "pi.h"
#include "park.h"
#include "ipark.h"
#include <stdlib.h>
#include <stdbool.h>
#include "userParams.h"
#include "user_mtr1.h"    /* board-level and algorithm constants */
#include "motor_params.h" /* motorParams_M1 runtime pointer */
// math_types.h internally includes <math.h> and fastrts_tmu.h for TMU acceleration
#include "math_types.h"
#include "types.h"

//*****************************************************************************
//
//! \anchor TITUNE_DEFINES
//! \name TI Tune Configuration Defines
//! @{
//
//*****************************************************************************

/*===========================================================================
 * SECTION A: BOARD CONSTANT
 * Set once per board design. Does not change per motor.
 *===========================================================================*/

//! \brief Maximum board voltage based on ADC full scale (110k/4.99k voltage divider)
#define TI_TUNE_ADC_FULL_SCALE_VOLTAGE_V (76.04549098f)

//! \brief Maximum phase voltage magnitude for SVPWM output in per-unit.
//!        Guard prevents redefinition if user_mtr1.h already defines this.
#ifndef USER_M1_MAX_VS_MAG_PU
#define USER_M1_MAX_VS_MAG_PU (0.576f)
#endif

/*===========================================================================
 * SECTION B: USER-TUNABLE PARAMETERS
 * Review these for each new motor. All have sensible defaults that work
 * for most small PMSMs (1-10A, 50-300 Hz rated speed) without modification.
 * Motor nameplate (current, speed, voltage) is set in user_mtr1.h.
 *===========================================================================*/

/* ── R/L Estimation ─────────────────────────────────────────────────────── */

//! \brief Current loop bandwidth in rad/sec.
//!        Increase for motors with a low L/R ratio (high-speed, low-inductance).
//!        Decrease for motors with a high L/R ratio (large, high-inductance).
//!        Typical range: 2π·50 to 2π·200 rad/sec.
#define TI_TUNE_TORQUE_LOOP_BW_RADPS (MATH_TWO_PI * 100.0f)

//! \brief Rs test current fractions (fraction of MOTOR_RATED_CURRENT_A).
//!        Two-point measurement improves accuracy. Keep ratio approximately 1.25x.
//!        Increase if Rs measurement is noisy; decrease for very small motors.
#define TI_TUNE_RS_TEST_CURRENT1_FRACTION (0.4f)
#define TI_TUNE_RS_TEST_CURRENT2_FRACTION (0.5f)

/* ── J/B Estimation ─────────────────────────────────────────────────────── */

//! \brief Settling time per steady-state test point (seconds).
//!        The motor is held at each current step for this duration before recording data.
//!        Increase for high-inertia loads (fans, pumps). Default 5 sec suits most motors.
#define TI_TUNE_J_COAST_SETTLING_TIME_SEC (5.0f)

/* ── Open-Loop Startup ──────────────────────────────────────────────────── */

//! \brief Open-loop target speed as fraction of MOTOR_RATED_SPEED_HZ.
//!        Must be above the minimum observer lock speed. Default 30% suits most motors.
//!        Increase to 0.4-0.5 if the observer fails to lock reliably.
#define TI_TUNE_OL_SPEED_TARGET_FRACTION (0.5f)

//! \brief Open-loop Iq current as fraction of MOTOR_RATED_CURRENT_A.
//!        Increase for high-friction or high-inertia loads. Default 40% suits most motors.
#define TI_TUNE_OL_CURRENT_FRACTION (0.2f)

//! \brief Open-loop settle duration (seconds) before transitioning to observer.
//!        Time the motor runs at open-loop target speed before handing off to the observer.
#define TI_TUNE_OL_SETTLE_TIME_SEC (4.0f)

/* ── Closed-Loop Torque Settle ──────────────────────────────────────────── */

//! \brief CL Iq target as fraction of MOTOR_RATED_CURRENT_A (bias for J estimation).
//!        Higher values improve SNR for J estimation but increase motor heating.
//!        Reduce to 0.2 for low-inertia motors; increase to 0.4 for high-inertia loads.
#define TI_TUNE_CL_IQ_TARGET_FRACTION (0.3f)

//! \brief CL torque settle duration (seconds) before entering J estimation.
//!        Time allowed for speed to stabilize after transitioning to closed-loop.
#define TI_TUNE_CL_SETTLE_TIME_SEC (5.0f)

/*===========================================================================
 * SECTION C: INTERNAL ALGORITHM CONSTANTS — DO NOT MODIFY
 * These are universal for PMSM identification. No per-motor tuning is needed.
 * Changing these values may cause estimation failures.
 *===========================================================================*/

/* ── State machine ──────────────────────────────────────────────────────── */

//! \brief Inter-state delay count (ISR samples) for state machine transitions
#define TI_TUNE_STATE_DELAY_COUNT (1000U)

/* ── Current controller ─────────────────────────────────────────────────── */

//! \brief Ki scaling factor for current controller (fraction of R/L bandwidth).
//!        Ki = TI_TUNE_CURRENT_CTRL_KI_FACTOR * (Rs/L) * USER_M1_CTRL_PERIOD_sec
#define TI_TUNE_CURRENT_CTRL_KI_FACTOR (0.25f)

/* ── R/L Estimation internals ───────────────────────────────────────────── */

//! \brief Rs averaging window (seconds) — converted to ISR count at init
#define TI_TUNE_RS_AVERAGING_TIME_SEC (0.333f)

//! \brief Rs current settle time (seconds) — converted to ISR count at init
#define TI_TUNE_RS_SETTLE_TIME_SEC (1.0f)

//! \brief Rs maximum settle time (seconds) — converted to ISR count at init
#define TI_TUNE_RS_MAX_SETTLE_TIME_SEC (2.0f)

//! \brief Id error limit for Rs settle detection (fraction of rated current)
#define TI_TUNE_RS_ID_ERR_LIM_FRACTION (0.05f)

//! \brief LDQ injection half-period limits (samples)
#define TI_TUNE_LDQ_INJ_HALF_PRD_MAX  (30.0f)
#define TI_TUNE_LDQ_INJ_HALF_PRD_INIT (8.0f)

//! \brief LDQ injection settle cycles per half-period
#define TI_TUNE_LDQ_INJ_SETTLE_PRD (2.0f)

//! \brief LDQ electrical theta step per injection cycle
#define TI_TUNE_LDQ_ELEC_THETA_STEP (0.004f)

//! \brief LDQ injection voltage initial magnitude (per-unit)
#define TI_TUNE_LDQ_INJ_VOL_MAGN_INIT (0.002f)

//! \brief LDQ current magnitude limits (per-unit)
#define TI_TUNE_LDQ_IS_MAGN_MIN_LIM (0.02f)
#define TI_TUNE_LDQ_IS_MAGN_MAX_LIM (0.5f)

//! \brief LDQ injection voltage magnitude limit (per-unit)
#define TI_TUNE_LDQ_INJ_VOL_MAGN_MAX_LIM (0.98f)

/* ── J/B Estimation internals ───────────────────────────────────────────── */

//! \brief Coast-down sampling period (seconds) — decimation for regression
#define TI_TUNE_J_COAST_COASTDOWN_SAMPLE_PERIOD_SEC (0.01f)

//! \brief Current ramp rate (per-unit per ISR sample) during acceleration phase.
//!        Actual ramp rate in A/sec = TI_TUNE_J_COAST_CURRENT_RAMP_RATE * I_Base / samplePeriod_sec
#define TI_TUNE_J_COAST_CURRENT_RAMP_RATE (0.00001f)

//! \brief Current decrement step for steady-state sweep (percentage per step)
#define TI_TUNE_J_COAST_CURRENT_DECREMENT_STEP (10.0f)

//! \brief Minimum current percentage during steady-state sweep
#define TI_TUNE_J_COAST_MIN_CURRENT_PERCENT (10.0f)

//! \brief Minimum speed change required to record a steady-state data point (percentage)
#define TI_TUNE_J_COAST_SPEED_CHANGE_THRESHOLD (1.0f)

//! \brief Coast-down stop threshold (fraction of initial coast-down speed)
#define TI_TUNE_J_COAST_COASTDOWN_STOP_FRACTION (0.2f)

//! \brief IIR low-pass filter cutoff frequency for Iq/Vq signals during SS_SETTLE (Hz)
#define TI_TUNE_J_COAST_IQ_FILTER_CUTOFF_HZ (10.0f)

//! \brief IIR low-pass filter cutoff frequency for speed signal during SS_SETTLE (Hz)
#define TI_TUNE_J_COAST_SPD_FILTER_CUTOFF_HZ (2.0f)

//! \brief Crossover frequency factor for speed PI design (fraction of plant pole ωp)
//!        ωcs = TI_TUNE_J_COAST_CROSSOVER_FREQ_FACTOR * ωp  (standard pole-zero cancellation)
#define TI_TUNE_J_COAST_CROSSOVER_FREQ_FACTOR (0.5f)

//! \brief Minimum test current in per-unit during coast-down (prevents stall)
#define TI_TUNE_J_COAST_MIN_CURRENT_PU (0.1f)

/* ── OL/CL internals ────────────────────────────────────────────────────── */

//! \brief Open-loop speed ramp rate (Hz/sec) — frequency-agnostic.
//!        Actual Hz/sample = TI_TUNE_OL_SPEED_RAMP_HZ_PER_SEC * USER_M1_CTRL_PERIOD_sec
#define TI_TUNE_OL_SPEED_RAMP_HZ_PER_SEC (1.5f)

//! \brief Open-loop angle delta step factor (fraction of 2π per PWM period)
#define TI_TUNE_OL_ANGLE_DELTA_STEP_FACTOR (0.1f)

//! \brief CL Iq ramp-down rate (fraction of rated current per second).
//!        Actual A/sample = TI_TUNE_CL_IQ_RAMP_RATE_A_PER_SEC * MOTOR_RATED_CURRENT_A * USER_M1_CTRL_PERIOD_sec
#define TI_TUNE_CL_IQ_RAMP_RATE_A_PER_SEC (0.75f)

//! @}
//*****************************************************************************
//
//! \anchor TITUNE_TYPEDEFS
//! \name TI Tune Type Definitions
//! @{
//
//*****************************************************************************

//! \brief Enumeration for the TiTune state machine
typedef enum
{
    TiTune_STATE_IDLE,              //!< Idle state - waiting for start
    TiTune_STATE_LDQ_SETUP,         //!< LDQ estimation setup state
    TiTune_STATE_LDQ_EST,           //!< D-axis and Q-axis inductance estimation (Ld/Lq)
    TiTune_STATE_LDQ_DONE,          //!< LDQ estimation complete
    TiTune_STATE_RS_SETUP,          //!< Stator resistance estimation setup
    TiTune_STATE_RS_EST,            //!< Stator resistance estimation (Rs)
    TiTune_STATE_RS_DONE,           //!< Rs estimation complete
    TiTune_STATE_OL_SETUP,          //!< Open-loop startup setup state
    TiTune_STATE_OL_RUN,            //!< Open-loop startup running state
    TiTune_STATE_OBSERVER_SETUP,    //!< Observer parameter update state
    TiTune_STATE_CL_TORQUE_SETTLE,  //!< Closed-loop torque control settling state
    TiTune_STATE_INERTIA_SETUP,     //!< Motor inertia estimation setup
    TiTune_STATE_INERTIA_EST,       //!< Motor inertia estimation (J)
    TiTune_STATE_INERTIA_DONE,      //!< Inertia estimation complete
    TiTune_STATE_DONE,              //!< All estimations complete
    TiTune_NUMSTATES                //!< Number of TiTune states
} TiTune_State_e;
//! @}

//*****************************************************************************
//
//! \anchor TITUNE_RESULTS
//! \brief Consolidated motor identification results
//!
//! \details Populated once when TiTune reaches TiTune_STATE_DONE.
//!          All values are in SI physical units for direct use by the
//!          application, GUI, or debugger watch window.
//
//*****************************************************************************
typedef struct _TiTune_Results_
{
    float32_t Rs_Ohm;   //!< Stator resistance (Ω)
    float32_t Ld_H;     //!< D-axis inductance (H)
    float32_t Lq_H;     //!< Q-axis inductance (H)
    float32_t Ke_VpHz;  //!< Back-EMF constant (V/Hz) — λ_PM × 2π
    float32_t J_Kgm2;   //!< Rotor inertia (kg·m²) — τ × (3/2) × P² × λ_PM / G_DC
    float32_t Id_Kp;    //!< D-axis current PI proportional gain
    float32_t Id_Ki;    //!< D-axis current PI integral gain
    float32_t Iq_Kp;    //!< Q-axis current PI proportional gain
    float32_t Iq_Ki;    //!< Q-axis current PI integral gain
    float32_t Spd_Kp;   //!< Speed PI proportional gain
    float32_t Spd_Ki;   //!< Speed PI integral gain
} TiTune_Results_t;

//*****************************************************************************
//
//! \brief Application-supplied inputs — written by the ISR each PWM cycle
//!
//! \details All fields are set by the application before calling
//!          TiTune_Run_stateMachine() and TiTune_Run_Current_Control().
//!          Grouping them here makes the interface contract explicit and
//!          simplifies GUI/debugger monitoring of live signal values.
//
//*****************************************************************************
typedef struct _TiTune_Config_
{
    float32_t          VdcBus_V;            //!< DC bus voltage in Volts
    volatile float32_t FOC_Angle_rad;       //!< Rotor angle used for Park/iPark transforms (rad)
    volatile float32_t Observer_Angle_rad;  //!< Observer estimated angle (rad) — read-back from ESMO/FAST
    float32_t          Speed_Hz;            //!< Estimated electrical speed in Hz
    MATH_Vec2          Iab_A;               //!< Alpha/beta phase currents in Amperes
} TiTune_Config_t;

//*****************************************************************************
//
//! \brief Open-loop startup state
//!
//! \details All variables used exclusively during the OL_SETUP / OL_RUN
//!          states.  Grouping them here keeps the open-loop logic self-contained
//!          and makes it easy to inspect the entire OL phase in one watch window.
//
//*****************************************************************************
typedef struct _TiTune_OL_
{
    float32_t Angle_rad;           //!< Current open-loop rotor angle (rad)
    float32_t Torque_Comp_A;       //!< Torque-producing current at OL→CL transition (A)
    float32_t angleDelta_rad;      //!< Angle difference between OL angle and observer angle (rad)
    float32_t angleDeltaStep_rad;  //!< Angle blending step per sample (rad)
    float32_t Speed_Hz;            //!< Current open-loop speed reference (Hz)
    float32_t SpeedTarget_Hz;      //!< Target open-loop speed (Hz)
    float32_t SpeedRamp_Hz;        //!< Speed ramp increment per sample (Hz/sample)
    float32_t AngleStep_rad;       //!< Angle increment per sample at current speed (rad/sample)
    float32_t Current_A;           //!< Open-loop Iq current command (A)
    uint32_t  count;               //!< Open-loop settle counter (samples)
} TiTune_OL_t;

//*****************************************************************************
//
//! \brief Closed-loop torque-settle state
//!
//! \details All variables used exclusively during the OBSERVER_SETUP /
//!          CL_TORQUE_SETTLE states.  Grouping them here keeps the CL settle
//!          logic self-contained.
//
//*****************************************************************************
typedef struct _TiTune_CL_
{
    float32_t IqRef_A;       //!< Current Iq reference during CL torque settle (A)
    float32_t IqRampDown_A;  //!< Iq ramp-down increment per sample (A/sample)
    float32_t IqTarget_A;    //!< Steady-state Iq target for inertia estimation bias (A)
    uint32_t  SettleCount;   //!< Elapsed settle time counter (samples)
    uint32_t  SettleTarget;  //!< Required settle time (samples)
} TiTune_CL_t;

//*****************************************************************************
//
//! \brief Working / intermediate variables
//!
//! \details Internal computation state that is neither a user-supplied input
//!          nor a final result.  Includes transform intermediates, the state
//!          machine counter, and all output signals produced by TiTune for
//!          consumption by the application (Vab, speed reference).
//
//*****************************************************************************
typedef struct _TiTune_Status_
{
    MATH_Vec2               phasor;        //!< cos/sin phasor for Park / iPark transforms
    float32_t               Rs_IPD_Angle;  //!< Initial position detection angle from LDQ (rad)
    MATH_Vec2               Out_Vdq_V;     //!< D/Q voltage output from current controllers (V)
    MATH_Vec2               Idq_A;         //!< D/Q currents after Park transform (A)
    MATH_Vec2               IdqRef_A;      //!< D/Q current references fed to PI controllers (A)
    MATH_Vec2               Idq_out_A;     //!< D/Q current output (A)
    MATH_Vec2               Out_Vab_V;     //!< Alpha/beta voltage output from iPark (V)
    float32_t               Speed_out_Hz;  //!< Speed reference output for ESMO/observer (Hz)
    volatile TiTune_State_e state;         //!< Current state machine state
    uint32_t                count;         //!< General-purpose state machine counter
} TiTune_Status_t;

//*****************************************************************************
//
//! \brief Defines the TiTune object structure
//!
//! \details This structure contains all variables and sub-objects needed for
//!          motor parameter identification.  Fields are grouped into four
//!          logical sub-structures:
//!
//!          - \c Config  : application-supplied inputs (written each ISR)
//!          - \c OL      : open-loop startup state
//!          - \c CL      : closed-loop torque-settle state
//!          - \c Status  : working variables, transform intermediates, outputs
//!
//!          PI controllers, estimation sub-module objects, identified results,
//!          and motor base values remain at the top level.
//
//*****************************************************************************
typedef struct _TiTune_Obj_
{
    /* Enable flag */
    bool TiTune_enable;  //!< TI Tune enable flag

    TiTune_Results_t Results;  //!< All identified motor parameters in one place
    TiTune_Config_t  Config;   //!< Application-supplied inputs (written each ISR by the application)
    TiTune_Status_t  Status;   //!< Working variables, transform intermediates, and outputs

    /* Estimation Module Objects */

    TiTune_Rs_Obj    TiTune_Rs;          //!< Stator resistance estimation object
    TiTune_Rs_Handle TiTune_Rs_handler;  //!< Rs estimation handle

    TiTune_LDQ_Obj    TiTune_LDQ;          //!< LDQ inductance estimation object
    TiTune_LDQ_Handle TiTune_LDQ_handler;  //!< LDQ estimation handle

    TiTune_J_Coast_Obj    TiTune_J_Coast;          //!< Inertia estimation object (coast-down)
    TiTune_J_Coast_Handle TiTune_J_Coast_handler;  //!< Inertia estimation handle (coast-down)

    /* Motor base values — RAM copy initialised from motorParams_M1 by TiTune_setParams().
     * Can be overwritten via GUI/debugger for live tuning without touching flash.
     * Re-call TiTune_setParams() to restore defaults from the const motor table. */
    float32_t RatedCurrent_A;  //!< Motor rated current (A) — per-unit current base; writable via GUI
    float32_t RatedSpeed_Hz;   //!< Motor rated electrical speed (Hz) — per-unit speed base; writable via GUI

    /* PI Controller Objects */
    PI_Obj TiTune_PI_Speed;  //!< Speed PI controller object
    PI_Obj TiTune_PI_Id;     //!< D-axis current PI controller object
    PI_Obj TiTune_PI_Iq;     //!< Q-axis current PI controller object

    TiTune_OL_t OL;  //!< Open-loop startup state variables
    TiTune_CL_t CL;  //!< Closed-loop torque-settle state variables

} TiTune_Obj;

//*****************************************************************************
//
//! \brief Defines the TiTune handle
//
//*****************************************************************************
typedef struct _TiTune_Obj_ *TiTune_Handle;

//*****************************************************************************
//
//! \brief Global TI Tune object declarations
//! @{
//
//*****************************************************************************
extern TiTune_Obj    TiTune_M1;       //!< TI Tune object for motor 1
extern TiTune_Handle TiTune_handler;  //!< TI Tune handle
//! @}

//*****************************************************************************
//
//! \anchor TITUNE_FUNCTIONS
//! \name TI Tune Function Prototypes
//! @{
//
//*****************************************************************************

//*****************************************************************************
//
//! \brief Initializes the TiTune module
//!
//! \param[in] pMemory   Pointer to memory for the TiTune object
//! \param[in] numBytes  Number of bytes allocated for the TiTune object
//!
//! \return The TiTune object handle
//
//*****************************************************************************
extern TiTune_Handle TiTune_init(void *pMemory, const size_t numBytes);

//*****************************************************************************
//
//! \brief     Sets the TiTune parameters
//!
//! \param[in] handle        The TiTune handle
//!
//*****************************************************************************
extern void TiTune_setParams(TiTune_Handle handle);

//*****************************************************************************
//
//! \brief     State machine handler function for TI Tune Routines
//!
//! \param[in] handle        The TiTune handle
//!
//*****************************************************************************
extern void TiTune_Run_stateMachine(TiTune_Handle handle);

//*****************************************************************************
//
//! \brief     Current Controller functions for TI Tune Routines
//!
//! \param[in] handle        The TiTune handle
//!
//*****************************************************************************
extern void TiTune_Run_Current_Control(TiTune_Handle handle);

//*****************************************************************************
//
//! \brief     Speed Controller functions for TI Tune Routines
//!
//! \param[in] handle        The TiTune handle
//!
//*****************************************************************************
//*****************************************************************************
//
//! \brief     Set parameters for Inductance Estimation
//!
//! \param[in] handle        The TiTune handle
//!
//*****************************************************************************
extern void TiTune_LDQ_setParams(TiTune_LDQ_Handle handle);
//*****************************************************************************
//
//! \brief     Set parameters for Resistance Estimation
//!
//! \param[in] handle        The TiTune handle
//!
//*****************************************************************************
extern void TiTune_Rs_setParams(TiTune_Rs_Handle handle);
//! @}

#ifdef __cplusplus
}
#endif

#endif /* LIBRARIES_TITUNE_H_ */

/** @} */
