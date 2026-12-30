# MakeBootMedia.mk collects the ISO names before this file is included.
SOURCE_MAP_PROBES := $(addprefix Linux/Fixtures/,SourceMapProbe.HC SourceRangeProbe.HC \
	ExternMapProbe.HC ExternFrameProbe.HC FunctionSizeProbe.HC ForwardArgs.HC PointerSig.HC AsmMapOrderProbe.HC \
	FrameLineProbe.HC BranchLineProbe.HC \
	LabelLineProbe.HC StoreLineProbe.HC SwitchMapProbe.HC FoldLineProbe.HC \
	FloatLineProbe.HC DecBranchProbe.HC EmptyUpdateProbe.HC \
	FloatStoreProbe.HC FloatUpdateProbe.HC LeftOperandProbe.HC PointerOperandProbe.HC \
	RankProbe.HC ArgumentFrameProbe.HC SegmentStoreProbe.HC \
	AsmLocalProbe.HC ConditionFieldProbe.HC \
	DeadLabelProbe.HC OperatorLineProbe.HC LabelFlowProbe.HC BitOperandProbe.HC \
	InlineMapProbe.HC CallFrameProbe.HC \
	FrameViewProbe.HC SubRegProbe.HC QueueFrameProbe.HC IndexFrameProbe.HC \
	AliasFrameProbe.HC MaskBranchProbe.HC WordBitProbe.HC ExprMapProbe.HC \
	FunSegCacheProbe.HC StackProbe.HC StackEndProbe.HC UnholyCPPMapProbe.HC KeySourceProbe.HC \
	KeyMapTargets.HC KeyTargetLines.HC \
	PrivateMapProbe.HC SpawnCallers.HC MapFileErrors.HC DocLineOutput.HC)

$(SOURCE_MAP_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) \
		$(SOURCE_MAP_PROBES) $(TEST_NATIVE_MAP_FILES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(SOURCE_MAP_PROBES)) $(TEST_NATIVE_MAP_ARGS)

.PHONY: test-source-map test-native-source-map
test-source-map: $(SOURCE_MAP_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --source-map "$(QEMU)" $(SOURCE_MAP_TEST_ISO)

NATIVE_BODY_TEST := $(BUILD)/Linux/Bootstrap/TestNativeBodies
$(NATIVE_BODY_TEST): Linux/Bootstrap/TestNativeBodies.cpp Kernel/NativeSourceMap.UHPP Linux/BootMedia.hpp \
                     Linux/Bootstrap/NativeBodyName.hpp Linux/Bootstrap/MapLinks.hpp Adam/DolDoc/DocLinkIndex.UHPP
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

.PHONY: test-native-bodies
test-native-bodies: $(NATIVE_BODY_TEST) $(NATIVE_MAP_FILES) $(TEST_KERNEL_MAP) $(HDD_KERNEL_MAP) $(DOC_LINK_SYMBOLS)
	$< $(NATIVE_MAP_LIST) $(DOC_LINK_SYMBOLS) $(KERNEL_MAP) $(TEST_KERNEL_MAP) $(HDD_KERNEL_MAP) $(COMPILER_MAP)

test-native-source-map: $(SOURCE_MAP_TEST_ISO) $(BOOT_TEST) test-native-bodies
	$(BOOT_TEST) --native-source-map "$(QEMU)" $(SOURCE_MAP_TEST_ISO)

test: test-source-map test-native-source-map
