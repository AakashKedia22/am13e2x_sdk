
export: aes_ctr_256_enc_dec_am13e230x_lp_m33_nortos_ti_arm_clang-export
build: aes_ctr_256_enc_dec_am13e230x_lp_m33_nortos_ti_arm_clang-build
clean: aes_ctr_256_enc_dec_am13e230x_lp_m33_nortos_ti_arm_clang-clean

aes_ctr_256_enc_dec_am13e230x_lp_m33_nortos_ti_arm_clang-export: ## export
	@echo exporting aes_ctr_256_enc_dec_am13e230x_lp_m33_nortos_ti_arm_clang
	@$(MKDIR) $(CCS_WORKSPACE)
	@$(CCS_CLI) -workspace $(CCS_WORKSPACE) -application projectCreate -ccs.projectSpec examples/driverlib/aes/aes_ctr_256_enc_dec/am13e230x_lp/m33_nortos/ti_arm_clang/example.projectspec -ccs.overwrite full

aes_ctr_256_enc_dec_am13e230x_lp_m33_nortos_ti_arm_clang-build: aes_ctr_256_enc_dec_am13e230x_lp_m33_nortos_ti_arm_clang-clean
aes_ctr_256_enc_dec_am13e230x_lp_m33_nortos_ti_arm_clang-build: ## build
	@$(CCS_CLI) -workspace $(CCS_WORKSPACE) \
		-application projectBuild -ccs.projects aes_ctr_256_enc_dec_am13e230x_lp_m33_nortos_ti_arm_clang -ccs.configuration Release
	@$(CCS_CLI) -workspace $(CCS_WORKSPACE) \
		-application projectBuild -ccs.projects aes_ctr_256_enc_dec_am13e230x_lp_m33_nortos_ti_arm_clang -ccs.configuration Debug

aes_ctr_256_enc_dec_am13e230x_lp_m33_nortos_ti_arm_clang-clean: ## clean
	@$(CCS_CLI) -workspace $(CCS_WORKSPACE) \
	    -application projectBuild -ccs.projects aes_ctr_256_enc_dec_am13e230x_lp_m33_nortos_ti_arm_clang -ccs.configuration Release -ccs.clean
	@$(CCS_CLI) -workspace $(CCS_WORKSPACE) \
		-application projectBuild -ccs.projects aes_ctr_256_enc_dec_am13e230x_lp_m33_nortos_ti_arm_clang -ccs.configuration Debug -ccs.clean
