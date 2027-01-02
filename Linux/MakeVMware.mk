# VMware Workstation is the interactive default. The CI suite uses QEMU.
VMWARE_DIR ?= VMs
VMWARE_UI ?= gui
VMWARE_PASTE_PIPE ?=
VMWARE_COMM_PIPE ?=
VMWARE_COMM_ARGS = $(if $(VMWARE_COMM_PIPE),--comm-pipe "$(VMWARE_COMM_PIPE)")
VMWARE_DVD_IDE ?= 1:0
VMWARE_MACHINE_ARGS = $(if $(VMWARE_CPUS),--cpus "$(VMWARE_CPUS)")
VMWARE_MACHINE_ARGS += $(if $(VMWARE_MEMORY),--memory "$(VMWARE_MEMORY)")
ifdef WSL_INTEROP
VMRUN ?= /mnt/c/Program Files (x86)/VMware/VMware Workstation/vmrun.exe
vmx_path = $(shell wslpath -a -w "$(VMWARE_DIR)/$(1)/Boot.vmx")
else
VMRUN ?= vmrun
vmx_path = $(VMWARE_DIR)/$(1)/Boot.vmx
endif

.PHONY: vmware vmware-hd vmware-reference run-vmware run-vmware-hd run-vmware-reference
ifeq ($(origin QEMU_ACCEL),undefined)
run: run-vmware
else
run: run-qemu
endif

VMWARE_TOOL := $(BUILD)/Linux/VMware
$(VMWARE_TOOL): Linux/VMware.cpp Linux/VMware.hpp
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

$(BUILD)/Linux/TestVMwareDVD: Linux/TestVMwareDVD.cpp
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

VMWARE_RAM := $(BUILD)/Linux/TestVMwareRam
$(VMWARE_RAM): Linux/TestVMwareRam.cpp Linux/BootMedia.hpp Linux/VMwareProbe.hpp Linux/VMwareOnce.hpp $(HOST_COMPRESS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $< $(HOST_COMPRESS)

.PHONY: test-vmware-dvd
test-vmware-dvd: $(BUILD)/Linux/TestVMwareDVD $(VMWARE_TOOL) $(VMWARE_RAM)
	$< $(VMWARE_TOOL)
	$(VMWARE_RAM) test

test: test-vmware-dvd

RUN_ISO ?= $(ISO)
vmware: $(VMWARE_TOOL) $(RUN_ISO)
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) $(VMWARE_COMM_ARGS) dvd "$(RUN_ISO)" "$(VMWARE_DIR)/UnholyOS-DVD" "$(VMWARE_PASTE_PIPE)" "$(VMWARE_DVD_IDE)"

vmware-reference: $(VMWARE_TOOL)
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) $(VMWARE_COMM_ARGS) stock "$(TEMPLEOS_REFERENCE_ISO)" "$(VMWARE_DIR)/TempleOS-DVD" "" "$(VMWARE_DVD_IDE)"

VMWARE_DRAFTS := Linux/Fixtures/SupplementalScraps.HC Linux/Fixtures/AccountPrograms.HC \
	Demo/AcctExample/LightTable.HC
VMWARE_DRAFTS += Linux/Fixtures/AccountTools.HC Demo/AcctExample/HomeWrappers.HC \
	$(wildcard Demo/AcctExample/TOS/*.HC) Home/Supplemental/Sup1Utils/FileBMP.HC
VMWARE_DRAFTS += $(addprefix Home/Supplemental/Sup1CodeScraps/,KUSB.HC USB.HC DocIDE.HC)
VMWARE_FRESH := $(BUILD)/Linux/TestVMwareFresh
$(VMWARE_FRESH): Linux/TestVMwareFresh.cpp Linux/BootMedia.hpp Linux/VMwareProbe.hpp Linux/VMwareOnce.hpp $(HOST_COMPRESS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $< $(HOST_COMPRESS)

.PHONY: vmware-fresh test-vmware-fresh test-vmware-fresh-reader
vmware-fresh: $(VMWARE_FRESH) $(VMWARE_TOOL) $(RUN_ISO) Linux/Fixtures/FreshXCaliber.HC $(VMWARE_DRAFTS)
	$< prepare "$(TEMPLEOS_REFERENCE_ISO)" "$(RUN_ISO)" "$(VMWARE_DIR)/fresh"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) stock "$(VMWARE_DIR)/fresh/stock.iso" "$(VMWARE_DIR)/TempleOS-Fresh"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) dvd "$(VMWARE_DIR)/fresh/rewrite.iso" "$(VMWARE_DIR)/UnholyOS-Fresh"

test-vmware-fresh: $(VMWARE_FRESH)
	$< report "$(VMWARE_DIR)/TempleOS-Fresh/serial.log"
	$< unassisted "$(VMWARE_DIR)/UnholyOS-Fresh/serial.log"

test-vmware-fresh-reader: $(VMWARE_FRESH)
	$< test

test: test-vmware-fresh-reader

VMWARE_HEAP := $(BUILD)/Linux/TestVMwareHeap
$(VMWARE_HEAP): Linux/TestVMwareHeap.cpp Linux/BootMedia.hpp Linux/VMwareProbe.hpp Linux/VMwareOnce.hpp $(HOST_COMPRESS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $< $(HOST_COMPRESS)

.PHONY: vmware-heap test-vmware-heap
vmware-heap: $(VMWARE_HEAP) $(VMWARE_TOOL) $(RUN_ISO) \
             $(addprefix Linux/Fixtures/,HeapDebugProbe.HC PagePoolProbe.HC TaskPageProbe.HC HeapWorkersProbe.HC)
	$< prepare "$(TEMPLEOS_REFERENCE_ISO)" "$(RUN_ISO)" "$(VMWARE_DIR)/heap"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) stock "$(VMWARE_DIR)/heap/stock.iso" "$(VMWARE_DIR)/TempleOS-Heap"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) dvd "$(VMWARE_DIR)/heap/rewrite.iso" "$(VMWARE_DIR)/UnholyOS-Heap"

test-vmware-heap: $(VMWARE_HEAP)
	$< report "$(VMWARE_DIR)/TempleOS-Heap/serial.log" "$(VMWARE_DIR)/UnholyOS-Heap/serial.log" $(or $(VMWARE_CPUS),1)

VMWARE_SYMBOLS := $(BUILD)/Linux/TestVMwareSymbols
$(VMWARE_SYMBOLS): Linux/TestVMwareSymbols.cpp Linux/BootMedia.hpp Linux/VMwareProbe.hpp Linux/VMwareOnce.hpp \
                   Linux/Bootstrap/RedSeaMedia.hpp Linux/TestSymbolLinks.hpp Adam/DolDoc/DocLinkIndex.UHPP \
                   Kernel/KernelA.UHPP $(HOST_COMPRESS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $< $(HOST_COMPRESS)

.PHONY: vmware-symbols test-vmware-symbols test-symbol-comparison
vmware-symbols: $(VMWARE_SYMBOLS) $(VMWARE_TOOL) $(RUN_ISO) Linux/Fixtures/SymbolTables.HC \
                Linux/Fixtures/GuideFiles.HC Linux/Fixtures/DocLinkSources/Once.HC
	$< prepare "$(TEMPLEOS_REFERENCE_ISO)" "$(RUN_ISO)" "$(VMWARE_DIR)/symbols"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) stock "$(VMWARE_DIR)/symbols/stock.iso" "$(VMWARE_DIR)/TempleOS-Symbols"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) dvd "$(VMWARE_DIR)/symbols/rewrite.iso" "$(VMWARE_DIR)/UnholyOS-Symbols"

test-vmware-symbols: $(VMWARE_SYMBOLS)
	$< compare "$(VMWARE_DIR)/TempleOS-Symbols/serial.log" "$(VMWARE_DIR)/UnholyOS-Symbols/serial.log" "$(VMWARE_DIR)/symbols/rewrite.iso"

$(BUILD)/vmware-symbols.iso: $(VMWARE_SYMBOLS) $(ISO) Linux/Fixtures/SymbolTables.HC
	$< media "$(ISO)" "$@"

test-symbol-comparison: $(VMWARE_SYMBOLS) $(BOOT_TEST) $(BUILD)/vmware-symbols.iso
	$< test
	$(BOOT_TEST) --vmware-symbols "$(QEMU)" "$(BUILD)/vmware-symbols.iso" "$(BUILD)/symbol-log"
	$< check "$(BUILD)/symbol-log/serial.log" "$(BUILD)/vmware-symbols.iso"

test: test-symbol-comparison

# Keep the C: kernel out of the normal D: hard-drive build.
vmware-hd: $(VMWARE_TOOL)
	$(MAKE) BUILD="$(BUILD)/ide-c" HDD_BOOT_LETTER=C hard-drive
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) $(VMWARE_COMM_ARGS) disk "$(BUILD)/ide-c/unholyos-hd.img" "$(VMWARE_DIR)/UnholyOS" "$(VMWARE_PASTE_PIPE)"

# The original MBR waits for a number. Feed it a BIOS key from separate
# test media so the hard-drive loaders need no patches.
VMWARE_MENU := $(BUILD)/Linux/VMwareMenu.flp
VMWARE_SUITE := Linux/Fixtures/VMwareSuite.HC
VMWARE_SUITE_DIR = $(VMWARE_DIR)/UnholyOS-Suite
$(VMWARE_MENU): Linux/VMwareMenu.asm
	mkdir -p $(@D)
	$(NASM) -f bin -o $@ $<

VMWARE_MENU_D := $(BUILD)/Linux/VMwareMenuD.flp
$(VMWARE_MENU_D): Linux/VMwareMenu.asm
	mkdir -p $(@D)
	$(NASM) -DVMWARE_MENU_SECOND -f bin -o $@ $<

.PHONY: vmware-install run-vmware-install
vmware-install: $(VMWARE_TOOL) $(ISO)
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) install "$(ISO)" "$(VMWARE_DIR)/UnholyOS-Install"

run-vmware-install: vmware-install
	"$(VMRUN)" -T ws start "$(call vmx_path,UnholyOS-Install)" $(VMWARE_UI)

# Use two private copies of the wizard disk. The BIOS key chooses a
# partition, and the unmodified installed master record loads it.
VMWARE_INSTALL_DISK ?= $(shell cat "$(BUILD)/native-install-wizard/installed-disk.txt")
.PHONY: vmware-installed test-vmware-installed
vmware-installed: $(VMWARE_TOOL) $(VMWARE_MENU) $(VMWARE_MENU_D)
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) --menu-floppy "$(VMWARE_MENU)" disk "$(VMWARE_INSTALL_DISK)" "$(VMWARE_DIR)/Installed-C"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) --menu-floppy "$(VMWARE_MENU_D)" disk "$(VMWARE_INSTALL_DISK)" "$(VMWARE_DIR)/Installed-D"

test-vmware-installed: $(BUILD)/Linux/TestVMwareMP
	$< --installed C "$(or $(VMWARE_CPUS),1)" "$(VMWARE_DIR)/Installed-C"/*.vmem
	$< --installed D "$(or $(VMWARE_CPUS),1)" "$(VMWARE_DIR)/Installed-D"/*.vmem

.PHONY: test-vmware-menu
test-vmware-menu: $(HDD_TEST_IMAGE) $(VMWARE_MENU) $(BOOT_TEST)
	$(BOOT_TEST) --vmware-menu "$(QEMU)" $< $(VMWARE_MENU) $(BUILD)/vmware-menu

test: test-vmware-menu

.PHONY: vmware-suite run-vmware-suite test-vmware-suite-result
vmware-suite: $(VMWARE_TOOL) $(VMWARE_MENU) $(SUPPLEMENTAL_TOOL)
	$(MAKE) BUILD="$(BUILD)/suite-c" HDD_BOOT_LETTER=C HDD_EXTRA_FILES="$(VMWARE_SUITE)" \
		HDD_FAT_ARGS="--compress-at Home/Once.HC.Z $(VMWARE_SUITE)" hard-drive
	$(SUPPLEMENTAL_TOOL) verify-suite "$(BUILD)/suite-c/unholyos-hd.img" Misc/OSTestSuite.HC $(VMWARE_SUITE)
	$(VMWARE_TOOL) --cpus 4 --memory 1024 --menu-floppy "$(VMWARE_MENU)" disk \
		"$(BUILD)/suite-c/unholyos-hd.img" "$(VMWARE_SUITE_DIR)"

run-vmware-suite: vmware-suite
	"$(VMRUN)" -T ws start "$(call vmx_path,UnholyOS-Suite)" $(VMWARE_UI)

test-vmware-suite-result: $(SUPPLEMENTAL_TOOL)
	$(SUPPLEMENTAL_TOOL) verify-suite-result "$(VMWARE_SUITE_DIR)/UnholyOS-flat.vmdk" \
		Misc/OSTestSuite.HC "$(VMWARE_SUITE_DIR)/serial.log"

run-vmware: vmware
	"$(VMRUN)" -T ws start "$(call vmx_path,UnholyOS-DVD)" $(VMWARE_UI)

run-vmware-hd: vmware-hd
	"$(VMRUN)" -T ws start "$(call vmx_path,UnholyOS)" $(VMWARE_UI)

run-vmware-reference: vmware-reference
	"$(VMRUN)" -T ws start "$(call vmx_path,TempleOS-DVD)" $(VMWARE_UI)

$(BUILD)/Linux/TestVMwareMP: Linux/TestVMwareMP.cpp Linux/TestMPVector.hpp Linux/VMware.hpp \
                             Linux/TestTaskStack.hpp Linux/TestKCfgSizes.hpp Kernel/KernelA.UHPP \
                             Kernel/KernelADolDoc.UHPP Adam/Gr/GrGlbls.UHPP \
                             $(BUILD)/Kernel/KDate.o
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -fno-pie -no-pie -Wl,--gc-sections -o $@ $< $(BUILD)/Kernel/KDate.o

.PHONY: test-vmware-boot-text test-vmware-mp test-vmware-live
test-vmware-live: $(BUILD)/Linux/TestVMwareMP
	$< --live "$(or $(VMWARE_CPUS),1)" "$(VMWARE_DIR)/UnholyOS-DVD"/*.vmem "$(VMWARE_DIR)/TempleOS-DVD"/*.vmem

test-vmware-boot-text: $(BUILD)/Linux/TestVMwareMP
	$< --boot-text "$(or $(VMWARE_CPUS),1)" "$(VMWARE_DIR)/UnholyOS-DVD"/*.vmem "$(VMWARE_DIR)/TempleOS-DVD"/*.vmem

test-vmware-mp: $(BUILD)/Linux/TestVMwareMP
	$< "$(or $(VMWARE_CPUS),1)" "$(VMWARE_DIR)/UnholyOS-DVD"/*.vmem "$(VMWARE_DIR)/TempleOS-DVD"/*.vmem

$(BUILD)/Linux/TestVMwareSnd: Linux/TestVMwareSnd.cpp Linux/BootMedia.hpp Linux/VMwareProbe.hpp
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

.PHONY: vmware-snd test-vmware-snd
vmware-snd: $(BUILD)/Linux/TestVMwareSnd $(VMWARE_TOOL) $(BUILD)/snd-wave-test.iso
	$< prepare "$(TEMPLEOS_REFERENCE_ISO)" "$(BUILD)/snd-reference.iso"
	$(VMWARE_TOOL) stock "$(BUILD)/snd-reference.iso" "$(VMWARE_DIR)/TempleOS-Snd"
	$(VMWARE_TOOL) dvd "$(BUILD)/snd-wave-test.iso" "$(VMWARE_DIR)/UnholyOS-Snd"

test-vmware-snd: $(BUILD)/Linux/TestVMwareSnd
	$< compare "$(VMWARE_DIR)/TempleOS-Snd/serial.log" "$(VMWARE_DIR)/UnholyOS-Snd/serial.log"

VMWARE_DOC_PROBES := LoadBootMaps SpawnCallers TaskLinkProbe ControlFrames TSSAlloc FocusExit AdamOrder TaskTypes DocExecContext
VMWARE_DOC_PROBES += CommandFrames CommandTargets ExeHeapFrames CmpHeapFrames OptionQueue FixHeapFrames StreamCallers InitCallers EmbeddedCallers LexThrowProbe AsmFrames AsmRelocations
VMWARE_DOC_PROBES += DocOutputFrames SpriteWriteFrames KeyOutputFrames TrainingFrames PromptInput WidgetLinks DefineLinks HashFrames TryFrames StreamFrames PrintFrames
VMWARE_DOC_PROBES += PrintPaths PrintPathTime DefineHeap ScanCallers StreamDocProbe
VMWARE_DOC_PROBES += DirectoryPathErrorProbe DocEmptyMacroProbe DocEntryFrames DocActions DocLoadStateProbe FileErrorStateProbe
VMWARE_DOC_PROBES += ResidentFallback ResidentFrames CacheFrames RamDiskLifetime RamDiskReset FormatFrames ImageMountErrors MountFrames HexCallers DriveMaps DiskFrames
VMWARE_DOC_PROBES += DriveAliases ImageTransfers ImageReadEdges ImageReset ImageErrors ImageTransferTime DiskLockTime
VMWARE_DOC_PROBES += SegEntryProbe SegFields SegTime UAsmFrames UAsmSourceProbe UAsmAddressProbe OpticalImageProbe
VMWARE_DOC_PROBES += Fat32RAM StreamOpenErrors StreamBuffer StreamCalls StreamRecovery OpenCalls FatDriveCalls InitCalls DriveDelete DriveCommands DirectoryLookup LookupFrames WriteFrames DirectoryListing DirectoryCleanup PathFrames ColorFrames PathLookup
VMWARE_DOC_PROBES += WholeFileFull WholeCalls CopyCalls DeleteCalls CopyFailureProbe WholeReads DirectoryWalk MakeDirectories DocFileFrames DocFileCalls DocFindStorage DocSkipRun SpanWindows SpanDither BlotPacked LineStates RawSectorState FatPrivate RAMWriteRetry Fat32Time ACScanErrors
VMWARE_DOC_PROBES += ACWordFrames ACScanTime ACLargeScan ACQueueProbe FrameDates SupplementalFrames MediaReadErrors DictionaryErrors PCIReportErrors FileReadCallers LoadFrames StmtHeapFrames
VMWARE_DOC_PROBES += PrivateImages ISOCommands ISOLayout ISOCopyFrames FormatProgress BootRead BootWrite KCfgNative KCfgSizes KCfgCasts KCfgLayouts KCfgNumbers KeyMapTargets DVDWindow DVDReaderProbe DVDTransferErrors DVDHeapProbe ATAPoll
VMWARE_DOC_PROBES += ATAMountSlots DriveReplacement OpticalSetup OpticalBlocks UtilityFiles HomeWrappers FlagCallers DocTreeErrors DirectoryCallers DirTreeFrames DirCommandFrames FileMgrChain DiskCallers
VMWARE_DOC_PROBES += GrLayoutProbe GrInitTablesProbe GrInitReentry GrInitMenus DCFrames DrawCtrlFrames MenuDrawCalls InputFrames ODEFrames ScreenFrames PrivateMapProbe HeapReuse HeapFrames JobFrames
VMWARE_DOC_PROBES += PopupFrames WidgetMenus WidgetFields WidgetSettings WidgetSprites SpriteDocFrames SpriteResourceFrames DitherFrames
VMWARE_DOC_PROBES += TaskExitProbe StaffFrames SoundTaskFrames PlaybackFrames
VMWARE_DOC_PROBES += HomeFrames RegistryFrames MacroInputFrames MacroTime HelpFrames SortFrames SortTime ScanFlagFrames ControlBytes HeaderLayout
VMWARE_DOC_PROBES += NativeR9Probe GlobalStorage CompilerOperands CompilerBuiltins LexNumbers
VMWARE_DOC_PROBES += LexHeap DocTermFrames EditorFrames LinkNameFrames DocEntryLockProbe
VMWARE_DOC_PROBES += WinCastFrames InitPointers DocIndexChanges
VMWARE_DOC_FILES := $(addsuffix .HC,$(addprefix Linux/Fixtures/,$(filter-out HomeWrappers JobFrames,$(VMWARE_DOC_PROBES)) GrInitTime GodDictSetup MapFileErrors DocLineOutput DocInputSwitch DocFileErrors GodDictProbe SupplementalMemory PaintingsProbe RezipProbe))
VMWARE_DOC_FILES += Linux/Fixtures/SpawnLocalQueue.HC Linux/Fixtures/DocLinkSources/HomeWrappers.HC
VMWARE_DOC_FILES += $(BUILD)/Linux/JobFrames.HC
VMWARE_DOC_FILES += Linux/Fixtures/SupplementalCircuit.HC Linux/Fixtures/CircuitLayout.HC
VMWARE_CIRCUIT := Home/Supplemental/Sup1CodeScraps/Circuit.HC
VMWARE_MOVIE := Home/Supplemental/Sup1Utils/FileBMP.HC
VMWARE_DICT := Home/Supplemental/Sup1Words/GodDict.HC
VMWARE_PAINTINGS := $(addprefix Home/Supplemental/Sup1Blog/,Paintings1.HC Paintings2.HC)

VMWARE_GALLERY := $(BUILD)/Linux/TestVMwarePaintings
$(VMWARE_GALLERY): Linux/TestVMwarePaintings.cpp Linux/BootMedia.hpp Linux/VMwareProbe.hpp Linux/VMwareOnce.hpp $(HOST_COMPRESS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $< $(HOST_COMPRESS)

.PHONY: vmware-paintings test-vmware-paintings test-vmware-paintings-reader
vmware-paintings: $(VMWARE_GALLERY) $(VMWARE_TOOL) $(RUN_ISO) Linux/Fixtures/PaintingsMacro.HC $(VMWARE_PAINTINGS)
	$< prepare "$(TEMPLEOS_REFERENCE_ISO)" "$(RUN_ISO)" "$(VMWARE_DIR)/paintings"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) stock "$(VMWARE_DIR)/paintings/stock.iso" "$(VMWARE_DIR)/TempleOS-Paintings"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) dvd "$(VMWARE_DIR)/paintings/rewrite.iso" "$(VMWARE_DIR)/UnholyOS-Paintings"

test-vmware-paintings: $(VMWARE_GALLERY)
	$< compare "$(VMWARE_DIR)/TempleOS-Paintings/serial.log" "$(VMWARE_DIR)/UnholyOS-Paintings/serial.log"

test-vmware-paintings-reader: $(VMWARE_GALLERY)
	$< test

test: test-vmware-paintings-reader

VMWARE_REZIP := Home/Supplemental/Sup1CodeScraps/Rezip.HC
VMWARE_MEM_FILES := $(addprefix Home/Supplemental/Sup1CodeScraps/Mem/,\
	Mem2Meg.HC UncachedAlloc.HC UncachedAlias.HC PageTableEntries.HC)

$(BUILD)/Linux/TestVMwareDoc: Linux/TestVMwareDoc.cpp Linux/BootMedia.hpp Linux/VMwareProbe.hpp \
                                 Linux/ReferenceStorage.hpp Kernel/Compress.UHPP $(HOST_COMPRESS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $< $(HOST_COMPRESS)

$(BUILD)/Linux/JobFrames.HC: $(BUILD)/Linux/TestVMwareDoc Linux/Fixtures/JobFrames.HC Linux/Fixtures/DocLinkSources/HomeSys.HC
	$< job-frames > $@

$(BUILD)/vmware-optical.iso: $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) Linux/Fixtures/FileBackedRedSeaProbe.HC
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ --file Linux/Fixtures/FileBackedRedSeaProbe.HC

$(BUILD)/vmware-doc.iso: $(BUILD)/vmware-optical.iso $(KCFG_FILES) Linux/Fixtures/KCfgChoices.HC $(DISTRO_AC_WORDS) $(VMWARE_DICT) $(VMWARE_REZIP) Home/Snippets/RunGodDict.HC $(VMWARE_MEM_FILES) $(VMWARE_PAINTINGS)
$(BUILD)/vmware-doc.iso: $(VMWARE_CIRCUIT) $(VMWARE_MOVIE) Doc/EdPullDown.DD
$(BUILD)/vmware-doc.iso: $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(PROBE_SOURCES) $(VMWARE_DOC_FILES) \
		$(COMPILER_RESOURCE) $(COMPILER_MODULE) $(ADAM_STARTUP_SOURCES) $(ADAM_STARTUP_DOCS) \
		$(GOD_VOCAB) $(STARTUP_DOC) $(TEST_NATIVE_MAP_FILES) Linux/MakeVMware.mk
	printf '%s\n' $(VMWARE_DOC_PROBES) GrInitTime GodDictSetup MapFileErrors DocLineOutput DocInputSwitch DocFileErrors RunGodDict GodDictProbe SupplementalMemory PaintingsProbe SupplementalCircuit RezipProbe > $(BUILD)/VMwareDoc.LST
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home \
		--compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --compress-at Doc/EdPullDown.DD.Z Doc/EdPullDown.DD \
		$(addprefix --file ,$(VMWARE_DOC_FILES)) \
		--file-at Embedded.ISO.C $(BUILD)/vmware-optical.iso \
		$(KCFG_ARGS) --file Linux/Fixtures/KCfgChoices.HC --file Home/Snippets/RunGodDict.HC \
		--compress-at $(VMWARE_DICT).Z $(VMWARE_DICT) --file-at $(DISTRO_AC_WORDS) $(DISTRO_AC_WORDS) \
		$(foreach file,$(VMWARE_MEM_FILES) $(VMWARE_PAINTINGS) $(VMWARE_CIRCUIT) $(VMWARE_MOVIE),--compress-at $(file).Z $(file)) \
		--compress-at $(VMWARE_REZIP).Z $(VMWARE_REZIP) $(TEST_NATIVE_MAP_ARGS) \
		--file-at Linux/ProbeSources.BIN $(PROBE_SOURCES) --file-at Linux/ProbeFiles.LST $(BUILD)/VMwareDoc.LST

.PHONY: vmware-doc test-vmware-doc test-vmware-times test-vmware-clock-reader
vmware-doc: $(BUILD)/Linux/TestVMwareDoc $(VMWARE_TOOL) $(BUILD)/vmware-doc.iso
	$< prepare "$(TEMPLEOS_REFERENCE_ISO)" "$(BUILD)/vmware-doc-reference.iso" "$(BUILD)/vmware-optical.iso"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) stock "$(BUILD)/vmware-doc-reference.iso" "$(VMWARE_DIR)/TempleOS-Doc"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) dvd "$(BUILD)/vmware-doc.iso" "$(VMWARE_DIR)/UnholyOS-Doc"

# Each pair owns a new directory. Only stop a guest after its own
# vmrun start succeeds, including when the serial wait times out.
define run_vmware_probe
	vmx="$(call vmx_path,$(1))"; \
	  "$(VMRUN)" -T ws start "$$vmx" nogui || exit 1; \
	  result=0; $< wait "$(VMWARE_DIR)/$(1)/serial.log" || result=$$?; \
	  "$(VMRUN)" -T ws stop "$$vmx" hard || exit 1; exit $$result
endef

.PHONY: run-vmware-ram
run-vmware-ram: $(VMWARE_RAM) $(VMWARE_TOOL) $(RUN_ISO) Linux/Fixtures/RamDiskReboot.HC
	$< prepare "$(TEMPLEOS_REFERENCE_ISO)" "$(RUN_ISO)" "$(VMWARE_DIR)"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) stock "$(VMWARE_DIR)/stock.iso" "$(VMWARE_DIR)/TempleOS-RAM"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) dvd "$(VMWARE_DIR)/rewrite.iso" "$(VMWARE_DIR)/UnholyOS-RAM"
	$(call run_vmware_probe,TempleOS-RAM)
	$(call run_vmware_probe,UnholyOS-RAM)

.PHONY: run-vmware-doc run-vmware-times
run-vmware-doc run-vmware-times: $(BUILD)/Linux/TestVMwareDoc $(VMWARE_TOOL) $(BUILD)/vmware-doc.iso
	$< pair "$(TEMPLEOS_REFERENCE_ISO)" "$(BUILD)/vmware-optical.iso" "$(BUILD)/vmware-doc.iso" "$(VMWARE_DIR)"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) stock "$(VMWARE_DIR)/stock.iso" "$(VMWARE_DIR)/TempleOS-Doc"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) dvd "$(VMWARE_DIR)/rewrite.iso" "$(VMWARE_DIR)/UnholyOS-Doc"
	$(call run_vmware_probe,TempleOS-Doc)
	$(call run_vmware_probe,UnholyOS-Doc)
	$< $(if $(filter run-vmware-times,$@),times,compare) "$(VMWARE_DIR)/TempleOS-Doc/serial.log" "$(VMWARE_DIR)/UnholyOS-Doc/serial.log"

test-vmware-clock-reader: $(BUILD)/Linux/TestVMwareDoc
	$< test

test: test-vmware-clock-reader

test-vmware-times: $(BUILD)/Linux/TestVMwareDoc
	$< times "$(VMWARE_DIR)/TempleOS-Doc/serial.log" "$(VMWARE_DIR)/UnholyOS-Doc/serial.log"

test-vmware-doc: $(BUILD)/Linux/TestVMwareDoc
	$< compare "$(VMWARE_DIR)/TempleOS-Doc/serial.log" "$(VMWARE_DIR)/UnholyOS-Doc/serial.log"

$(BUILD)/Linux/TestVMwareATA: Linux/TestVMwareATA.cpp Linux/TestATADisk.hpp Linux/TestMediaWrite.hpp \
		Linux/BootMedia.hpp Linux/VMwareProbe.hpp
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

.PHONY: vmware-ata test-vmware-ata
vmware-ata: $(BUILD)/Linux/TestVMwareATA $(VMWARE_TOOL) $(ATA_PARTITIONS_ISO) $(FAT_WRITE_DISK)
	mkdir -p "$(VMWARE_DIR)"
	$< prepare "$(TEMPLEOS_REFERENCE_ISO)" "$(FAT_WRITE_DISK)" "$(ATA_PARTITIONS_ISO)" "$(VMWARE_DIR)"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) --scratch-disk "$(VMWARE_DIR)/ata.img" stock "$(VMWARE_DIR)/ata-reference.iso" "$(VMWARE_DIR)/TempleOS-ATA"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) --scratch-disk "$(VMWARE_DIR)/ata.img" dvd "$(VMWARE_DIR)/ata-native.iso" "$(VMWARE_DIR)/UnholyOS-ATA"

test-vmware-ata: $(BUILD)/Linux/TestVMwareATA $(FAT_WRITE_DISK)
	$< compare "$(FAT_WRITE_DISK)" "$(VMWARE_DIR)/ata.img" "$(VMWARE_DIR)/TempleOS-ATA" "$(VMWARE_DIR)/UnholyOS-ATA"

VMWARE_COMM_SOURCE := Home/Supplemental/Sup1CodeScraps/Comm/CommTest.HC
VMWARE_COMM_NAME = $(if $(VMWARE_COMM_PIPE),$(VMWARE_COMM_PIPE),UnholyOS-Comm)

$(BUILD)/Linux/TestVMwareComm: Linux/TestVMwareComm.cpp Linux/BootMedia.hpp Linux/VMwareProbe.hpp
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

$(BUILD)/vmware-comm.iso: $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(PROBE_SOURCES) $(VMWARE_COMM_SOURCE) \
		$(COMPILER_RESOURCE) $(COMPILER_MODULE) $(ADAM_STARTUP_SOURCES) $(ADAM_STARTUP_DOCS) \
		$(GOD_VOCAB) $(STARTUP_DOC) Linux/MakeVMware.mk Linux/Fixtures/CommEcho.HC Doc/Comm.HC
	printf '%s\n' CommEcho > $(BUILD)/VMwareComm.LST
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home \
		--compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --file Linux/Fixtures/CommEcho.HC \
		--file-at Doc/Comm.HC Doc/Comm.HC --compress-at $(VMWARE_COMM_SOURCE).Z $(VMWARE_COMM_SOURCE) \
		--file-at Linux/ProbeSources.BIN $(PROBE_SOURCES) --file-at Linux/ProbeFiles.LST $(BUILD)/VMwareComm.LST

.PHONY: vmware-comm
vmware-comm: $(BUILD)/Linux/TestVMwareComm $(VMWARE_TOOL) $(BUILD)/vmware-comm.iso
	$< "$(TEMPLEOS_REFERENCE_ISO)" "$(BUILD)/vmware-comm-reference.iso"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) --comm-pipe "$(VMWARE_COMM_NAME)-stock" stock "$(BUILD)/vmware-comm-reference.iso" "$(VMWARE_DIR)/TempleOS-Comm"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) --comm-pipe "$(VMWARE_COMM_NAME)" dvd "$(BUILD)/vmware-comm.iso" "$(VMWARE_DIR)/UnholyOS-Comm"

VMWARE_FAT_PROBES := DriveInitProbe AtaSectorState AtaWriteGroups Fat32InfoProbe FatSectorCacheNativeProbe FatSectorRestore
VMWARE_FAT_FILES := $(addsuffix .HC,$(addprefix Linux/Fixtures/,$(VMWARE_FAT_PROBES)))

$(BUILD)/Linux/TestVMwareFAT: Linux/TestVMwareFAT.cpp Linux/BootMedia.hpp Linux/VMwareProbe.hpp
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

$(BUILD)/vmware-fat.iso: $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(PROBE_SOURCES) $(VMWARE_FAT_FILES) \
		$(COMPILER_RESOURCE) $(COMPILER_MODULE) $(ADAM_STARTUP_SOURCES) $(ADAM_STARTUP_DOCS) \
		$(GOD_VOCAB) $(STARTUP_DOC) Linux/MakeVMware.mk
	printf '%s\n' $(VMWARE_FAT_PROBES) > $(BUILD)/VMwareFAT.LST
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home \
		--compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) $(addprefix --file ,$(VMWARE_FAT_FILES)) \
		--file-at Linux/ProbeSources.BIN $(PROBE_SOURCES) --file-at Linux/ProbeFiles.LST $(BUILD)/VMwareFAT.LST

.PHONY: vmware-fat test-vmware-fat
vmware-fat: $(BUILD)/Linux/TestVMwareFAT $(VMWARE_TOOL) $(BUILD)/vmware-fat.iso $(FAT_WRITE_DISK)
	$< prepare "$(TEMPLEOS_REFERENCE_ISO)" "$(BUILD)/vmware-fat.iso" "$(VMWARE_DIR)" "$(FAT_WRITE_DISK)"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) --scratch-disk "$(FAT_WRITE_DISK)" stock "$(VMWARE_DIR)/reference.iso" "$(VMWARE_DIR)/TempleOS-FAT"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) --scratch-disk "$(FAT_WRITE_DISK)" dvd "$(VMWARE_DIR)/native.iso" "$(VMWARE_DIR)/UnholyOS-FAT"

test-vmware-fat: $(BUILD)/Linux/TestVMwareFAT $(FAT_WRITE_DISK)
	$< compare "$(VMWARE_DIR)" "$(FAT_WRITE_DISK)"

.PHONY: test-vmware-fat-media
test-vmware-fat-media: $(BUILD)/vmware-fat.iso $(FAT_WRITE_DISK) $(BOOT_TEST) $(BUILD)/Linux/TestVMwareFAT $(VMWARE_TOOL)
	$(BOOT_TEST) --vmware-fat "$(QEMU)" $< $(FAT_WRITE_DISK)

test: test-vmware-fat-media
