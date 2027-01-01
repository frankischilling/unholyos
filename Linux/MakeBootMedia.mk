# The storage fixtures expect C to exist before their startup jobs run.
$(BUILD)/Linux/KStart32Test.asm.o: Kernel/KStart32.asm Kernel/KernelA.inc Kernel/KCfg.inc Linux/MakeBootMedia.mk
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) $(KCFG_NASMFLAGS) $(AHCI_ASM) \
		$(if $(filter -DKCFG_MOUNT_PRIMARY_HD%,$(KCFG_NASMFLAGS)),,-DKCFG_MOUNT_PRIMARY_HD=1) \
		-g -F dwarf -f elf64 -o $@ $<

ifneq ($(findstring clang,$(CXX)),)
# Keep boot configuration, debugger, parser and editor switches below the DVD loader.
SMALL_SWITCH_OBJ := $(addprefix $(BUILD)/,Kernel/KMain.o Kernel/KDbg.o Kernel/EdLite.o \
	Linux/KernelTest/Kernel/KMain.o Adam/DolDoc/DocPlain.o Adam/DolDoc/DocLink.o \
	Adam/Gr/SpriteNew.o Kernel/StrScan.o Kernel/StrPrint.o)
$(SMALL_SWITCH_OBJ): private KERNEL_CXXFLAGS += -fno-jump-tables
$(filter-out $(BUILD)/Linux/KernelTest/%,$(SMALL_SWITCH_OBJ)): $(BUILD)/%.o: %.UCPP Linux/MakeBootMedia.mk
$(BUILD)/Linux/KernelTest/Kernel/KMain.o: Kernel/KMain.UCPP Linux/MakeBootMedia.mk
endif

NATIVE_CODE := $(ASM_SRC) $(CXX_SRC) $(COMPILER_ASM_SRC) $(COMPILER_CXX_SRC) $(HDD_BOOT_SOURCES)
# The DVD loader, EFI entry and separately loaded build tools have no
# object in the kernel or compiler map. Keep their sources on both media.
BOOT_TOOL_SOURCES := Adam/Opt/Boot/BootDVD.asm Adam/Opt/Boot/BootEFI.asm Adam/Opt/Boot/BootEFI.UCPP \
	Kernel/KCfg.UCPP Kernel/KCfg.asm \
	$(wildcard Compiler/Native/*.UCPP Compiler/Native/*.UHPP Compiler/Native/*.asm)
NATIVE_DIRS := $(sort $(dir $(NATIVE_CODE) $(BOOT_TOOL_SOURCES)))
NATIVE_MAP_SOURCES := $(sort $(NATIVE_CODE) $(BOOT_TOOL_SOURCES) \
	$(patsubst ./%,%,$(wildcard $(addsuffix *.UHPP,$(NATIVE_DIRS)) $(addsuffix *.inc,$(NATIVE_DIRS)))))
# Listing every source twice in the image command exceeds the shell's
# argument limit on the probe DVD. Keep the same guest paths and order.
NATIVE_MAP_LIST := $(BUILD)/Doc/Source/native.list
.PHONY: native-map-inputs
$(NATIVE_MAP_LIST): native-map-inputs
	mkdir -p $(@D)
	@printf '%s\t%s\n' $(foreach src,$(NATIVE_MAP_SOURCES),$(src) $(src)) > $@.tmp
	@if cmp -s $@.tmp $@; then rm $@.tmp; else mv $@.tmp $@; fi

NATIVE_MAP_FILES := $(KERNEL_MAP) $(COMPILER_MAP) $(NATIVE_MAP_SOURCES) $(NATIVE_MAP_LIST)
NATIVE_MAP_ARGS := --compress-at Kernel/Kernel.MAP.Z $(KERNEL_MAP) \
	--compress-at Compiler/Compiler.MAP.Z $(COMPILER_MAP) \
	--file-list $(NATIVE_MAP_LIST)
TEST_NATIVE_MAP_FILES := $(subst $(KERNEL_MAP),$(TEST_KERNEL_MAP),$(NATIVE_MAP_FILES))
TEST_NATIVE_MAP_ARGS := $(subst $(KERNEL_MAP),$(TEST_KERNEL_MAP),$(NATIVE_MAP_ARGS))

COMPILER_TERMINAL_ISO := $(BUILD)/compiler-terminal-test.iso
COMPILER_TERMINAL_EXTRA := $(addprefix Linux/Fixtures/,LexExpressionProbe.HC FixedArrayInitProbe.HC \
	SourceDirectivesProbe.HC PromptPathProbe.HC LaunchPathProbe.HC StreamContextProbe.HC \
	AsmContextProbe.HC LexSavePointProbe.HC \
	SizeOffsetProbe.HC RecordedSize.HC ConfigLayout.HC LexLiteralProbe.HC \
	LexDocumentProbe.HC LexTailProbe.HC LexIndexProbe.HC LexPathProbe.HC LexTokenProbe.HC ZeroWidthDeclProbe.HC UnaryTypesProbe.HC \
	ComputedScalarDerefProbe.HC CharMapProbe.HC ConfigMath.HC ConfigBits.HC)
DSK_PRT_SOURCE_ISO := $(BUILD)/dsk-prt-source-test.iso
DSK_CHK_SOURCE_ISO := $(BUILD)/disk-check-source-test.iso
HASH_LOOKUP_PROBE := Linux/Fixtures/HashLookupProbe.HC
FRAME_PTR_PROBE := Linux/Fixtures/FramePtrProbe.HC
PROCESSOR_INTRINSIC_PROBE := Linux/Fixtures/ProcessorIntrinsicProbe.HC
PROCESSOR_SERVICES_PROBES := $(addprefix Linux/Fixtures/, \
	ProcessorServices.HC ConfigGlobalsProbe.HC BootGlobalsProbe.HC RepOutByte.HC \
	DebugExtensionProbe.HC TimerProfilerProbe.HC KernelMiscProbe.HC MemPhysicalProbe.HC \
	PagePoolProbe.HC DefaultHeapPoolProbe.HC HeapLogProbe.HC MemoryReportProbe.HC \
	ODEImportProbe.HC PromptCompilerProbe.HC CmpControlProbe.HC StackGrowthProbe.HC \
	ComparisonBranchProbe.HC IntegerBranchProbe.HC UnitIncDecProbe.HC CallEncodingProbe.HC \
	CompoundCallProbe.HC ArgumentPushProbe.HC ArgumentValueProbe.HC ArgumentLiteralProbe.HC \
	GlobalOperandProbe.HC StackOperandProbe.HC FrameLayoutProbe.HC LocalInitProbe.HC \
	LocalInitAOTProbe.HC RaxStoreProbe.HC FrameRaxStoreProbe.HC FrameImmediateProbe.HC \
	RaxUpdateProbe.HC RaxMathProbe.HC RaxFrameProbe.HC RaxRegisterProbe.HC \
	RegisterEntryProbe.HC RegisterCopyProbe.HC RecursiveCallProbe.HC RegisterImmediateProbe.HC \
	GlobalIncDecProbe.HC GlobalImmediateProbe.HC RaxPointerProbe.HC HeapExhaustProbe.HC \
	CollectionExhaustProbe.HC HashHeapProbe.HC SourceHeapProbe.HC PrintHeapProbe.HC)
PUBLIC_CALL_PROBE := Linux/Fixtures/PublicCallProbe.HC
SCALAR_DEREF_PROBE := Linux/Fixtures/ScalarDerefProbe.HC
AGGREGATE_SCALAR_PROBE := Linux/Fixtures/AggregateScalarProbe.HC
FRAME_PTR_TEST_ISO := $(BUILD)/frame-ptr-test.iso
PROCESSOR_TEST_ISO := $(BUILD)/processor-services-test.iso
DRIVE_INIT_ISO := $(BUILD)/drive-init-test.iso
DRIVE_INIT_PROBES := $(addprefix Linux/Fixtures/,DriveInitProbe.HC AtaSectorState.HC ISOInitProbe.HC FormatEntryProbe.HC)
DRIVE_INIT_PROBES += Linux/Fixtures/DVDReaderProbe.HC Linux/Fixtures/DriveTableProbe.HC
DRIVE_INIT_PROBES += Linux/Fixtures/DVDTransferErrors.HC Linux/Fixtures/DVDHeapProbe.HC
$(DRIVE_INIT_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(DRIVE_INIT_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(DRIVE_INIT_PROBES))

BOOT_TEST_MEDIA := $(foreach target,$(filter %_ISO,$(.VARIABLES)),$($(target)))
BOOT_PROBE_LISTS := $(addprefix Linux/Fixtures/,ProbeFiles.LST ProbeModules.LST ProbeRaster.LST ProbeClasses.LST ProbeAOT.LST ProbeStorage.LST ProbeRecords.LST ProbeFunctions.LST ProbeAsm.LST ProbeGroups.LST ProbeExports.LST)
BOOT_PROBE_FILES := $(addprefix Linux/Fixtures/,StreamErrorSetup.HC AggregateFillProbe.HC)
# Only the startup DVD should load these exports before the prompt.
$(STARTUP_TEST_ISO): Linux/Fixtures/ForwardArgs.HC Linux/Fixtures/PointerSig.HC
$(STARTUP_TEST_ISO): private COMPILER_ISO_ARGS += --file-at BootForwardArgs.HC Linux/Fixtures/ForwardArgs.HC
$(STARTUP_TEST_ISO): private COMPILER_ISO_ARGS += --file-at BootPointerSig.HC Linux/Fixtures/PointerSig.HC
$(STARTUP_TEST_ISO): Linux/Fixtures/RecordedSize.HC
$(STARTUP_TEST_ISO): private COMPILER_ISO_ARGS += --file-at BootRecordedSize.HC Linux/Fixtures/RecordedSize.HC
PROBE_HEADER = Linux/Fixtures/ProbeHeaders.HH
$(PROCESSOR_TEST_ISO): private PROBE_HEADER = Linux/Fixtures/ProbeServices.HH
$(PROCESSOR_TEST_ISO): Linux/Fixtures/ProbeServices.HH
$(PROCESSOR_TEST_ISO): private COMPILER_ISO_ARGS += --file-at Linux/ProbeBase.HH Linux/Fixtures/ProbeHeaders.HH
PROBE_PROJECT_TOOL := $(BUILD)/Linux/Bootstrap/MakeProbeProject
$(PROBE_PROJECT_TOOL): Linux/Bootstrap/MakeProbeProject.cpp Linux/Fixtures/ProbeSources.inc
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

define probe_project
$(BUILD)/Linux/$(1).HC.PRJ: Linux/Fixtures/$(1).HC $(PROBE_PROJECT_TOOL)
	$(PROBE_PROJECT_TOOL) $$< $$@ $(2)
$(3): $(BUILD)/Linux/$(1).HC.PRJ
$(3): private COMPILER_ISO_ARGS += --file-at Linux/$(1).HC.PRJ $(BUILD)/Linux/$(1).HC.PRJ
endef
$(eval $(call probe_project,AsmCallProbe,HashGenericAdd FramePtrDel ClipLine,$(UASM_AOT_TEST_ISO)))
$(eval $(call probe_project,AdamDCProbe,DCTransform,$(ADAM_STARTUP_TEST_ISO)))
$(eval $(call probe_project,GrScreenAOTProbe,GrScaleZoom,$(ADAM_STARTUP_TEST_ISO)))
$(eval $(call probe_project,WaveformProbe,Saw FullSaw Caw FullCaw Tri FullTri,$(WAVEFORM_TEST_ISO)))
$(eval $(call probe_project,ProcessorServices,SysHlt=_SYS_HLT RepOutU8=_REP_OUT_U8,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,PublicCallProbe,WinToTop WinFocus,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,MemoryReportProbe,CmpCtrlSize,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,TaskPageProbe,MemPagTaskAlloc MemPagTaskFree,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,TaskLinkProbe,TaskQueInsChild TaskFocusNext,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,JobDispatchProbe,JobQueDel JobCtrlInit JobRunOne,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,DefineEntryProbe,SysDefinesLoad UndefinedDefine,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,InterruptEntryProbe,IntFaultHndlrsNew IntCore0TimerHndlr Fault2 IntInit2,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,MemInitProbe,Mem32DevInit Mem32DevIns BIOSTotalMem,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,CPUInitProbe,TSSNew CPUStructInit TaskDel,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,MainInitProbe,SysGlblsInit SysGrInit TimersInit KMain,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,LoadEntryProbe,LoadOneImport LoadPass1 LoadKernel,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,KernelLabelProbe,LoadKernel,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,KeyDevInitProbe,KeyDevInit KDRawPutKey KDRawPutS KDInputFilterPutKey KDInputFilterPutS,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,CtrlAltProbe,CtrlAltDel CtrlAltC CtrlAltD CtrlAltF CtrlAltM CtrlAltN CtrlAltT CtrlAltV CtrlAltX,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,ScanBuildProbe,KbdBuildSC KbdHndlr,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,MousePortProbe,MsHardPktRead MsHardGetType MsHardRst KbdMsRst,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,KeyboardCommandProbe,KbdCmdSend KbdCmdRead KbdLEDsSet KbdMsCmdAck KbdCmdFlush,$(PROCESSOR_TEST_ISO)))
$(eval $(call probe_project,MathHelpersProbe,Min CeilI64,$(MATH_TEST_ISO) $(STARTUP_TEST_ISO)))
$(eval $(call probe_project,MusicPrecision,Play MusicSettingsRst Beat MusicSetNoteLen tM,$(MUSIC_PRECISION_ISO) $(STARTUP_TEST_ISO)))
$(MUSIC_PRECISION_ISO) $(STARTUP_TEST_ISO) $(SPRITE_CURVES_TEST_ISO): Linux/Fixtures/KernelImageEntry.HC
$(MUSIC_PRECISION_ISO) $(STARTUP_TEST_ISO) $(SPRITE_CURVES_TEST_ISO): private COMPILER_ISO_ARGS += \
	--file-at Linux/KernelImageEntry.HC Linux/Fixtures/KernelImageEntry.HC
$(eval $(call probe_project,StrScanProbe,StrScan,$(STRINGS_TEST_ISO) $(STARTUP_TEST_ISO)))
$(eval $(call probe_project,StringUtilitiesProbe,StrFind MStrUtil,$(STRINGS_TEST_ISO) $(STARTUP_TEST_ISO)))
$(eval $(call probe_project,WildMatchProbe,WildMatch,$(STRINGS_TEST_ISO) $(STARTUP_TEST_ISO)))
$(eval $(call probe_project,StringCompareProbe,StrICmp StrNCmp StrNICmp,$(STRINGS_TEST_ISO) $(STARTUP_TEST_ISO)))
$(eval $(call probe_project,PrintBufProbe,SPutChar OutStr MPrintQ MPrintq ArcDetermineCompressionType,$(STRINGS_TEST_ISO) $(STARTUP_TEST_ISO)))
$(eval $(call probe_project,SortEntryProbe,QSort2a QSort2b,$(STRINGS_TEST_ISO) $(STARTUP_TEST_ISO)))
$(eval $(call probe_project,SortFrames,QSort2b,$(STRINGS_TEST_ISO) $(STARTUP_TEST_ISO)))
$(eval $(call probe_project,SegEntryProbe,HasLower HashFunSegFind FunSegCacheAdd FunSegCacheFind StrPrintFunSeg,$(STRINGS_TEST_ISO) $(STARTUP_TEST_ISO)))
$(eval $(call probe_project,SegFields,HashFunSegFind,$(STRINGS_TEST_ISO) $(STARTUP_TEST_ISO)))
BOOT_PROBE_FILES += $(addprefix Linux/Fixtures/,LateImportDecls.HC ShortJumpForward.HC ShortJumpBackward.HC BinFileMissing.HC BinFileMalformed.HC)
BOOT_CFG_TEST_MEDIA := $(addprefix $(BUILD)/,kernel-cfg-test.iso kernel-cfg-ide-test.iso kernel-cfg-explicit-ide-test.iso)

PROBE_SOURCES := $(BUILD)/Linux/ProbeSources.BIN
$(PROBE_SOURCES): $(PROBE_PROJECT_TOOL)
	$< --sources $@

BOOT_PROBE_FILES += $(PROBE_SOURCES)

# Time the HolyC calls in isolation. Only the test kernel writes the
# results to the VM's serial port.
$(BUILD)/MathLeafTime.LST $(BUILD)/LineTime.LST $(BUILD)/SndMixTime.LST: Linux/MakeBootMedia.mk
	mkdir -p $(@D)
	printf '%s\n' $(basename $(@F)) > $@

$(BUILD)/math-time.iso: private TIME_PROBE := MathLeafTime
$(BUILD)/math-time.iso: $(BUILD)/MathLeafTime.LST Linux/Fixtures/MathLeafTime.HC
$(BUILD)/line-time.iso: private TIME_PROBE := LineTime
$(BUILD)/line-time.iso: $(BUILD)/LineTime.LST Linux/Fixtures/LineTime.HC
$(BUILD)/snd-mix-time.iso: private TIME_PROBE := SndMixTime
$(BUILD)/snd-mix-time.iso: $(BUILD)/SndMixTime.LST Linux/Fixtures/SndMixTime.HC
$(BUILD)/math-time.iso $(BUILD)/line-time.iso $(BUILD)/snd-mix-time.iso: $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(PROBE_SOURCES) \
		$(COMPILER_RESOURCE) $(COMPILER_MODULE) $(ADAM_STARTUP_SOURCES) $(ADAM_STARTUP_DOCS) \
		$(GOD_VOCAB) $(STARTUP_DOC)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home \
		--compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --file Linux/Fixtures/$(TIME_PROBE).HC \
		--file-at Linux/ProbeSources.BIN $(PROBE_SOURCES) --file-at Linux/ProbeFiles.LST $(BUILD)/$(TIME_PROBE).LST

$(ISO) $(BOOT_TEST_MEDIA): $(ADAM_STARTUP_SOURCES) $(ADAM_STARTUP_DOCS) $(GOD_VOCAB) Adam/MakeAdam.mk
$(BOOT_TEST_MEDIA): $(BOOT_PROBE_LISTS) $(BOOT_PROBE_FILES) Linux/MakeBootMedia.mk

# Only the services run needs the memory reports and register layout probes.
FRAME_PTR_FILES := $(HASH_LOOKUP_PROBE) $(FRAME_PTR_PROBE) $(PROCESSOR_INTRINSIC_PROBE) \
                   Linux/Fixtures/RestoreRegsProbe.HC $(SCALAR_DEREF_PROBE) $(AGGREGATE_SCALAR_PROBE)
PROCESSOR_FILES := $(PROCESSOR_SERVICES_PROBES) $(PUBLIC_CALL_PROBE) Linux/Fixtures/CallRegisterProbe.HC \
                   Linux/Fixtures/TaskPageProbe.HC Linux/Fixtures/TaskLinkProbe.HC \
                   Linux/Fixtures/KeyDevInitProbe.HC Linux/Fixtures/CtrlAltProbe.HC \
                   Linux/Fixtures/IndexedCallbackProbe.HC Linux/Fixtures/ScanBuildProbe.HC
PROCESSOR_FILES += Linux/Fixtures/MousePortProbe.HC Linux/Fixtures/KeyboardCommandProbe.HC
PROCESSOR_FILES += Linux/Fixtures/JobDispatchProbe.HC
PROCESSOR_FILES += Linux/Fixtures/DefineEntryProbe.HC
PROCESSOR_FILES += Linux/Fixtures/InterruptEntryProbe.HC
PROCESSOR_FILES += Linux/Fixtures/MemInitProbe.HC
PROCESSOR_FILES += Linux/Fixtures/CPUInitProbe.HC
PROCESSOR_FILES += Linux/Fixtures/MainInitProbe.HC
PROCESSOR_FILES += Linux/Fixtures/LoadEntryProbe.HC
PROCESSOR_FILES += Linux/Fixtures/KernelLabelProbe.HC
PROCESSOR_FILES += Linux/Fixtures/CompilerDataProbe.HC
PROCESSOR_FILES += Linux/Fixtures/LexDocumentProbe.HC
PROCESSOR_FILES += Linux/Fixtures/LexTailProbe.HC
PROCESSOR_FILES += Linux/Fixtures/LexIndexProbe.HC
PROCESSOR_FILES += Linux/Fixtures/LexPathProbe.HC
PROCESSOR_FILES += Linux/Fixtures/LexTokenProbe.HC
PROCESSOR_FILES += Linux/Fixtures/CharMapProbe.HC
PROCESSOR_FILES += Linux/Fixtures/PrintCallerProbe.HC
$(FRAME_PTR_TEST_ISO): $(FRAME_PTR_FILES)
$(FRAME_PTR_TEST_ISO): private PROBE_INPUTS := $(FRAME_PTR_FILES)
$(PROCESSOR_TEST_ISO): $(PROCESSOR_FILES)
$(PROCESSOR_TEST_ISO): private PROBE_INPUTS := $(PROCESSOR_FILES)
$(FRAME_PTR_TEST_ISO) $(PROCESSOR_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(FILE_WRITE_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home $(addprefix --file ,$(PROBE_INPUTS) $(FILE_WRITE_PROBE))

$(BOOT_TEST_MEDIA) $(BOOT_CFG_TEST_MEDIA): private COMPILER_ISO_ARGS += $(foreach list,$(BOOT_PROBE_LISTS),--file-at Linux/$(notdir $(list)) $(list))
$(BOOT_TEST_MEDIA) $(BOOT_CFG_TEST_MEDIA): private COMPILER_ISO_ARGS += $(foreach probe,$(BOOT_PROBE_FILES),--file-at Linux/$(notdir $(probe)) $(probe))

LINK_KERNEL = stamp=$$($(BIN_TOOL) --kernel-compile-time) && \
	$(LD) -m elf_x86_64 --build-id=none --gc-sections --defsym=__kernel_compile_time=$$stamp \
	-T Kernel/Kernel.ld -o $@ $(filter %.o,$^)
