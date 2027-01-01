.PHONY: original-startup-iso original-startup-hd test-original-startup test-original-kernel-project
.PHONY: original-install-iso test-original-install-wizard test-account-deferred-install
.PHONY: test-original-distro test-original-ram-drives

INVALID_STARTUP_ISO := $(BUILD)/invalid-startup-global.iso
STARTOS_EXCEPT_ISOS := $(addprefix $(BUILD)/,StartupBreak.iso StartupThrow.iso StartupZero.iso StartupPanic.iso StartupLex.iso)
STARTOS_SPAWN_ISO := $(BUILD)/StartupSpawn.iso
STARTOS_SPAWN_FILES := Linux/Fixtures/SpawnLocalQueue.HC Linux/Fixtures/SpawnCallers.HC
$(STARTOS_SPAWN_ISO): private STARTOS_INCLUDE := $(STARTOS_SPAWN_FILES)
$(STARTOS_SPAWN_ISO): Linux/Fixtures/StartupSpawn.HC $(STARTOS_SPAWN_FILES)
$(INVALID_STARTUP_ISO): Linux/Fixtures/InvalidStartupGlobal.HC
$(STARTOS_EXCEPT_ISOS): $(BUILD)/%.iso: Linux/Fixtures/%.HC
$(INVALID_STARTUP_ISO) $(STARTOS_EXCEPT_ISOS) $(STARTOS_SPAWN_ISO): $(KERNEL) $(LOADER) $(ISO_TOOL) $(COMPILER_MODULE) \
		$(COMPILER_RESOURCE) $(addprefix $(DOC_LINK_ROOT),$(filter %.HH,$(HOLYC_HEADERS))) Linux/MakeOriginalStartup.mk
	$(ISO_TOOL) $(LOADER) $(KERNEL) $@ --dir Home \
		--file-at $(COMPILER_RESOURCE) $(COMPILER_RESOURCE) --file-at Compiler/Compiler.BIN $(COMPILER_MODULE) \
		$(foreach path,$(filter %.HH,$(HOLYC_HEADERS)),--compress-at $(path).Z $(DOC_LINK_ROOT)$(path)) \
		--file-at StartOS.HC $(filter-out $(STARTOS_INCLUDE),$(filter %.HC,$^)) $(addprefix --file ,$(STARTOS_INCLUDE))

.PHONY: test-startos-exceptions
test-startos-exceptions: $(INVALID_STARTUP_ISO) $(STARTOS_EXCEPT_ISOS) $(STARTOS_SPAWN_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --invalid-startup-global "$(QEMU)" $(INVALID_STARTUP_ISO) $(BUILD)/invalid-startup-global
	$(BOOT_TEST) --startup-exceptions "$(QEMU)" $(STARTOS_EXCEPT_ISOS) $(BUILD)/startup-exceptions
	$(BOOT_TEST) --startup-spawn "$(QEMU)" $(STARTOS_SPAWN_ISO) $(BUILD)/startup-spawn

.PHONY: test-startos-dvd test-startos-hd
test test-original-startup: test-startos-exceptions test-startos-dvd test-startos-hd

ORIGINAL_STARTUP_ISO := $(BUILD)/unholyos-original-startup.iso
ORIGINAL_INSTALL_ISO := $(BUILD)/unholyos-original-install.iso
ORIGINAL_STARTUP_HDD := $(BUILD)/unholyos-original-startup-hd.img
ORIGINAL_STARTUP_KERNEL := $(KERNEL)
ORIGINAL_STARTUP_HDD_KERNEL := $(HDD_KERNEL)
ORIGINAL_STARTUP_MAP := $(KERNEL_MAP)
ORIGINAL_STARTUP_HDD_MAP := $(HDD_KERNEL_MAP)
ACCOUNT_DEFERRED_BOOT := $(BUILD)/Kernel/KStart32AccountHD.asm.o
ACCOUNT_DEFERRED_ELF := $(BUILD)/Kernel/AccountDeferredHD.elf
ACCOUNT_DEFERRED_KERNEL := $(BUILD)/Kernel/AccountDeferredHD.BIN.C
ACCOUNT_DEFERRED_MAP := $(BUILD)/Kernel/AccountDeferredHD.MAP
ACCOUNT_DEFERRED_HDD := $(BUILD)/account-deferred-install.img
ORIGINAL_STARTUP_SOURCES := StartOS.HC Kernel/KernelA.HH Compiler/CompilerA.HH \
	Kernel/KernelB.HH Kernel/KernelC.HH Compiler/CompilerB.HH
ORIGINAL_HOME_SOURCES := MakeHome.HC HomeSys.HC HomeLocalize.HC HomeKeyPlugIns.HC HomeWrappers.HC
# Adam sources installed in place already come from the working tree.
# The rest, the headers and the Home scripts live in the source archive.
ifeq ($(strip $(TEMPLEOS_STARTUP_ROOT)),)
ORIGINAL_EXTRA_ROOT := $(DOC_LINK_ROOT)
ORIGINAL_ADAM_SOURCES := $(ADAM_PROJECTS)
ORIGINAL_ADAM_EXTRA := $(ADAM_PROJECTS)
else
ORIGINAL_EXTRA_ROOT := $(TEMPLEOS_STARTUP_ROOT)/
OriginalHolyCSources = $(wildcard $(1)*.HC $(1)*.HH) \
	$(foreach dir,$(wildcard $(1)*/),$(call OriginalHolyCSources,$(dir)))
ORIGINAL_ADAM_SOURCES := $(patsubst $(TEMPLEOS_STARTUP_ROOT)/%,%,$(call OriginalHolyCSources,$(TEMPLEOS_STARTUP_ROOT)/Adam/))
ORIGINAL_ADAM_EXTRA := $(filter-out $(ADAM_STARTUP_SOURCES) $(DVD_INSTALLER_HC) $(HOME_BOOT_HC) $(HOME_UTILS_HC) \
	$(DSK_PRT_HC) $(DSK_CHK_HC) $(HEAP_LOG_HC) $(MEM_REP_HC) Adam/DevInfo.HC,$(ORIGINAL_ADAM_SOURCES))
ORIGINAL_PROJECT_FILES := Compiler/Compiler.PRJ Kernel/Kernel.PRJ \
	$(patsubst $(TEMPLEOS_STARTUP_ROOT)/%,%,$(foreach dir,Compiler Kernel,\
		$(call OriginalHolyCSources,$(TEMPLEOS_STARTUP_ROOT)/$(dir)/)))
ORIGINAL_INSTALL_PROJECTS := $(filter-out $(ORIGINAL_STARTUP_SOURCES),$(ORIGINAL_PROJECT_FILES))
endif
ORIGINAL_MEDIA_SOURCES := $(ORIGINAL_ADAM_SOURCES) $(ORIGINAL_STARTUP_SOURCES) $(ORIGINAL_HOME_SOURCES)

# Keep the archived header intact. The debug kernel needs the same
# CMemUsed and CMemUnused declarations in the original include chain.
ifeq ($(HEAP_DEBUG),1)
STARTOS_HEAP_HEADER := $(BUILD)/Kernel/StartOS/KernelA.HH
$(STARTOS_HEAP_HEADER): $(ORIGINAL_EXTRA_ROOT)Kernel/KernelA.HH \
		$(BUILD)/Linux/StartOS.root $(BUILD)/Linux/Bootstrap/MakeHeapHeader
	mkdir -p $(@D)
	$(BUILD)/Linux/Bootstrap/MakeHeapHeader $< $@
endif
startos_source = $(if $(and $(STARTOS_HEAP_HEADER),$(filter Kernel/KernelA.HH,$(1))),$(STARTOS_HEAP_HEADER),$(ORIGINAL_EXTRA_ROOT)$(1))
ORIGINAL_MEDIA_ARGS = $(DISTRO_ARGS) $(subst $(KERNEL_MAP),$(ORIGINAL_MEDIA_MAP),$(NATIVE_MAP_ARGS)) \
	$(foreach path,$(sort $(ORIGINAL_ADAM_EXTRA)) $(ORIGINAL_STARTUP_SOURCES),--file-at $(path) "$(call startos_source,$(path))") \
	$(foreach path,$(ORIGINAL_HOME_SOURCES),--file-at Home/$(path) "$(ORIGINAL_EXTRA_ROOT)$(path)")

# Keep the two supplemental layouts out of the shell's single -c argument.
# These paths are already separate make words and need no shell quoting.
ORIGINAL_IMAGES := $(ORIGINAL_STARTUP_ISO) $(ORIGINAL_STARTUP_HDD) $(ORIGINAL_INSTALL_ISO) $(ACCOUNT_DEFERRED_HDD)
$(ORIGINAL_IMAGES): Linux/MakeDistro.mk $(BUILD)/Linux/StartOS.root

# A different checkout can have older files than the last DVD or disk.
STARTOS_ROOT := $(abspath $(ORIGINAL_EXTRA_ROOT))
ifneq ($(file <$(BUILD)/Linux/StartOS.root),$(STARTOS_ROOT))
.PHONY: force-startos-root
$(BUILD)/Linux/StartOS.root: force-startos-root
endif
$(BUILD)/Linux/StartOS.root:
	mkdir -p $(@D)
	printf '%s\n' "$(STARTOS_ROOT)" > $@

# The startup media include uncompressed headers from the selected tree.
$(ORIGINAL_IMAGES): private DISTRO_HEADER_ARGS :=
# The installer and deferred account already supply the complete source tree.
$(ORIGINAL_INSTALL_ISO) $(ACCOUNT_DEFERRED_HDD): private DISTRO_PROJECT_ARGS :=
$(ORIGINAL_IMAGES): private export ORIGINAL_SUPPLEMENTAL := $(SUPPLEMENTAL_ARGS)
$(ORIGINAL_IMAGES): private SUPPLEMENTAL_ARGS := $$ORIGINAL_SUPPLEMENTAL

ifneq ($(strip $(TEMPLEOS_STARTUP_ROOT)),)
$(ORIGINAL_STARTUP_ISO) $(ORIGINAL_STARTUP_HDD) $(ORIGINAL_INSTALL_ISO): private ADAM_STARTUP_ROOT := $(TEMPLEOS_STARTUP_ROOT)/
endif
$(ORIGINAL_STARTUP_ISO) $(ORIGINAL_STARTUP_HDD) $(ORIGINAL_INSTALL_ISO): private DISTRO_STANDBY_ARGS := --compress-at $(AC_STANDBY).Z $(AC_STANDBY)
$(ORIGINAL_STARTUP_ISO) $(ORIGINAL_STARTUP_HDD) $(ORIGINAL_INSTALL_ISO): $(DISTRO_MEDIA) $(AC_STANDBY) \
		$(filter-out $(KERNEL_MAP),$(NATIVE_MAP_FILES)) \
		$(addprefix $(ORIGINAL_EXTRA_ROOT),$(ORIGINAL_MEDIA_SOURCES)) $(STARTOS_HEAP_HEADER) Linux/MakeOriginalStartup.mk

# HomeSys.HC asks the first terminal to run Once after opening Home.
$(ORIGINAL_STARTUP_ISO) $(ORIGINAL_STARTUP_HDD): Once.HC Misc/OSInstall.HC
STARTOS_ONCE_ARGS := --compress-at Once.HC.Z Once.HC --compress-at Misc/OSInstall.HC.Z Misc/OSInstall.HC
$(ORIGINAL_STARTUP_ISO): private ORIGINAL_MEDIA_MAP := $(ORIGINAL_STARTUP_MAP)
$(ORIGINAL_STARTUP_ISO): $(ORIGINAL_STARTUP_KERNEL) $(ORIGINAL_STARTUP_MAP) $(LOADER) $(ISO_TOOL)
	$(ISO_TOOL) $(LOADER) $(ORIGINAL_STARTUP_KERNEL) $@ $(ORIGINAL_MEDIA_ARGS) $(STARTOS_ONCE_ARGS) --dir Tmp/ScrnShots

$(ORIGINAL_STARTUP_HDD): private ORIGINAL_MEDIA_MAP := $(ORIGINAL_STARTUP_HDD_MAP)
$(ORIGINAL_STARTUP_HDD): $(ORIGINAL_STARTUP_HDD_KERNEL) $(ORIGINAL_STARTUP_HDD_MAP) $(FAT_TOOL) $(HDD_LOADERS)
	$(FAT_TOOL) $@ boot $(HDD_BOOT_LETTER) $(HDD_LOADERS) $(ORIGINAL_STARTUP_HDD_KERNEL) $(ORIGINAL_MEDIA_ARGS) $(STARTOS_ONCE_ARGS)

original-startup-iso: $(ORIGINAL_STARTUP_ISO)
original-startup-hd: $(ORIGINAL_STARTUP_HDD)

test-startos-dvd: $(ORIGINAL_STARTUP_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --original-startup "$(QEMU)" $(ORIGINAL_STARTUP_ISO) $(BUILD)/original-startup

test-startos-hd: $(ORIGINAL_STARTUP_HDD) $(BOOT_TEST)
	$(BOOT_TEST) --original-startup-hd "$(QEMU)" $(ORIGINAL_STARTUP_HDD) $(BUILD)/original-startup-hd

ifeq ($(strip $(TEMPLEOS_STARTUP_ROOT)),)
test-original-kernel-project test-original-ram-drives original-install-iso test-original-install-wizard test-account-deferred-install:
	$(error Set TEMPLEOS_STARTUP_ROOT to the pinned TempleOS source directory)
else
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

$(ACCOUNT_DEFERRED_MAP): $(ACCOUNT_DEFERRED_ELF) $(BIN_TOOL) $(REFERENCE_MAPS) $(DOC_LINK_SYMBOLS)
	$(BIN_TOOL) --kernel-map $< $@ $(ADDR2LINE) $(DOC_LINK_SYMBOLS)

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
		--file-at 0000Boot/StartOS.HC "$(ADAM_STARTUP_ROOT)StartOS.HC" --compress-at Once.HC.Z Once.HC \
		$(foreach path,$(ORIGINAL_ADAM_EXTRA) $(ORIGINAL_PROJECT_FILES),--file-at $(path) "$(ADAM_STARTUP_ROOT)$(path)")

test-account-deferred-install: $(ACCOUNT_DEFERRED_HDD) $(BOOT_TEST) $(SUPPLEMENTAL_TOOL)
	$(BOOT_TEST) --account-deferred-install "$(QEMU)" $< $(BUILD)/account-deferred-install
	$(SUPPLEMENTAL_TOOL) verify-fat "$$(cat $(BUILD)/account-deferred-install/installed-disk.txt)" 0 $(SUPPLEMENTAL_ARGS)

original-install-iso: $(ORIGINAL_INSTALL_ISO)

test-original-install-wizard: $(ORIGINAL_INSTALL_ISO) $(BOOT_TEST) $(SUPPLEMENTAL_TOOL)
	$(BOOT_TEST) --original-install-wizard "$(QEMU)" $< $(BUILD)/original-install-wizard
	$(SUPPLEMENTAL_TOOL) verify-install $< "$$(cat $(BUILD)/original-install-wizard/installed-disk.txt)"
	$(SUPPLEMENTAL_TOOL) verify-fat "$$(cat $(BUILD)/original-install-wizard/installed-disk.txt)" 0 $(SUPPLEMENTAL_ARGS)
	$(SUPPLEMENTAL_TOOL) verify-fat "$$(cat $(BUILD)/original-install-wizard/installed-disk.txt)" 1 $(SUPPLEMENTAL_ARGS)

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
		Linux/Fixtures/KernelProjectProbe.HC Linux/Fixtures/ProbeKernelProject.LST $(PROBE_SOURCES) \
		$(addprefix $(TEMPLEOS_STARTUP_ROOT)/,$(ORIGINAL_PROJECT_FILES)) Linux/MakeOriginalStartup.mk
	$(ISO_TOOL) $(LOADER) $< $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) \
		--dir Home --file-at Stock.ISO.C "$(TEMPLEOS_REFERENCE_ISO)" \
		--file Linux/Fixtures/KernelProjectProbe.HC --file-at KernelProjectCfg.HC $(PROJECT_CFG) \
		--file-at Linux/ProbeSources.BIN $(PROBE_SOURCES) \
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
