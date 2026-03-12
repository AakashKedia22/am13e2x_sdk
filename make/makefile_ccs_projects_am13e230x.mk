
export TI_SDK_PATH=$(shell $(PWD))
include make/host_os.mk
include imports_am13e230x.mk
include make/utils_commands.mk

CCS_WORKSPACE=$(TI_SDK_PATH)/build/am13e230x/ccs_projects

all: export build

include examples/ai/arc_fault/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/ai/blower_imbalance/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/ai/fan_blade_anomalydetection/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/ai/forecasting_pmsm_rotor_temp/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/ai/generic_timeseries_anomalydetection/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/ai/generic_timeseries_classification/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/ai/generic_timeseries_forecasting/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/ai/generic_timeseries_regression/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/ai/hvac_indoor_temp_forecast/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/ai/jerk_detection/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/ai/motor_fault/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/ai/torque_measurement/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/ai/washing_machine_load_weighing/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/benchmarks/aci/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/benchmarks/coremark/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/cmsis/cmsis_dsp_fft/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/cmsis/cmsis_dsp_svm/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/compatibility/stm32g4_hal/GPIO_IOToggle/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/dcl/DF22/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/dcl/PI/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/dcl/PID/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/adc/adc_dma_transfer/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/adc/adc_interrupt/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/adc/adc_mcpwm_trigger/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/adc/adc_performance_cpu_latency/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/adc/adc_ppb_limit/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/adc/adc_results_fifo/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/adc/adc_software_triggered_conversion/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/adc/adc_timg_trigger/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/aes/aes_cbc_256_enc_dec/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/aes/aes_ctr_256_enc_dec/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/aes/aes_ecb_256_encrypt/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/cmpsslite/cmpsslite_dac_output/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/cmpsslite/cmpsslite_mcpwm_asynchronous_trip/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/dma/dma_block_transfer/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/dma/dma_fill_table/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/dma/dma_table_transfer/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/ecap/ecap_capture_pwm/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/flash/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/gpio/gpio_toggle_output/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/i2c/i2c_external_loopback_interrupt/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/i2c/i2c_external_loopback_polling/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/mcan/mcan_fifo_loopback/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/mcan/mcan_loopback/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/mcpwm/mcpwm_adcsoc_trigger_gen/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/mcpwm/mcpwm_basic_pwm_generation/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/mcpwm/mcpwm_deadband/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/mcpwm/mcpwm_global_load_use_case/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/mcpwm/mcpwm_synchronization/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/mcpwm/mcpwm_tripzone/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/pga/pga_noninverting_mode/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/spi/spi_external_loopback_polling/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/sysctl/sysctl_extclkout/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/sysctl/sysctl_frequency_clock_counter/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/systick/systick_periodic_timer/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/timer/timer_periodic_interrupt/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/uart/uart_external_loopback_interrupt/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/uart/uart_external_loopback_polling/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/uart/uart_internal_loopback/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/wwdt/wwdt_interval_timer_mode/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/driverlib/wwdt/wwdt_window_mode/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/hal/i2c/i2c_loopback_interrupt/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/hal/i2c/i2c_loopback_polling/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/hal/spi/hal_spi_loopback/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/hal/uart/hal_uart_log/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/hal/uart/hal_uart_loopback/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/hello_world/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include examples/kernel/freertos/task_switch/am13e230x_lp/m33_freertos/ti_arm_clang/makefile_ccs_project.mk
include examples/mathlib/fastrts/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include solutions/motor_control/ufoc_lp_bxl/1sh_sl_foc_drv8329a/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk
include solutions/motor_control/ufoc_lp_bxl/3sh_sl_foc_drv8323rh/am13e230x_lp/m33_nortos/ti_arm_clang/makefile_ccs_project.mk

export: ## am13e230x: export all CCS projects

build: ## am13e230x: build all exported projects

clean: ## am13e230x: clean all built projects

scrub: ## am13e230x: remove all exported project files and directories
	$(RMDIR) $(CCS_WORKSPACE)

help: ## Show help message
	@grep -hE "^\S+:.*##" $(MAKEFILE_LIST) | sed -e 's/:[[:blank:]]*\(##\)[[:blank:]]*/\1/' | column -s '##' -t
