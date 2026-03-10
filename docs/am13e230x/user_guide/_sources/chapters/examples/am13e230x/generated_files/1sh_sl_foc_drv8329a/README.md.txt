# 1-Shunt Sensorless FOC motor control solution using the DRV8329 gate driver

:::{note}
Common source files are linked from their original SDK locations for easier
maintenance during development.
:::

## Overview

This solution demonstrates single-shunt sensorless Field Oriented Control (FOC) for
PMSM/BLDC motors using the TI DRV8329 gate driver on the AM13E2X LaunchPad.

### Key Features

- Single DC-link current shunt sensing
- Sensorless rotor position estimation using eSMO (enhanced Sliding Mode Observer)
- Field Oriented Control (FOC) with Space Vector PWM
- Flux weakening capability for extended speed range
- Real-time tuning support via TI Tune interface

## Hardware Requirements

- AM13E230X LaunchPad (LP-AM13E230X)
- DRV8329AEVM booster pack
- Compatible PMSM/BLDC motor
- DC power supply (appropriate voltage for motor)

## Software Dependencies

- TI ARM Clang Compiler or IAR Embedded Workbench
- SysConfig tool for peripheral configuration
- Code Composer Studio (CCS) or IAR EWARM IDE

## External Connections

| Signal | LaunchPad Pin | Description |
|--------|---------------|-------------|
| PWM_A  | Configured via SysConfig | Phase A high-side PWM |
| PWM_B  | Configured via SysConfig | Phase B high-side PWM |
| PWM_C  | Configured via SysConfig | Phase C high-side PWM |
| ADC_IDC | Configured via SysConfig | DC-link current sense |
| ADC_VDC | Configured via SysConfig | DC bus voltage sense |
| nFAULT | Configured via SysConfig | Gate driver fault input |
| ENABLE | Configured via SysConfig | Gate driver enable output |

## Build Instructions

1. Import the project into your IDE (CCS or IAR)
2. Build the project using the default configuration
3. Connect the hardware and flash the device
4. Use the debugger or TI Tune to control motor operation

## Motor Configuration

Motor parameters are configured in the **user_mtr1.h** file. Update the following
parameters to match your motor specifications:

- **USER_MOTOR_NUM_POLE_PAIRS** - Number of pole pairs
- **USER_MOTOR_Rs_Ohm** - Stator resistance
- **USER_MOTOR_Ls_d_H** - d-axis inductance
- **USER_MOTOR_Ls_q_H** - q-axis inductance
- **USER_MOTOR_RATED_FLUX_VpHz** - Rated flux linkage

## References

- [DRV8329 Product Page](https://www.ti.com/product/DRV8329)
