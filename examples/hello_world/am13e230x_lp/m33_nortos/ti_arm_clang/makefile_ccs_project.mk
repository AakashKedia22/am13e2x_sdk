
export: hello_world_am13e230x_lp_m33_nortos_ti_arm_clang-export
build: hello_world_am13e230x_lp_m33_nortos_ti_arm_clang-build
clean: hello_world_am13e230x_lp_m33_nortos_ti_arm_clang-clean

hello_world_am13e230x_lp_m33_nortos_ti_arm_clang-export: ## export
	@echo exporting hello_world_am13e230x_lp_m33_nortos_ti_arm_clang
	@$(MKDIR) $(CCS_WORKSPACE)
	@$(CCS_CLI) -workspace $(CCS_WORKSPACE) -application projectCreate -ccs.projectSpec examples/hello_world/am13e230x_lp/m33_nortos/ti_arm_clang/example.projectspec -ccs.overwrite full

hello_world_am13e230x_lp_m33_nortos_ti_arm_clang-build: hello_world_am13e230x_lp_m33_nortos_ti_arm_clang-clean
hello_world_am13e230x_lp_m33_nortos_ti_arm_clang-build: ## build
	@$(CCS_CLI) -workspace $(CCS_WORKSPACE) \
		-application projectBuild -ccs.projects hello_world_am13e230x_lp_m33_nortos_ti_arm_clang -ccs.configuration Release
	@$(CCS_CLI) -workspace $(CCS_WORKSPACE) \
		-application projectBuild -ccs.projects hello_world_am13e230x_lp_m33_nortos_ti_arm_clang -ccs.configuration Debug

hello_world_am13e230x_lp_m33_nortos_ti_arm_clang-clean: ## clean
	@$(CCS_CLI) -workspace $(CCS_WORKSPACE) \
	    -application projectBuild -ccs.projects hello_world_am13e230x_lp_m33_nortos_ti_arm_clang -ccs.configuration Release -ccs.clean
	@$(CCS_CLI) -workspace $(CCS_WORKSPACE) \
		-application projectBuild -ccs.projects hello_world_am13e230x_lp_m33_nortos_ti_arm_clang -ccs.configuration Debug -ccs.clean
