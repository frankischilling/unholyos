NATIVE_LINK_CPP := $(BUILD)/Compiler/NativeLink.cpp.o $(BUILD)/Compiler/NativeLinkFile.cpp.o
NATIVE_LINK_ASM := $(BUILD)/Compiler/NativeLink.asm.o
NATIVE_LINK_OBJECT := $(BUILD)/Compiler/NativeLink.o
NATIVE_LINK_MODULE := $(BUILD)/Compiler/NativeLink.BIN
NATIVE_LINK_TEST_ISO := $(BUILD)/native-link-test.iso

$(NATIVE_LINK_CPP): $(BUILD)/Compiler/%.cpp.o: Compiler/%.cpp Compiler/NativeLink.hpp $(KERNEL_A_HEADERS)
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -fPIC -fcf-protection=none -c -o $@ $<

$(NATIVE_LINK_ASM): Compiler/NativeLink.asm Kernel/KernelA.inc
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -f elf64 -o $@ $<

$(NATIVE_LINK_OBJECT): $(NATIVE_LINK_CPP) $(NATIVE_LINK_ASM)
	$(LD) -m elf_x86_64 -r --no-relax --force-group-allocation -o $@ $^

$(NATIVE_LINK_MODULE): $(NATIVE_LINK_OBJECT) Compiler/NativeLink.bindings $(BIN_TOOL)
	$(BIN_TOOL) $(NATIVE_LINK_OBJECT) Compiler/NativeLink.bindings $@

NATIVE_LINK_TEST_INPUTS := $(NATIVE_LINK_MODULE) $(COMPILER_MODULE) $(HOST_MODULE) \
	$(NATIVE_LINK_CPP) $(NATIVE_LINK_ASM) $(HOST_MODULE_CPP) $(HOST_MODULE_ASM) \
	Linux/Fixtures/NativeLinkProbe.HC Linux/Fixtures/NativeLinkMultiProbe.HC Compiler/MakeNativeLink.mk
NATIVE_LINK_TEST_MEDIA := --file Linux/Fixtures/NativeLinkProbe.HC --file $(NATIVE_LINK_MODULE) --file $(NATIVE_LINK_OBJECT) --file Compiler/NativeLink.bindings \
		--file $(COMPILER_OBJECT) --file $(COMPILER_BINDINGS) --file $(HOST_MODULE_OBJECT) --file $(HOST_MODULE_BINDINGS) --file $(HOST_MODULE) \
		--file Linux/Fixtures/NativeLinkMultiProbe.HC \
		--file-at Compiler/NativeLink.BIN $(NATIVE_LINK_MODULE) \
		--file-at NativeLinkCpp.o $(word 1,$(NATIVE_LINK_CPP)) --file-at NativeLinkFile.o $(word 2,$(NATIVE_LINK_CPP)) \
		--file-at NativeLinkAsm.o $(NATIVE_LINK_ASM) --file-at HostModuleCpp.o $(HOST_MODULE_CPP) --file-at HostModuleAsm.o $(HOST_MODULE_ASM)

$(NATIVE_LINK_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(NATIVE_LINK_TEST_INPUTS)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(NATIVE_LINK_TEST_MEDIA)

.PHONY: test-native-link
test-native-link: $(NATIVE_LINK_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --native-link "$(QEMU)" $< $(BUILD)/native-link

test: test-native-link

-include $(NATIVE_LINK_CPP:.o=.d)
