COMPILER_TERMINAL_ISO := $(BUILD)/compiler-terminal-test.iso
COMPILER_TERMINAL_EXTRA := $(addprefix Linux/Fixtures/,LexExpressionProbe.HC FixedArrayInitProbe.HC \
	SourceDirectivesProbe.HC LexSavePointProbe.HC SizeOffsetProbe.HC LexLiteralProbe.HC \
	ZeroWidthDeclProbe.HC UnaryTypesProbe.HC ComputedScalarDerefProbe.HC)
DSK_PRT_SOURCE_ISO := $(BUILD)/dsk-prt-source-test.iso
DSK_CHK_SOURCE_ISO := $(BUILD)/disk-check-source-test.iso
BOOT_TEST_MEDIA := $(foreach target,$(filter %_ISO,$(.VARIABLES)),$($(target)))
BOOT_PROBE_LISTS := $(addprefix Linux/Fixtures/,ProbeFiles.LST ProbeModules.LST ProbeRaster.LST ProbeClasses.LST ProbeAOT.LST ProbeStorage.LST ProbeRecords.LST ProbeFunctions.LST ProbeAsm.LST ProbeGroups.LST ProbeExports.LST)
BOOT_PROBE_FILES := $(addprefix Linux/Fixtures/,StreamErrorSetup.HC AggregateFillProbe.HC)
BOOT_PROBE_FILES += $(addprefix Linux/Fixtures/,LateImportDecls.HC ShortJumpForward.HC ShortJumpBackward.HC BinFileMissing.HC BinFileMalformed.HC)
BOOT_CFG_TEST_MEDIA := $(addprefix $(BUILD)/,kernel-cfg-test.iso kernel-cfg-ide-test.iso kernel-cfg-explicit-ide-test.iso)

$(ISO) $(BOOT_TEST_MEDIA): $(ADAM_STARTUP_SOURCES) $(ADAM_STARTUP_DOCS) $(GOD_VOCAB) Adam/MakeAdam.mk
$(BOOT_TEST_MEDIA): $(BOOT_PROBE_LISTS) $(BOOT_PROBE_FILES) Linux/MakeBootMedia.mk
$(BOOT_TEST_MEDIA) $(BOOT_CFG_TEST_MEDIA): private COMPILER_ISO_ARGS += $(foreach list,$(BOOT_PROBE_LISTS),--file-at Linux/$(notdir $(list)) $(list))
$(BOOT_TEST_MEDIA) $(BOOT_CFG_TEST_MEDIA): private COMPILER_ISO_ARGS += $(foreach probe,$(BOOT_PROBE_FILES),--file-at Linux/$(notdir $(probe)) $(probe))

LINK_KERNEL = stamp=$$($(BIN_TOOL) --kernel-compile-time) && \
	$(LD) -m elf_x86_64 --build-id=none --gc-sections --defsym=__kernel_compile_time=$$stamp \
	-T Kernel/Kernel.ld -o $@ $(filter %.o,$^)
