.PHONY: original-startup-iso original-startup-hd test-original-startup test-original-kernel-project
.PHONY: original-install-iso test-original-install-wizard test-account-deferred-install
.PHONY: test-original-distro test-original-ram-drives

ifeq ($(strip $(TEMPLEOS_STARTUP_ROOT)),)
original-startup-iso original-startup-hd test-original-startup test-original-kernel-project test-original-ram-drives original-install-iso test-original-install-wizard test-account-deferred-install:
	$(error Set TEMPLEOS_STARTUP_ROOT to the pinned TempleOS source directory)
else
ORIGINAL_STARTUP_ISO := $(BUILD)/unholyos-original-startup.iso
INVALID_STARTUP_ISO := $(BUILD)/invalid-startup-global.iso
ORIGINAL_INSTALL_ISO := $(BUILD)/unholyos-original-install.iso
ORIGINAL_STARTUP_HDD := $(BUILD)/unholyos-original-startup-hd.img
ORIGINAL_STARTUP_OBJ := $(BUILD)/Kernel/StartOSOriginal.o
ORIGINAL_STARTUP_ELF := $(BUILD)/Kernel/OriginalStartup.elf
ORIGINAL_STARTUP_HDD_ELF := $(BUILD)/Kernel/OriginalStartupHD.elf
ORIGINAL_STARTUP_KERNEL := $(BUILD)/Kernel/OriginalStartup.BIN.C
ORIGINAL_STARTUP_HDD_KERNEL := $(BUILD)/Kernel/OriginalStartupHD.BIN.C
ORIGINAL_STARTUP_MAP := $(BUILD)/Kernel/OriginalStartup.MAP
ORIGINAL_STARTUP_HDD_MAP := $(BUILD)/Kernel/OriginalStartupHD.MAP
ACCOUNT_DEFERRED_BOOT := $(BUILD)/Kernel/KStart32AccountHD.asm.o
ACCOUNT_DEFERRED_ELF := $(BUILD)/Kernel/AccountDeferredHD.elf
ACCOUNT_DEFERRED_KERNEL := $(BUILD)/Kernel/AccountDeferredHD.BIN.C
ACCOUNT_DEFERRED_MAP := $(BUILD)/Kernel/AccountDeferredHD.MAP
ACCOUNT_DEFERRED_HDD := $(BUILD)/account-deferred-install.img

OriginalHolyCSources = $(wildcard $(1)*.HC $(1)*.HH) \
	$(foreach dir,$(wildcard $(1)*/),$(call OriginalHolyCSources,$(dir)))
ORIGINAL_ADAM_SOURCES := $(patsubst $(TEMPLEOS_STARTUP_ROOT)/%,%,$(call OriginalHolyCSources,$(TEMPLEOS_STARTUP_ROOT)/Adam/))
ORIGINAL_ADAM_EXTRA := $(filter-out $(ADAM_STARTUP_SOURCES) $(DVD_INSTALLER_HC) $(HOME_BOOT_HC) $(HOME_UTILS_HC) \
	$(DSK_PRT_HC) $(DSK_CHK_HC) $(HEAP_LOG_HC) $(MEM_REP_HC) Adam/DevInfo.HC,$(ORIGINAL_ADAM_SOURCES))
ORIGINAL_STARTUP_SOURCES := StartOS.HC Kernel/KernelA.HH Compiler/CompilerA.HH \
	Kernel/KernelB.HH Kernel/KernelC.HH Compiler/CompilerB.HH
ORIGINAL_HOME_SOURCES := MakeHome.HC HomeSys.HC HomeLocalize.HC HomeKeyPlugIns.HC HomeWrappers.HC
ORIGINAL_MEDIA_SOURCES := $(ORIGINAL_ADAM_SOURCES) $(ORIGINAL_STARTUP_SOURCES) $(ORIGINAL_HOME_SOURCES)
ORIGINAL_PROJECT_FILES := Compiler/Compiler.PRJ Kernel/Kernel.PRJ \
	$(patsubst $(TEMPLEOS_STARTUP_ROOT)/%,%,$(foreach dir,Compiler Kernel,\
		$(call OriginalHolyCSources,$(TEMPLEOS_STARTUP_ROOT)/$(dir)/)))
ORIGINAL_INSTALL_PROJECTS := $(filter-out $(ORIGINAL_STARTUP_SOURCES),$(ORIGINAL_PROJECT_FILES))
ORIGINAL_MEDIA_ARGS = $(DISTRO_ARGS) $(subst $(KERNEL_MAP),$(ORIGINAL_MEDIA_MAP),$(NATIVE_MAP_ARGS)) \
	$(foreach path,$(ORIGINAL_ADAM_EXTRA) $(ORIGINAL_STARTUP_SOURCES),--file-at $(path) "$(ADAM_STARTUP_ROOT)$(path)") \
	$(foreach path,$(ORIGINAL_HOME_SOURCES),--file-at Home/$(path) "$(ADAM_STARTUP_ROOT)$(path)")

$(ORIGINAL_STARTUP_OBJ): StartOS.UCPP $(KERNEL_A_HEADERS) Kernel/KernelB.UHPP Adam/Gr/GrGlbls.UHPP Adam/DolDoc/DolDoc.UHPP Compiler/CompilerA.UHPP Makefile Linux/MakeOriginalStartup.mk
	mkdir -p $(@D)
	$(CXX) $(KERNEL_CXXFLAGS) -ffunction-sections -fdata-sections -g1 -DUNHOLYOS_ORIGINAL_STARTUP -c -o $@ $<

-include $(ORIGINAL_STARTUP_OBJ:.o=.d)

$(ORIGINAL_STARTUP_ELF): $(ASM_OBJ)
$(ORIGINAL_STARTUP_HDD_ELF): $(subst $(BUILD)/Kernel/KStart32.asm.o,$(BUILD)/Kernel/KStart32HD.asm.o,$(ASM_OBJ))
$(ORIGINAL_STARTUP_ELF) $(ORIGINAL_STARTUP_HDD_ELF): $(filter-out $(BUILD)/StartOS.o,$(CXX_OBJ)) $(ORIGINAL_STARTUP_OBJ) Kernel/Kernel.ld $(KERNEL_SOURCE_LISTS) $(BIN_TOOL) Linux/MakeBootMedia.mk
	$(LINK_KERNEL)

$(ORIGINAL_STARTUP_KERNEL): $(ORIGINAL_STARTUP_ELF)
$(ORIGINAL_STARTUP_HDD_KERNEL): $(ORIGINAL_STARTUP_HDD_ELF)
$(ORIGINAL_STARTUP_KERNEL) $(ORIGINAL_STARTUP_HDD_KERNEL):
	$(BIN_TOOL) --kernel-image $< $@

$(ORIGINAL_STARTUP_MAP): $(ORIGINAL_STARTUP_ELF) $(BIN_TOOL)
$(ORIGINAL_STARTUP_HDD_MAP): $(ORIGINAL_STARTUP_HDD_ELF) $(BIN_TOOL)
$(ORIGINAL_STARTUP_MAP) $(ORIGINAL_STARTUP_HDD_MAP): $(REFERENCE_MAPS)
$(ORIGINAL_STARTUP_MAP) $(ORIGINAL_STARTUP_HDD_MAP):
	$(BIN_TOOL) --kernel-map $< $@ $(ADDR2LINE)

# Keep the two supplemental layouts out of the shell's single -c argument.
# These paths are already separate make words and need no shell quoting.
ORIGINAL_IMAGES := $(ORIGINAL_STARTUP_ISO) $(ORIGINAL_STARTUP_HDD) $(ORIGINAL_INSTALL_ISO) $(ACCOUNT_DEFERRED_HDD)
$(ORIGINAL_IMAGES): Linux/MakeDistro.mk
# These profiles take their headers from TEMPLEOS_STARTUP_ROOT.
$(ORIGINAL_IMAGES): private DISTRO_HEADER_ARGS :=
# The installer and deferred account already supply the complete source tree.
$(ORIGINAL_INSTALL_ISO) $(ACCOUNT_DEFERRED_HDD): private DISTRO_PROJECT_ARGS :=
$(ORIGINAL_IMAGES): private export ORIGINAL_SUPPLEMENTAL := $(SUPPLEMENTAL_ARGS)
$(ORIGINAL_IMAGES): private SUPPLEMENTAL_ARGS := $$ORIGINAL_SUPPLEMENTAL

$(ORIGINAL_STARTUP_ISO) $(ORIGINAL_STARTUP_HDD) $(ORIGINAL_INSTALL_ISO): private ADAM_STARTUP_ROOT := $(TEMPLEOS_STARTUP_ROOT)/
$(ORIGINAL_STARTUP_ISO) $(ORIGINAL_STARTUP_HDD) $(ORIGINAL_INSTALL_ISO): private DISTRO_STANDBY_ARGS := --compress-at $(AC_STANDBY).Z $(AC_STANDBY)
$(ORIGINAL_STARTUP_ISO) $(ORIGINAL_STARTUP_HDD) $(ORIGINAL_INSTALL_ISO): $(DISTRO_MEDIA) $(AC_STANDBY) \
		$(filter-out $(KERNEL_MAP),$(NATIVE_MAP_FILES)) \
		$(addprefix $(TEMPLEOS_STARTUP_ROOT)/,$(ORIGINAL_MEDIA_SOURCES)) Linux/MakeOriginalStartup.mk

$(ORIGINAL_STARTUP_ISO): private ORIGINAL_MEDIA_MAP := $(ORIGINAL_STARTUP_MAP)
$(ORIGINAL_STARTUP_ISO): $(ORIGINAL_STARTUP_KERNEL) $(ORIGINAL_STARTUP_MAP) $(LOADER) $(ISO_TOOL)
	$(ISO_TOOL) $(LOADER) $(ORIGINAL_STARTUP_KERNEL) $@ $(ORIGINAL_MEDIA_ARGS) --dir Tmp/ScrnShots

$(ORIGINAL_STARTUP_HDD): private ORIGINAL_MEDIA_MAP := $(ORIGINAL_STARTUP_HDD_MAP)
$(ORIGINAL_STARTUP_HDD): $(ORIGINAL_STARTUP_HDD_KERNEL) $(ORIGINAL_STARTUP_HDD_MAP) $(FAT_TOOL) $(HDD_LOADERS)
	$(FAT_TOOL) $@ boot $(HDD_BOOT_LETTER) $(HDD_LOADERS) $(ORIGINAL_STARTUP_HDD_KERNEL) $(ORIGINAL_MEDIA_ARGS)

$(ORIGINAL_INSTALL_ISO): private ORIGINAL_MEDIA_MAP := $(ORIGINAL_STARTUP_MAP)
$(ORIGINAL_INSTALL_ISO): $(ORIGINAL_STARTUP_KERNEL) $(ORIGINAL_STARTUP_MAP) $(LOADER) $(ISO_TOOL) \
		Once.HC Misc/OSInstall.HC \
		$(addprefix $(TEMPLEOS_STARTUP_ROOT)/,$(ORIGINAL_INSTALL_PROJECTS))
	$(ISO_TOOL) $(LOADER) $(ORIGINAL_STARTUP_KERNEL) $@ \
		$(subst --file-at Compiler/Compiler.BIN $(COMPILER_MODULE),--compress-at Compiler/Compiler.BIN.Z $(COMPILER_MODULE),$(ORIGINAL_MEDIA_ARGS)) \
		$(foreach path,$(ORIGINAL_INSTALL_PROJECTS),--file-at $(path) "$(ADAM_STARTUP_ROOT)$(path)") \
		--compress-at Once.HC.Z Once.HC --compress-at Misc/OSInstall.HC.Z Misc/OSInstall.HC \
		--compress-at MakeHome.HC.Z "$(ADAM_STARTUP_ROOT)MakeHome.HC" \
		--dir Tmp/ScrnShots

# The account enables MountIDEAuto starting at C and installs the MBR from C.
$(ACCOUNT_DEFERRED_BOOT): Kernel/KStart32.asm Kernel/KernelA.inc Kernel/KCfg.inc Linux/MakeOriginalStartup.mk
	mkdir -p $(@D)
	$(NASM) -D'KCFG_BOOT_DRV_LET="C"' -D'KCFG_FIRST_HD_DRV_LET="C"' $(HDD_KCFG_NASMFLAGS) -f elf64 -o $@ $<

$(ACCOUNT_DEFERRED_ELF): $(subst $(BUILD)/Kernel/KStart32.asm.o,$(ACCOUNT_DEFERRED_BOOT),$(ASM_OBJ)) $(CXX_OBJ) \
		Kernel/Kernel.ld $(KERNEL_SOURCE_LISTS) $(BIN_TOOL) Linux/MakeBootMedia.mk
	$(LINK_KERNEL)

$(ACCOUNT_DEFERRED_KERNEL): $(ACCOUNT_DEFERRED_ELF) $(BIN_TOOL)
	$(BIN_TOOL) --kernel-image $< $@

$(ACCOUNT_DEFERRED_MAP): $(ACCOUNT_DEFERRED_ELF) $(BIN_TOOL) $(REFERENCE_MAPS)
	$(BIN_TOOL) --kernel-map $< $@ $(ADDR2LINE)

$(ACCOUNT_DEFERRED_HDD): private ADAM_STARTUP_ROOT := $(TEMPLEOS_STARTUP_ROOT)/
$(ACCOUNT_DEFERRED_HDD): private DISTRO_STANDBY_ARGS := --compress-at $(AC_STANDBY).Z $(AC_STANDBY)
$(ACCOUNT_DEFERRED_HDD): $(ACCOUNT_DEFERRED_KERNEL) $(ACCOUNT_DEFERRED_MAP) $(HDD_LOADERS) \
		$(FAT_TOOL) $(DISTRO_MEDIA) $(AC_STANDBY) Once.HC \
		$(filter-out $(KERNEL_MAP),$(NATIVE_MAP_FILES)) \
		$(addprefix $(TEMPLEOS_STARTUP_ROOT)/,$(ORIGINAL_ADAM_EXTRA) $(ORIGINAL_PROJECT_FILES) StartOS.HC) \
		Linux/MakeOriginalStartup.mk
	$(FAT_TOOL) $@ boot C $(HDD_LOADERS) $(ACCOUNT_DEFERRED_KERNEL) \
		$(subst --file-at Compiler/Compiler.BIN $(COMPILER_MODULE),--compress-at Compiler/Compiler.BIN.Z $(COMPILER_MODULE),$(DISTRO_ARGS)) \
		$(subst $(KERNEL_MAP),$(ACCOUNT_DEFERRED_MAP),$(NATIVE_MAP_ARGS)) \
		--file-at StartOS.HC "$(ADAM_STARTUP_ROOT)StartOS.HC" --compress-at Once.HC.Z Once.HC \
		$(foreach path,$(ORIGINAL_ADAM_EXTRA) $(ORIGINAL_PROJECT_FILES),--file-at $(path) "$(ADAM_STARTUP_ROOT)$(path)")

test-account-deferred-install: $(ACCOUNT_DEFERRED_HDD) $(BOOT_TEST) $(SUPPLEMENTAL_TOOL)
	$(BOOT_TEST) --account-deferred-install "$(QEMU)" $< $(BUILD)/account-deferred-install
	$(SUPPLEMENTAL_TOOL) verify-fat "$$(cat $(BUILD)/account-deferred-install/installed-disk.txt)" 0 $(SUPPLEMENTAL_ARGS)

original-startup-iso: $(ORIGINAL_STARTUP_ISO)
original-startup-hd: $(ORIGINAL_STARTUP_HDD)
original-install-iso: $(ORIGINAL_INSTALL_ISO)

test-original-install-wizard: $(ORIGINAL_INSTALL_ISO) $(BOOT_TEST) $(SUPPLEMENTAL_TOOL)
	$(BOOT_TEST) --original-install-wizard "$(QEMU)" $< $(BUILD)/original-install-wizard
	$(SUPPLEMENTAL_TOOL) verify-install $< "$$(cat $(BUILD)/original-install-wizard/installed-disk.txt)"
	$(SUPPLEMENTAL_TOOL) verify-fat "$$(cat $(BUILD)/original-install-wizard/installed-disk.txt)" 0 $(SUPPLEMENTAL_ARGS)
	$(SUPPLEMENTAL_TOOL) verify-fat "$$(cat $(BUILD)/original-install-wizard/installed-disk.txt)" 1 $(SUPPLEMENTAL_ARGS)

$(INVALID_STARTUP_ISO): $(ORIGINAL_STARTUP_KERNEL) $(LOADER) $(ISO_TOOL) $(COMPILER_MODULE) \
		$(COMPILER_RESOURCE) Linux/Fixtures/InvalidStartupGlobal.HC Linux/MakeOriginalStartup.mk
	$(ISO_TOOL) $(LOADER) $(ORIGINAL_STARTUP_KERNEL) $@ --dir Home \
		--file-at $(COMPILER_RESOURCE) $(COMPILER_RESOURCE) --file-at Compiler/Compiler.BIN $(COMPILER_MODULE) \
		--file-at StartOS.HC Linux/Fixtures/InvalidStartupGlobal.HC

test-original-startup: $(ORIGINAL_STARTUP_ISO) $(ORIGINAL_STARTUP_HDD) $(INVALID_STARTUP_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --invalid-startup-global "$(QEMU)" $(INVALID_STARTUP_ISO) $(BUILD)/invalid-startup-global
	$(BOOT_TEST) --original-startup "$(QEMU)" $(ORIGINAL_STARTUP_ISO) $(BUILD)/original-startup
	$(BOOT_TEST) --original-startup-hd "$(QEMU)" $(ORIGINAL_STARTUP_HDD) $(BUILD)/original-startup-hd

ifeq ($(strip $(TEMPLEOS_REFERENCE_ISO)),)
test-original-kernel-project test-original-ram-drives:
	$(error Set TEMPLEOS_REFERENCE_ISO to the stock TempleOS TOS_Distro.ISO)
else
ORIGINAL_PROJECT_ISO := $(BUILD)/original-kernel-project.iso
ORIGINAL_DRIVES_ISO := $(BUILD)/original-ram-drives.iso
$(ORIGINAL_PROJECT_ISO): PROJECT_CFG := Linux/Fixtures/KernelProjectCfg.HC
$(ORIGINAL_DRIVES_ISO): PROJECT_CFG := Linux/Fixtures/KernelProjectRAMCfg.HC
$(ORIGINAL_PROJECT_ISO) $(ORIGINAL_DRIVES_ISO): $(TEST_KERNEL) $(LOADER) $(ISO_TOOL) $(TEMPLEOS_REFERENCE_ISO) \
		$(STARTUP_DOC) $(COMPILER_MODULE) $(COMPILER_RESOURCE) $(ADAM_STARTUP_SOURCES) \
		$(ADAM_STARTUP_DOCS) $(GOD_VOCAB) Adam/MakeAdam.mk Linux/MakeBootMedia.mk \
		Linux/Fixtures/KernelProjectProbe.HC Linux/Fixtures/ProbeKernelProject.LST \
		$(addprefix $(TEMPLEOS_STARTUP_ROOT)/,$(ORIGINAL_PROJECT_FILES)) Linux/MakeOriginalStartup.mk
	$(ISO_TOOL) $(LOADER) $< $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) \
		--dir Home --file-at Stock.ISO.C "$(TEMPLEOS_REFERENCE_ISO)" \
		--file Linux/Fixtures/KernelProjectProbe.HC --file-at KernelProjectCfg.HC $(PROJECT_CFG) \
		--file-at Linux/ProbeFiles.LST Linux/Fixtures/ProbeKernelProject.LST \
		$(foreach path,$(ORIGINAL_PROJECT_FILES),--file-at Reference/$(path) "$(TEMPLEOS_STARTUP_ROOT)/$(path)")

$(ORIGINAL_PROJECT_ISO): Linux/Fixtures/KernelProjectCfg.HC
$(ORIGINAL_DRIVES_ISO): Linux/Fixtures/KernelProjectRAMCfg.HC

test-original-kernel-project: $(ORIGINAL_PROJECT_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --original-kernel-project "$(QEMU)" $< "$(TEMPLEOS_REFERENCE_ISO)" $(BUILD)/original-kernel-project

test-original-ram-drives: $(ORIGINAL_DRIVES_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --original-kernel-project "$(QEMU)" $< "$(TEMPLEOS_REFERENCE_ISO)" $(BUILD)/original-ram-drives
	$(BOOT_TEST) --boot-ram-drives-reference "$(QEMU)" $(BUILD)/original-ram-drives/guest-build/Rebuilt.ISO.C $(BUILD)/original-ram-drives/reboot
endif
endif

ifeq ($(strip $(TEMPLEOS_REFERENCE_ISO)),)
test-original-distro:
	$(error Set TEMPLEOS_REFERENCE_ISO to the stock TempleOS TOS_Distro.ISO)
else
ORIGINAL_DISTRO_TEST_ISO := $(BUILD)/original-distro-test.iso
$(ORIGINAL_DISTRO_TEST_ISO): $(KERNEL) $(LOADER) $(ISO_TOOL) $(TEMPLEOS_REFERENCE_ISO) \
		$(STARTUP_DOC) $(COMPILER_MODULE) $(COMPILER_RESOURCE) $(ADAM_STARTUP_SOURCES) \
		$(ADAM_STARTUP_DOCS) $(GOD_VOCAB) Adam/MakeAdam.mk Linux/MakeOriginalStartup.mk \
		Misc/DoDistro.HC Linux/Fixtures/OriginalDistroProbe.HC
	$(ISO_TOOL) $(LOADER) $< $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) \
		--dir Home --file-at Stock.ISO.C "$(TEMPLEOS_REFERENCE_ISO)" \
		--compress-at Misc/DoDistro.HC.Z Misc/DoDistro.HC --file Linux/Fixtures/OriginalDistroProbe.HC

test-original-distro: $(ORIGINAL_DISTRO_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --original-distro "$(QEMU)" $< "$(TEMPLEOS_REFERENCE_ISO)" $(BUILD)/original-distro
endif
