KCFG_MODULE := $(BUILD)/Kernel/KCfg.BIN
KCFG_SOURCE := Kernel/KCfg.HH
KCFG_FILES := $(KCFG_MODULE) $(KCFG_SOURCE)
KCFG_ARGS := --file-at Kernel/KCfg.BIN $(KCFG_MODULE) --file-at Kernel/KCfg.HH $(KCFG_SOURCE)

$(BUILD)/Kernel/KCfg.UCPP.o: Kernel/KCfg.UCPP $(NATIVE_KCFG_HEADERS) $(KERNEL_A_HEADERS) Kernel/MakeKCfg.mk
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -fPIC -fcf-protection=none -c -o $@ $<

$(BUILD)/Kernel/KCfg.asm.o: Kernel/KCfg.asm Kernel/KernelA.inc
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -f elf64 -o $@ $<

$(BUILD)/Kernel/KCfg.o: $(BUILD)/Kernel/KCfg.UCPP.o $(BUILD)/Kernel/KCfg.asm.o
	$(LD) -m elf_x86_64 -r --no-relax --force-group-allocation -o $@ $^

$(KCFG_MODULE): $(BUILD)/Kernel/KCfg.o Kernel/KCfg.bindings $(BIN_TOOL)
	$(BIN_TOOL) $< Kernel/KCfg.bindings $@

-include $(BUILD)/Kernel/KCfg.UCPP.d

$(STORAGE_SERVICES_TEST_ISO) $(STORAGE_IO_TEST_ISO): $(KCFG_FILES) Linux/Fixtures/KCfgNative.HC Linux/Fixtures/KCfgChoices.HC
$(STORAGE_SERVICES_TEST_ISO) $(STORAGE_IO_TEST_ISO): private KCFG_TEST_ARGS := $(KCFG_ARGS) --file Linux/Fixtures/KCfgNative.HC --file Linux/Fixtures/KCfgChoices.HC
