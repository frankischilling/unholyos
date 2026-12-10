NATIVE_KERNEL_IMAGE_CPP := $(BUILD)/Compiler/NativeKernelImage.cpp.o $(BUILD)/Compiler/NativeKernelImageFile.cpp.o
NATIVE_KERNEL_IMAGE_ASM := $(BUILD)/Compiler/NativeKernelImage.asm.o
NATIVE_KERNEL_IMAGE_OBJECT := $(BUILD)/Compiler/NativeKernelImage.o
NATIVE_KERNEL_IMAGE_MODULE := $(BUILD)/Compiler/NativeKernelImage.BIN
NATIVE_KERNEL_IMAGE_ISO := $(BUILD)/native-kernel-image-test.iso
NATIVE_KERNEL_ELF := $(BUILD)/Kernel/Kernel.elf
NATIVE_KERNEL_IMAGE_TEST := $(BUILD)/Linux/TestNativeKernelImage

$(NATIVE_KERNEL_IMAGE_CPP): $(BUILD)/Compiler/%.cpp.o: Compiler/%.cpp Compiler/NativeKernelImage.hpp Compiler/NativeLink.hpp $(KERNEL_A_HEADERS)
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -fPIC -fcf-protection=none -c -o $@ $<

$(NATIVE_KERNEL_IMAGE_ASM): Compiler/NativeKernelImage.asm Kernel/KernelA.inc
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -f elf64 -o $@ $<

$(NATIVE_KERNEL_IMAGE_OBJECT): $(NATIVE_KERNEL_IMAGE_CPP) $(NATIVE_KERNEL_IMAGE_ASM)
	$(LD) -m elf_x86_64 -r --no-relax --force-group-allocation -o $@ $^

$(NATIVE_KERNEL_IMAGE_MODULE): $(NATIVE_KERNEL_IMAGE_OBJECT) Compiler/NativeKernelImage.bindings $(BIN_TOOL)
	$(BIN_TOOL) $(NATIVE_KERNEL_IMAGE_OBJECT) Compiler/NativeKernelImage.bindings $@

$(NATIVE_KERNEL_IMAGE_ISO): $(LOADER) $(TEST_KERNEL) $(KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(NATIVE_KERNEL_IMAGE_MODULE) $(NATIVE_KERNEL_ELF) $(NATIVE_KERNEL_IMAGE_CPP) $(NATIVE_KERNEL_IMAGE_ASM) $(NATIVE_LINK_TEST_INPUTS) Linux/Fixtures/NativeKernelImageProbe.HC Compiler/MakeNativeKernelImage.mk
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home \
		--file Linux/Fixtures/NativeKernelImageProbe.HC --file $(NATIVE_KERNEL_IMAGE_MODULE) \
		--file $(NATIVE_KERNEL_IMAGE_OBJECT) --file Compiler/NativeKernelImage.bindings \
		--file-at KernelImageCpp.o $(word 1,$(NATIVE_KERNEL_IMAGE_CPP)) \
		--file-at KernelImageFile.o $(word 2,$(NATIVE_KERNEL_IMAGE_CPP)) \
		--file-at KernelImageAsm.o $(NATIVE_KERNEL_IMAGE_ASM) \
		--file $(NATIVE_KERNEL_ELF) --file-at ExpectedKernel.BIN.C $(KERNEL) \
		$(NATIVE_LINK_TEST_MEDIA)

$(NATIVE_KERNEL_IMAGE_TEST): Linux/TestNativeKernelImage.cpp Compiler/NativeKernelImage.cpp Compiler/NativeKernelImage.hpp Compiler/NativeLink.hpp Linux/BootMedia.hpp $(KERNEL_A_HEADERS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ Linux/TestNativeKernelImage.cpp Compiler/NativeKernelImage.cpp

.PHONY: test-native-kernel-image
test-native-kernel-image: $(NATIVE_KERNEL_IMAGE_ISO) $(BOOT_TEST) $(NATIVE_KERNEL_IMAGE_TEST)
	$(NATIVE_KERNEL_IMAGE_TEST) $(NATIVE_KERNEL_ELF) $(KERNEL)
	$(BOOT_TEST) --native-kernel-image "$(QEMU)" $< $(BUILD)/native-kernel-image

test: test-native-kernel-image

-include $(NATIVE_KERNEL_IMAGE_CPP:.o=.d)
