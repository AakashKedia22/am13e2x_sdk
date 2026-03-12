
export: aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm-export
build: aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm-build
clean: aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm-clean

aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm-export: ## export
	@echo exporting aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm
	@$(MKDIR) $(IAR_WORKSPACE)/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm
	@$(COPY) examples/driverlib/aes/aes_cbc_256_enc_dec/am13e230x_lp/m33_nortos/iar_arm/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm.ewd $(IAR_WORKSPACE)/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm
	@$(COPY) examples/driverlib/aes/aes_cbc_256_enc_dec/am13e230x_lp/m33_nortos/iar_arm/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm.ewp $(IAR_WORKSPACE)/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm
	@$(COPY) examples/driverlib/aes/aes_cbc_256_enc_dec/am13e230x_lp/m33_nortos/iar_arm/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm.ipcf $(IAR_WORKSPACE)/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm
	@$(COPY) examples/driverlib/aes/aes_cbc_256_enc_dec/am13e230x_lp/m33_nortos/iar_arm/SysConfig_Generated_Files.ipcf $(IAR_WORKSPACE)/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm

aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm-build: ## build
	@$(IAR_CLI) $(IAR_WORKSPACE)/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm.ewp -build Debug -varfile tools/iar/TI_AM13E230X_SDK_IAR_VARS_$(OS_NAME).custom_argvars
	@$(IAR_CLI) $(IAR_WORKSPACE)/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm.ewp -build Release -varfile tools/iar/TI_AM13E230X_SDK_IAR_VARS_$(OS_NAME).custom_argvars

aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm-clean: ## clean
	@$(IAR_CLI) $(IAR_WORKSPACE)/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm.ewp -clean Debug -varfile tools/iar/TI_AM13E230X_SDK_IAR_VARS_$(OS_NAME).custom_argvars
	@$(IAR_CLI) $(IAR_WORKSPACE)/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm/aes_cbc_256_enc_dec_am13e230x_lp_m33_nortos_iar_arm.ewp -clean Release -varfile tools/iar/TI_AM13E230X_SDK_IAR_VARS_$(OS_NAME).custom_argvars