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

| Signal | LaunchPad Pin | Description |
|--------|---------------|-------------|
| PWM_AH | Configured via SysConfig | Phase A high-side PWM |
| PWM_AL | Configured via SysConfig | Phase A low-side PWM |
| PWM_BH | Configured via SysConfig | Phase B high-side PWM |
| PWM_BL | Configured via SysConfig | Phase B low-side PWM |
| PWM_CH | Configured via SysConfig | Phase C high-side PWM |
| PWM_CL | Configured via SysConfig | Phase C low-side PWM |
| ADC_IA | Configured via SysConfig | Phase A current sense |
| ADC_IB | Configured via SysConfig | Phase B current sense |
| ADC_IC | Configured via SysConfig | Phase C current sense |
| ADC_VDC | Configured via SysConfig | DC bus voltage sense |
| nFAULT | Configured via SysConfig | Gate driver fault input |
| ENABLE | Configured via SysConfig | Gate driver enable output |
| SPI_CLK | Configured via SysConfig | SPI clock for DRV8323RH |
| SPI_MOSI | Configured via SysConfig | SPI data out for DRV8323RH |
| SPI_MISO | Configured via SysConfig | SPI data in for DRV8323RH |
| SPI_CS | Configured via SysConfig | SPI chip select for DRV8323RH |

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

## FAST Observer

This solution includes the FAST (Flux, Angle, Speed, and Torque) observer library
for advanced motor parameter identification and sensorless control. The FAST library
provides:

- Automatic motor parameter identification
- High-performance flux estimation
- Robust sensorless operation across wide speed range

## References

- [DRV8323RH Product Page](https://www.ti.com/product/DRV8323RH)
