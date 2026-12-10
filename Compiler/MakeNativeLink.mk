NATIVE_LINK_CPP := $(BUILD)/Compiler/NativeLink.cpp.o $(BUILD)/Compiler/NativeLinkFile.cpp.o
NATIVE_LINK_ASM := $(BUILD)/Compiler/NativeLink.asm.o
NATIVE_LINK_OBJECT := $(BUILD)/Compiler/NativeLink.o
NATIVE_LINK_MODULE := $(BUILD)/Compiler/NativeLink.BIN
NATIVE_LINK_TEST_ISO := $(BUILD)/native-link-test.iso
NATIVE_WEAK_NAMES := Consumer First Second Strong Required Direct
NATIVE_WEAK_CPP := $(foreach name,$(NATIVE_WEAK_NAMES),$(BUILD)/Linux/Fixtures/NativeWeak$(name).cpp.o)
NATIVE_WEAK_ENTRY := $(BUILD)/Linux/Fixtures/NativeWeakEntry.asm.o
NATIVE_WEAK_DIR := $(BUILD)/Linux/Fixtures
NATIVE_WEAK_BINDINGS := Linux/Fixtures/NativeWeak.bindings
NATIVE_WEAK_JOINED := $(addprefix $(NATIVE_WEAK_DIR)/Weak,$(addsuffix .o,First Second Strong))
NATIVE_WEAK_MODULES := $(NATIVE_WEAK_JOINED:.o=.BIN)
NATIVE_COMDAT_DIR := $(BUILD)/Linux/Fixtures
NATIVE_COMDAT_NAMES := Consumer First Second
NATIVE_COMDAT_CPP := $(foreach name,$(NATIVE_COMDAT_NAMES),$(NATIVE_COMDAT_DIR)/NativeComdat$(name).cpp.o)
NATIVE_COMDAT_ENTRY := $(NATIVE_COMDAT_DIR)/NativeComdatEntry.asm.o
NATIVE_COMDAT_BINDINGS := Linux/Fixtures/NativeComdat.bindings
NATIVE_COMDAT_JOINED := $(NATIVE_COMDAT_DIR)/ComdatJoinedA.o $(NATIVE_COMDAT_DIR)/ComdatJoinedB.o
NATIVE_COMDAT_MODULES := $(NATIVE_COMDAT_JOINED:.o=.BIN)
NATIVE_COMDAT_TEST := $(BUILD)/Linux/TestNativeComdat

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

$(NATIVE_WEAK_CPP): $(BUILD)/Linux/Fixtures/%.cpp.o: Linux/Fixtures/%.cpp
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -fPIC -fcf-protection=none -c -o $@ $<

$(NATIVE_WEAK_ENTRY): Linux/Fixtures/NativeWeakEntry.asm
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -f elf64 -o $@ $<

$(NATIVE_WEAK_DIR)/WeakFirst.o: $(NATIVE_WEAK_ENTRY) $(word 1,$(NATIVE_WEAK_CPP)) $(word 2,$(NATIVE_WEAK_CPP)) $(word 3,$(NATIVE_WEAK_CPP))
	$(LD) -m elf_x86_64 -r --no-relax -o $@ $^

$(NATIVE_WEAK_DIR)/WeakSecond.o: $(NATIVE_WEAK_ENTRY) $(word 1,$(NATIVE_WEAK_CPP)) $(word 3,$(NATIVE_WEAK_CPP)) $(word 2,$(NATIVE_WEAK_CPP))
	$(LD) -m elf_x86_64 -r --no-relax -o $@ $^

$(NATIVE_WEAK_DIR)/WeakStrong.o: $(NATIVE_WEAK_ENTRY) $(word 1,$(NATIVE_WEAK_CPP)) $(word 2,$(NATIVE_WEAK_CPP)) $(word 4,$(NATIVE_WEAK_CPP)) $(word 3,$(NATIVE_WEAK_CPP))
	$(LD) -m elf_x86_64 -r --no-relax -o $@ $^

$(NATIVE_WEAK_MODULES): %.BIN: %.o $(NATIVE_WEAK_BINDINGS) $(BIN_TOOL)
	$(BIN_TOOL) $< $(NATIVE_WEAK_BINDINGS) $@

$(NATIVE_COMDAT_CPP): $(BUILD)/Linux/Fixtures/%.cpp.o: Linux/Fixtures/%.cpp Linux/Fixtures/NativeComdatShared.hpp
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -fPIC -fcf-protection=none -c -o $@ $<

$(NATIVE_COMDAT_ENTRY): Linux/Fixtures/NativeComdatEntry.asm
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -f elf64 -o $@ $<

$(NATIVE_COMDAT_DIR)/ComdatJoinedA.o: $(NATIVE_COMDAT_ENTRY) $(NATIVE_COMDAT_CPP)
	$(LD) -m elf_x86_64 -r --no-relax --force-group-allocation -o $@ $^

$(NATIVE_COMDAT_DIR)/ComdatJoinedB.o: $(NATIVE_COMDAT_ENTRY) $(word 1,$(NATIVE_COMDAT_CPP)) $(word 3,$(NATIVE_COMDAT_CPP)) $(word 2,$(NATIVE_COMDAT_CPP))
	$(LD) -m elf_x86_64 -r --no-relax --force-group-allocation -o $@ $^

$(NATIVE_COMDAT_MODULES): %.BIN: %.o $(NATIVE_COMDAT_BINDINGS) $(BIN_TOOL)
	$(BIN_TOOL) $< $(NATIVE_COMDAT_BINDINGS) $@

$(NATIVE_COMDAT_TEST): Linux/TestNativeComdat.cpp Compiler/NativeLink.cpp Compiler/NativeLink.hpp Linux/BootMedia.hpp $(KERNEL_A_HEADERS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $(filter %.cpp,$^)

NATIVE_LINK_TEST_INPUTS := $(NATIVE_LINK_MODULE) $(COMPILER_MODULE) $(HOST_MODULE) \
	$(NATIVE_LINK_CPP) $(NATIVE_LINK_ASM) $(HOST_MODULE_CPP) $(HOST_MODULE_ASM) \
	$(NATIVE_WEAK_CPP) $(NATIVE_WEAK_ENTRY) $(NATIVE_WEAK_MODULES) $(NATIVE_WEAK_BINDINGS) Linux/Fixtures/NativeWeakProbe.HC \
	$(NATIVE_COMDAT_CPP) $(NATIVE_COMDAT_ENTRY) $(NATIVE_COMDAT_MODULES) $(NATIVE_COMDAT_BINDINGS) Linux/Fixtures/NativeComdatProbe.HC \
	Linux/Fixtures/NativeLinkProbe.HC Linux/Fixtures/NativeLinkMultiProbe.HC Compiler/MakeNativeLink.mk
NATIVE_LINK_TEST_MEDIA := --file Linux/Fixtures/NativeLinkProbe.HC --file $(NATIVE_LINK_MODULE) --file $(NATIVE_LINK_OBJECT) --file Compiler/NativeLink.bindings \
		--file $(COMPILER_OBJECT) --file $(COMPILER_BINDINGS) --file $(HOST_MODULE_OBJECT) --file $(HOST_MODULE_BINDINGS) --file $(HOST_MODULE) \
		--file Linux/Fixtures/NativeLinkMultiProbe.HC \
		--file-at Compiler/NativeLink.BIN $(NATIVE_LINK_MODULE) \
		--file-at NativeLinkCpp.o $(word 1,$(NATIVE_LINK_CPP)) --file-at NativeLinkFile.o $(word 2,$(NATIVE_LINK_CPP)) \
		--file-at NativeLinkAsm.o $(NATIVE_LINK_ASM) --file-at HostModuleCpp.o $(HOST_MODULE_CPP) --file-at HostModuleAsm.o $(HOST_MODULE_ASM)
NATIVE_LINK_TEST_MEDIA += --file Linux/Fixtures/NativeWeakProbe.HC --file $(NATIVE_WEAK_BINDINGS) \
		--file-at WeakEntry.o $(NATIVE_WEAK_ENTRY) \
		$(foreach name,$(NATIVE_WEAK_NAMES),--file-at NativeWeak$(name).o $(NATIVE_WEAK_DIR)/NativeWeak$(name).cpp.o) \
		$(foreach file,$(NATIVE_WEAK_JOINED) $(NATIVE_WEAK_MODULES),--file $(file))
NATIVE_LINK_TEST_MEDIA += --file Linux/Fixtures/NativeComdatProbe.HC --file $(NATIVE_COMDAT_BINDINGS) \
		--file-at ComdatEntry.o $(NATIVE_COMDAT_ENTRY) \
		$(foreach name,$(NATIVE_COMDAT_NAMES),--file-at Comdat$(name).o $(NATIVE_COMDAT_DIR)/NativeComdat$(name).cpp.o) \
		$(foreach file,$(NATIVE_COMDAT_JOINED) $(NATIVE_COMDAT_MODULES),--file $(file))

$(NATIVE_LINK_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(NATIVE_LINK_TEST_INPUTS)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(NATIVE_LINK_TEST_MEDIA)

.PHONY: test-native-link
test-native-link: $(NATIVE_LINK_TEST_ISO) $(BOOT_TEST) $(MAKE_BIN_TEST) $(NATIVE_COMDAT_TEST)
	$(MAKE_BIN_TEST) --weak $(BIN_TOOL) $(NATIVE_WEAK_DIR) $(NATIVE_WEAK_BINDINGS) $(BUILD)/weak-bin-test
	$(NATIVE_COMDAT_TEST) $(NATIVE_COMDAT_ENTRY) $(NATIVE_COMDAT_CPP) $(NATIVE_COMDAT_BINDINGS)
	$(BOOT_TEST) --native-link "$(QEMU)" $< $(BUILD)/native-link

test: test-native-link

-include $(NATIVE_LINK_CPP:.o=.d)
