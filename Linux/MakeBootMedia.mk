BOOT_TEST_MEDIA := $(foreach target,$(filter %_ISO,$(.VARIABLES)),$($(target)))
BOOT_PROBE_LISTS := $(addprefix Linux/Fixtures/,ProbeFiles.LST ProbeModules.LST ProbeRaster.LST ProbeClasses.LST ProbeAOT.LST ProbeStorage.LST ProbeRecords.LST ProbeFunctions.LST ProbeAsm.LST)
BOOT_CFG_TEST_MEDIA := $(addprefix $(BUILD)/,kernel-cfg-test.iso kernel-cfg-ide-test.iso kernel-cfg-explicit-ide-test.iso)

$(ISO) $(BOOT_TEST_MEDIA): $(ADAM_STARTUP_SOURCES) $(ADAM_STARTUP_DOCS) $(GOD_VOCAB) Adam/MakeAdam.mk
$(BOOT_TEST_MEDIA): $(BOOT_PROBE_LISTS) Linux/MakeBootMedia.mk
$(BOOT_TEST_MEDIA) $(BOOT_CFG_TEST_MEDIA): private COMPILER_ISO_ARGS += $(foreach list,$(BOOT_PROBE_LISTS),--file-at Linux/$(notdir $(list)) $(list))
