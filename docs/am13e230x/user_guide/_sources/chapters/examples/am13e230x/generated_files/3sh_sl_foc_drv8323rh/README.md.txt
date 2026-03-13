# 3-Shunt Sensorless FOC motor control solution using the DRV8323RH gate driver

:::{note}
Common source files are linked from their original SDK locations for easier
maintenance during development.
:::

## Overview

This solution demonstrates three-shunt sensorless Field Oriented Control (FOC) for
PMSM/BLDC motors using the TI DRV8323RH gate driver on the AM13E2X LaunchPad.

### Key Features

- Three-phase current sensing with individual shunt resistors
- Sensorless rotor position estimation using eSMO (enhanced Sliding Mode Observer)
- FAST observer library support for motor parameter identification
- Field Oriented Control (FOC) with Space Vector PWM
- Flux weakening capability for extended speed range
- Maximum Torque Per Ampere (MTPA) control
- Real-time tuning support via TI Tune interface

## Hardware Requirements

- AM13E230X LaunchPad (LP-AM13E230X)
- BOOSTXL-DRV8323RH booster pack
- Compatible PMSM/BLDC motor
- DC power supply (appropriate voltage for motor)

## Software Dependencies

- TI ARM Clang Compiler or IAR Embedded Workbench
- SysConfig tool for peripheral configuration
- Code Composer Studio (CCS) or IAR EWARM IDE
- FAST observer library (pre-built, included)

## External Connections

For the complete boosterpack connector pin mapping (LaunchPad header assignments),
refer to the **3-Shunt FOC Peripheral Configuration** page in the Solutions section
of the user guide.

## Build Instructions

1. Import the project into your IDE (CCS or IAR)
2. Build the project using the default configuration
3. Connect the hardware and flash the device
4. Use the debugger or TI Tune to control motor operation

## Motor Configuration

Motor parameters are configured in the **motor_params.c** file:

- [solutions/motor_control/common_files/motor_config/source/motor_params.c](../../../../../../../../../solutions/motor_control/common_files/motor_config/source/motor_params.c)

Common motor control data structures and types are defined in **motor_common.h**:

- [solutions/motor_control/common_files/app_lib/include/motor_common.h](../../../../../../../../../solutions/motor_control/common_files/app_lib/include/motor_common.h)

Update the following fields in the <code>motorParams</code> structure to match your motor specifications:

- <code>Rs_Ohm</code> — Stator resistance (Ω)
- <code>Ls_d_H</code> / <code>Ls_q_H</code> — D/Q-axis stator inductance (H)
- <code>flux_VpHz</code> / <code>flux_Wb</code> — Motor flux linkage
- <code>numPolePairs</code> — Number of pole pairs
- <code>ratedCurrent_A</code> — Rated phase current (A)

### Watch Window Variables

For the quickest setup, import the pre-configured watch variables file into the CCS
Watch Window. In CCS, open the **Debug:watch** view, Right click - **Import** button (or
use **View - Debug - Watch Expressions**), and select

- [solutions/motor_control/common_files/motor_config/motor_control_watch_variables.json](../../../../../../../../../solutions/motor_control/common_files/motor_config/motor_control_watch_variables.json)

This will automatically add all key variables for controlling and monitoring the motor
controller at runtime.

Alternatively, you can selectively add the following expressions to the CCS Watch
Window to monitor and tune the motor controller at runtime:

#### Input Control (motorVars.inputCtrl) — User Commands

| Variable | Type | Purpose |
|----------|------|---------|
| <code>motorVars.inputCtrl.flagEnableRunAndIdentify</code> | bool | Start motor and trigger identification |
| <code>motorVars.inputCtrl.flagClearFaults</code> | bool | Pulse high to clear active fault register |
| <code>motorVars.inputCtrl.speedRef_Hz</code> | float32_t | Speed setpoint in Hz |
| <code>motorVars.inputCtrl.direction</code> | float32_t | Motor direction: 1.0 = forward, -1.0 = reverse |
| <code>motorVars.inputCtrl.flagEnableFlyingStart</code> | bool | Detect spinning rotor before start |
| <code>motorVars.inputCtrl.startupMode</code> | STARTUP_Mode_e | Startup mode: ALIGN / IPD / FREE / HFI |
| <code>motorVars.inputCtrl.flagEnableRestart</code> | bool | Enable auto-restart after fault |
| <code>motorVars.inputCtrl.flagEnableDTC</code> | bool | Enable Dead Time Compensation |
| <code>motorVars.inputCtrl.flagEnableFWC</code> | bool | Enable Field Weakening Control |
| <code>motorVars.inputCtrl.flagEnableMTPA</code> | bool | Enable Maximum Torque Per Ampere |
| <code>motorVars.inputCtrl.estimatorMode</code> | ESTIMATOR_Mode_e | FAST or ESMO estimator selection |
| <code>motorVars.inputCtrl.svmMode</code> | SVM_Mode_e | Space vector modulation mode |

#### Output Variables (motorVars.outVars) — FOC Outputs

| Variable | Type | Purpose |
|----------|------|---------|
| <code>motorVars.outVars.motorState</code> | MOTOR_Status_e | Current state machine state |
| <code>motorVars.outVars.faultMtrNow</code> | FAULT_MTR_REG_t | Active (raw) fault register |
| <code>motorVars.outVars.speed_Hz</code> | float32_t | Controller speed in Hz |
| <code>motorVars.outVars.speed_rps</code> | float32_t | Controller speed in rad/s |
| <code>motorVars.outVars.Is_A</code> | float32_t | Stator current magnitude (A) |
| <code>motorVars.outVars.Idq_in_A</code> | MATH_Vec2 | Measured d/q currents (A) |
| <code>motorVars.outVars.IdqRef_A</code> | MATH_Vec2 | D/Q current reference (A) |
| <code>motorVars.outVars.Vdq_out_V</code> | MATH_Vec2 | D/Q voltage command (V) |
| <code>motorVars.outVars.angleFOC_rad</code> | float32_t | FOC angle used by controller (rad) |
| <code>motorVars.outVars.angleFWC_rad</code> | float32_t | Field weakening angle output (rad) |
| <code>motorVars.outVars.angleMTPA_rad</code> | float32_t | MTPA angle output (rad) |
| <code>motorVars.outVars.torque_Nm</code> | float32_t | Estimated torque (N·m) |
| <code>motorVars.outVars.powerActive_W</code> | float32_t | Active power (W) |

#### Status Variables (motorVars.statusVars) — Internal Status

| Variable | Type | Purpose |
|----------|------|---------|
| <code>motorVars.statusVars.flagMotorIdentified</code> | bool | Motor parameter identification complete |
| <code>motorVars.statusVars.flagRunIdentAndOnLine</code> | bool | Currently running identification and online mode |
| <code>motorVars.statusVars.estState</code> | EST_State_e | Estimator state |
| <code>motorVars.statusVars.faultMtrUse</code> | FAULT_MTR_REG_t | Masked active fault register |
| <code>motorVars.statusVars.faultMtrPrev</code> | FAULT_MTR_REG_t | Previous fault register (fault history) |
| <code>motorVars.statusVars.speedAbs_Hz</code> | float32_t | Absolute speed magnitude (Hz) |
| <code>motorVars.statusVars.speedEST_Hz</code> | float32_t | Speed from FAST estimator (Hz) |
| <code>motorVars.statusVars.speedPLL_Hz</code> | float32_t | Speed from PLL/eSMO (Hz) |
| <code>motorVars.statusVars.angleObs_rad</code> | float32_t | Observer angle — primary observer output (rad) |
| <code>motorVars.statusVars.angleEST_rad</code> | float32_t | Angle from FAST estimator (rad) |
| <code>motorVars.statusVars.angleSMO_rad</code> | float32_t | Angle from SMO (rad) |
| <code>motorVars.statusVars.anglePLL_rad</code> | float32_t | Angle from PLL (rad) |
| <code>motorVars.statusVars.Irms_A</code> | float32_t[3] | RMS phase currents — 3 phases (A) |
| <code>motorVars.statusVars.restartTimesCnt</code> | uint16_t | Restart attempts counter |

#### Set Variables (*motorVars.motorSetsHandle) — Tuning Setpoints

| Variable | Type | Purpose |
|----------|------|---------|
| <code>motorVars.motorSetsHandle->Kp_spd</code> / <code>Ki_spd</code> | float32_t | Speed PI controller gains |
| <code>motorVars.motorSetsHandle->Kp_Id</code> / <code>Ki_Id</code> | float32_t | D-axis current PI gains |
| <code>motorVars.motorSetsHandle->Kp_Iq</code> / <code>Ki_Iq</code> | float32_t | Q-axis current PI gains |
| <code>motorVars.motorSetsHandle->Kp_fwc</code> / <code>Ki_fwc</code> | float32_t | Field weakening PI gains |
| <code>motorVars.motorSetsHandle->maxCurrent_A</code> | float32_t | Maximum current limit (A) |
| <code>motorVars.motorSetsHandle->overVoltageFault_V</code> | float32_t | Over voltage fault threshold (V) |
| <code>motorVars.motorSetsHandle->underVoltageFault_V</code> | float32_t | Under voltage fault threshold (V) |
| <code>motorVars.motorSetsHandle->overCurrent_A</code> | float32_t | Over current threshold (A) |
| <code>motorVars.motorSetsHandle->accelerationMax_Hzps</code> | float32_t | Closed-loop max acceleration (Hz/s) |

For a detailed description of all motor data structures and runtime setpoints, see the
[Motor Data Structures](../../../../solutions/am13e230x/motor_control/mca_data_structures.md)
page.

## AM13E230X Peripheral Configuration

For detailed AM13E230X peripheral configuration including signal routing diagrams,
ADC/PWM/CMPSS/crossbar setup, and complete pin summary, refer to the
[3-Shunt FOC Peripheral Configuration](../../3sh_sl_foc_drv8323rh_peripheral_config.md)
page.

## References

- [DRV8323RH Product Page](https://www.ti.com/product/DRV8323RH)
- [Motor Control Solution FAQ](../../../../solutions/am13e230x/motor_control/motor_control_solution_faq.md)
- [Motor Control Architecture](../../../../solutions/am13e230x/motor_control/motor_control_architecture.md)
- [Control Algorithms](../../../../solutions/am13e230x/motor_control/control_algorithms.md)
- [Board Migration Guide](../../../../solutions/am13e230x/motor_control/mca_board_migration.md)
