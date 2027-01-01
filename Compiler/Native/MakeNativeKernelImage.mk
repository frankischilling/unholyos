NATIVE_KERNEL_IMAGE_CPP := $(BUILD)/Compiler/Native/NativeKernelImage.UCPP.o $(BUILD)/Compiler/Native/NativeKernelImageIO.UCPP.o
NATIVE_KERNEL_IMAGE_ASM := $(BUILD)/Compiler/Native/NativeKernelImage.asm.o
NATIVE_KERNEL_IMAGE_OBJECT := $(BUILD)/Compiler/Native/NativeKernelImage.o
NATIVE_KERNEL_IMAGE_MODULE := $(BUILD)/Compiler/Native/NativeKernelImage.BIN
NATIVE_KERNEL_IMAGE_ISO := $(BUILD)/native-kernel-image-test.iso
NATIVE_KERNEL_ELF := $(BUILD)/Kernel/Kernel.elf
NATIVE_KERNEL_IMAGE_TEST := $(BUILD)/Linux/TestNativeKernelImage
RAW_KERNEL_TEST := $(BUILD)/Linux/TestRawKernelLink
RAW_KERNEL_OBJECTS := $(ASM_OBJ) $(CXX_OBJ)
RAW_KERNEL_ELF := $(BUILD)/RawKernelExpected.elf
RAW_KERNEL_IMAGE := $(BUILD)/RawKernelExpected.BIN.C
RAW_KERNEL_PATHS := $(BUILD)/RawKernelPaths.HC
NATIVE_KCFG := Linux/Fixtures/DocLinkSources/Kernel/KCfg.HC
NATIVE_KCFG_HEADERS := Kernel/KCfgImage.UHPP Kernel/KCfgBoot.UHPP Kernel/KCfg.UHPP Kernel/KStart16.UHPP
NATIVE_KCFG_HEADERS += Kernel/BlkDev/DskAddDev.UHPP Kernel/KCfgMembers.inc Kernel/KCfgExpr.UHPP
$(NATIVE_KERNEL_IMAGE_CPP) $(NATIVE_KERNEL_IMAGE_TEST) $(RAW_KERNEL_TEST): $(NATIVE_KCFG_HEADERS)
$(NATIVE_KERNEL_IMAGE_ISO): $(NATIVE_KCFG) Linux/Fixtures/NativeKernelConfigProbe.HC Demo/AcctExample/TOS/TOSCfg.HC
$(NATIVE_KERNEL_IMAGE_ISO): Linux/Fixtures/KernelProjectRAMCfg.HC Linux/Fixtures/NativeDistroProbe.HC Linux/Fixtures/ConfigPorts.HC
$(NATIVE_KERNEL_IMAGE_ISO): Linux/Fixtures/KCfgLayouts.HC Linux/Fixtures/KCfgLayoutPack.HC Linux/Fixtures/KCfgNumbers.HC
$(NATIVE_KERNEL_IMAGE_ISO): Linux/Fixtures/KCfgNumberPack.HC Linux/Fixtures/KCfgMountPack.HC
$(NATIVE_KERNEL_IMAGE_ISO): $(BUILD)/Kernel/DbgDistro.BIN

$(NATIVE_KERNEL_IMAGE_CPP): $(BUILD)/Compiler/Native/%.UCPP.o: Compiler/Native/%.UCPP Compiler/Native/NativeKernelImage.UHPP Compiler/Native/NativeLink.UHPP $(KERNEL_A_HEADERS)
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -fPIC -fcf-protection=none -c -o $@ $<

$(NATIVE_KERNEL_IMAGE_ASM): Compiler/Native/NativeKernelImage.asm Kernel/KernelA.inc
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -f elf64 -o $@ $<

$(NATIVE_KERNEL_IMAGE_OBJECT): $(NATIVE_KERNEL_IMAGE_CPP) $(NATIVE_KERNEL_IMAGE_ASM)
	$(LD) -m elf_x86_64 -r --no-relax --force-group-allocation -o $@ $^

$(NATIVE_KERNEL_IMAGE_MODULE): $(NATIVE_KERNEL_IMAGE_OBJECT) Compiler/Native/NativeKernelImage.bindings $(BIN_TOOL)
	$(BIN_TOOL) $(NATIVE_KERNEL_IMAGE_OBJECT) Compiler/Native/NativeKernelImage.bindings $@

$(NATIVE_KERNEL_IMAGE_ISO): $(LOADER) $(TEST_KERNEL) $(KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(NATIVE_KERNEL_IMAGE_MODULE) $(NATIVE_KERNEL_ELF) $(NATIVE_KERNEL_IMAGE_CPP) $(NATIVE_KERNEL_IMAGE_ASM) $(NATIVE_LINK_TEST_INPUTS) Linux/Fixtures/NativeKernelImageProbe.HC Compiler/Native/MakeNativeKernelImage.mk
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home \
		--file Linux/Fixtures/NativeKernelImageProbe.HC --file $(NATIVE_KERNEL_IMAGE_MODULE) \
		--dir Account --file $(NATIVE_KCFG) --file Linux/Fixtures/NativeKernelConfigProbe.HC \
		--file Linux/Fixtures/KernelProjectRAMCfg.HC --file Linux/Fixtures/NativeDistroProbe.HC \
		--file Linux/Fixtures/ConfigPorts.HC \
		--file Linux/Fixtures/KCfgLayouts.HC --file Linux/Fixtures/KCfgLayoutPack.HC \
		--file Linux/Fixtures/KCfgNumbers.HC --file Linux/Fixtures/KCfgNumberPack.HC \
		--file Linux/Fixtures/KCfgMountPack.HC \
		--compress-at DbgDistro.BIN.Z $(BUILD)/Kernel/DbgDistro.BIN \
		--file Demo/AcctExample/TOS/TOSCfg.HC \
		--file $(NATIVE_KERNEL_IMAGE_OBJECT) --file Compiler/Native/NativeKernelImage.bindings \
		--file-at KernelImageCpp.o $(word 1,$(NATIVE_KERNEL_IMAGE_CPP)) \
		--file-at KernelImageFile.o $(word 2,$(NATIVE_KERNEL_IMAGE_CPP)) \
		--file-at KernelImageAsm.o $(NATIVE_KERNEL_IMAGE_ASM) \
		--file $(NATIVE_KERNEL_ELF) --file-at ExpectedKernel.BIN.C $(KERNEL) \
		$(NATIVE_LINK_TEST_MEDIA)

$(NATIVE_KERNEL_IMAGE_TEST): Linux/TestNativeKernelImage.cpp $(HOST_BOOT)/NativeKernelImage.o Compiler/Native/NativeKernelImage.UHPP Compiler/Native/NativeLink.UHPP Linux/BootMedia.hpp $(KERNEL_A_HEADERS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ Linux/TestNativeKernelImage.cpp $(HOST_BOOT)/NativeKernelImage.o

# Pack the images once per run. Each boot reads a finished image and
# writes to its own directory, so Make can use any free job slots.
PACKED_KERNEL_DIR := $(BUILD)/native-kernel-image
PACKED_KERNEL_INPUTS := $(NATIVE_KERNEL_IMAGE_ISO) $(BOOT_TEST) $(NATIVE_KERNEL_IMAGE_TEST)
PACKED_KERNEL_BOOTS := test-packed-kernel-accounts test-packed-kernel-config
PACKED_SIZE_BOOTS := $(addprefix test-packed-kernel-sizes-,Distro Numbers Mount)
.PHONY: test-packed-kernel-sizes $(PACKED_SIZE_BOOTS)
.PHONY: test-native-kernel-image test-native-kernel-pack $(PACKED_KERNEL_BOOTS) test-packed-drives test-packed-debug
test-native-kernel-pack: $(PACKED_KERNEL_INPUTS)
	$(NATIVE_KERNEL_IMAGE_TEST) $(NATIVE_KERNEL_ELF) $(KERNEL)
	$(BOOT_TEST) --native-kernel-pack "$(QEMU)" $< $(PACKED_KERNEL_DIR)

$(PACKED_KERNEL_BOOTS): test-%: test-native-kernel-pack
	$(BOOT_TEST) --$* "$(QEMU)" $(PACKED_KERNEL_DIR)

test-packed-kernel-sizes: $(PACKED_SIZE_BOOTS)

$(PACKED_SIZE_BOOTS): test-packed-kernel-sizes-%: test-native-kernel-pack
	$(BOOT_TEST) --packed-kernel-sizes "$(QEMU)" $* $(PACKED_KERNEL_DIR)

test-packed-drives: test-native-kernel-pack
	$(BOOT_TEST) --boot-ram-drives "$(QEMU)" $(PACKED_KERNEL_DIR)/Drives.ISO.C $(PACKED_KERNEL_DIR)/drives

test-packed-debug: test-native-kernel-pack
	$(BOOT_TEST) --debug-embedded "$(QEMU)" $(PACKED_KERNEL_DIR)/Debug.ISO.C $(PACKED_KERNEL_DIR)/debug-redsea
	$(BOOT_TEST) --debug-embedded "$(QEMU)" $(PACKED_KERNEL_DIR)/Debug.ISO $(PACKED_KERNEL_DIR)/debug-iso9660

# List the files here too so TestPlan --inputs can prepare the first batch.
test-native-kernel-image: $(PACKED_KERNEL_INPUTS) $(PACKED_KERNEL_BOOTS) test-packed-kernel-sizes \
                          test-packed-drives test-packed-debug

test: test-native-kernel-image

$(RAW_KERNEL_TEST): Linux/TestRawKernelLink.cpp Compiler/Native/NativeLink.UCPP Compiler/Native/NativeKernelImage.UCPP Compiler/Native/NativeLink.UHPP Compiler/Native/NativeKernelImage.UHPP Linux/BootMedia.hpp $(KERNEL_A_HEADERS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ -x c++ $(filter %.cpp %.UCPP,$^)

$(RAW_KERNEL_ELF) $(RAW_KERNEL_IMAGE) $(RAW_KERNEL_PATHS) &: $(RAW_KERNEL_TEST) $(RAW_KERNEL_OBJECTS) $(NATIVE_KERNEL_ELF) $(BIN_TOOL)
	$(RAW_KERNEL_TEST) $(BUILD) $(NATIVE_KERNEL_ELF) $(RAW_KERNEL_ELF) $(RAW_KERNEL_IMAGE) $(RAW_KERNEL_PATHS) $(RAW_KERNEL_OBJECTS)
	$(BIN_TOOL) --kernel-image $(RAW_KERNEL_ELF) $(BUILD)/RawKernelHost.BIN.C
	cmp $(RAW_KERNEL_IMAGE) $(BUILD)/RawKernelHost.BIN.C

$(RAW_COMPILER_ISO): $(RAW_KERNEL_ELF) $(RAW_KERNEL_IMAGE) $(RAW_KERNEL_PATHS) $(NATIVE_KERNEL_IMAGE_MODULE) $(NATIVE_KERNEL_IMAGE_CPP) $(NATIVE_KERNEL_IMAGE_ASM) Linux/Fixtures/NativeRawKernelProbe.HC Compiler/Native/MakeNativeKernelImage.mk

-include $(NATIVE_KERNEL_IMAGE_CPP:.o=.d)
