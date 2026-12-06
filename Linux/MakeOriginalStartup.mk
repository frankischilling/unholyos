.PHONY: original-startup-iso original-startup-hd test-original-startup

ifeq ($(strip $(TEMPLEOS_STARTUP_ROOT)),)
original-startup-iso original-startup-hd test-original-startup:
	$(error Set TEMPLEOS_STARTUP_ROOT to the pinned TempleOS source directory)
else
ORIGINAL_STARTUP_ISO := $(BUILD)/unholyos-original-startup.iso
ORIGINAL_STARTUP_HDD := $(BUILD)/unholyos-original-startup-hd.img
ORIGINAL_STARTUP_OBJ := $(BUILD)/Kernel/StartOSOriginal.o
ORIGINAL_STARTUP_ELF := $(BUILD)/Kernel/OriginalStartup.elf
ORIGINAL_STARTUP_HDD_ELF := $(BUILD)/Kernel/OriginalStartupHD.elf
ORIGINAL_STARTUP_KERNEL := $(BUILD)/Kernel/OriginalStartup.BIN.C
ORIGINAL_STARTUP_HDD_KERNEL := $(BUILD)/Kernel/OriginalStartupHD.BIN.C
ORIGINAL_STARTUP_MAP := $(BUILD)/Kernel/OriginalStartup.MAP
ORIGINAL_STARTUP_HDD_MAP := $(BUILD)/Kernel/OriginalStartupHD.MAP

OriginalHolyCSources = $(wildcard $(1)*.HC $(1)*.HH) \
	$(foreach dir,$(wildcard $(1)*/),$(call OriginalHolyCSources,$(dir)))
ORIGINAL_ADAM_SOURCES := $(patsubst $(TEMPLEOS_STARTUP_ROOT)/%,%,$(call OriginalHolyCSources,$(TEMPLEOS_STARTUP_ROOT)/Adam/))
ORIGINAL_ADAM_EXTRA := $(filter-out $(ADAM_STARTUP_SOURCES) $(DVD_INSTALLER_HC) $(DSK_PRT_HC) $(DSK_CHK_HC) $(HEAP_LOG_HC) $(MEM_REP_HC) Adam/DevInfo.HC,$(ORIGINAL_ADAM_SOURCES))
ORIGINAL_STARTUP_SOURCES := StartOS.HC Kernel/KernelA.HH Compiler/CompilerA.HH \
	Kernel/KernelB.HH Kernel/KernelC.HH Compiler/CompilerB.HH
ORIGINAL_HOME_SOURCES := MakeHome.HC HomeSys.HC HomeLocalize.HC HomeKeyPlugIns.HC HomeWrappers.HC
ORIGINAL_MEDIA_SOURCES := $(ORIGINAL_ADAM_SOURCES) $(ORIGINAL_STARTUP_SOURCES) $(ORIGINAL_HOME_SOURCES)
ORIGINAL_MEDIA_ARGS = $(DISTRO_ARGS) $(subst $(KERNEL_MAP),$(ORIGINAL_MEDIA_MAP),$(NATIVE_MAP_ARGS)) \
	$(foreach path,$(ORIGINAL_ADAM_EXTRA) $(ORIGINAL_STARTUP_SOURCES),--file-at $(path) "$(ADAM_STARTUP_ROOT)$(path)") \
	$(foreach path,$(ORIGINAL_HOME_SOURCES),--file-at Home/$(path) "$(ADAM_STARTUP_ROOT)$(path)")

$(ORIGINAL_STARTUP_OBJ): StartOS.cpp $(KERNEL_A_HEADERS) Kernel/KernelB.hpp Adam/Gr/GrGlbls.hpp Compiler/CompilerA.hpp Makefile Linux/MakeOriginalStartup.mk
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS:-Os=-Oz) -ffunction-sections -fdata-sections -g1 -DUNHOLYOS_ORIGINAL_STARTUP -c -o $@ $<

-include $(ORIGINAL_STARTUP_OBJ:.o=.d)

$(ORIGINAL_STARTUP_ELF): $(ASM_OBJ)
$(ORIGINAL_STARTUP_HDD_ELF): $(subst $(BUILD)/Kernel/KStart32.asm.o,$(BUILD)/Kernel/KStart32HD.asm.o,$(ASM_OBJ))
$(ORIGINAL_STARTUP_ELF) $(ORIGINAL_STARTUP_HDD_ELF): $(filter-out $(BUILD)/StartOS.o,$(CXX_OBJ)) $(ORIGINAL_STARTUP_OBJ) Kernel/Kernel.ld $(KERNEL_SOURCE_LISTS)
	$(LD) -m elf_x86_64 --build-id=none --gc-sections -T Kernel/Kernel.ld -o $@ $(filter %.o,$^)

$(ORIGINAL_STARTUP_KERNEL): $(ORIGINAL_STARTUP_ELF)
$(ORIGINAL_STARTUP_HDD_KERNEL): $(ORIGINAL_STARTUP_HDD_ELF)
$(ORIGINAL_STARTUP_KERNEL) $(ORIGINAL_STARTUP_HDD_KERNEL):
	$(OBJCOPY) -O binary $< $@

$(ORIGINAL_STARTUP_MAP): $(ORIGINAL_STARTUP_ELF) $(BIN_TOOL)
$(ORIGINAL_STARTUP_HDD_MAP): $(ORIGINAL_STARTUP_HDD_ELF) $(BIN_TOOL)
$(ORIGINAL_STARTUP_MAP) $(ORIGINAL_STARTUP_HDD_MAP):
	$(BIN_TOOL) --kernel-map $< $@ $(ADDR2LINE)

$(ORIGINAL_STARTUP_ISO) $(ORIGINAL_STARTUP_HDD): private ADAM_STARTUP_ROOT := $(TEMPLEOS_STARTUP_ROOT)/
$(ORIGINAL_STARTUP_ISO) $(ORIGINAL_STARTUP_HDD): private DISTRO_STANDBY_ARGS := --compress-at $(AC_STANDBY).Z $(AC_STANDBY)
$(ORIGINAL_STARTUP_ISO) $(ORIGINAL_STARTUP_HDD): $(DISTRO_MEDIA) $(AC_STANDBY) \
		$(filter-out $(KERNEL_MAP),$(NATIVE_MAP_FILES)) \
		$(addprefix $(TEMPLEOS_STARTUP_ROOT)/,$(ORIGINAL_MEDIA_SOURCES)) Linux/MakeOriginalStartup.mk

$(ORIGINAL_STARTUP_ISO): private ORIGINAL_MEDIA_MAP := $(ORIGINAL_STARTUP_MAP)
$(ORIGINAL_STARTUP_ISO): $(ORIGINAL_STARTUP_KERNEL) $(ORIGINAL_STARTUP_MAP) $(LOADER) $(ISO_TOOL)
	$(ISO_TOOL) $(LOADER) $(ORIGINAL_STARTUP_KERNEL) $@ $(ORIGINAL_MEDIA_ARGS) --dir Tmp/ScrnShots

$(ORIGINAL_STARTUP_HDD): private ORIGINAL_MEDIA_MAP := $(ORIGINAL_STARTUP_HDD_MAP)
$(ORIGINAL_STARTUP_HDD): $(ORIGINAL_STARTUP_HDD_KERNEL) $(ORIGINAL_STARTUP_HDD_MAP) $(FAT_TOOL) $(HDD_LOADERS)
	$(FAT_TOOL) $@ boot $(HDD_BOOT_LETTER) $(HDD_LOADERS) $(ORIGINAL_STARTUP_HDD_KERNEL) $(ORIGINAL_MEDIA_ARGS)

original-startup-iso: $(ORIGINAL_STARTUP_ISO)
original-startup-hd: $(ORIGINAL_STARTUP_HDD)

test-original-startup: $(ORIGINAL_STARTUP_ISO) $(ORIGINAL_STARTUP_HDD) $(BOOT_TEST)
	$(BOOT_TEST) --original-startup "$(QEMU)" $(ORIGINAL_STARTUP_ISO) $(BUILD)/original-startup
	$(BOOT_TEST) --original-startup-hd "$(QEMU)" $(ORIGINAL_STARTUP_HDD) $(BUILD)/original-startup-hd
endif
