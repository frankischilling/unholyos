DEBUG_DISTRO_ISO := $(BUILD)/debug-distro-test.iso
DEBUG_DISTRO_ROOT := Home/Supplemental/Sup1Distro
DEBUG_DISTRO_FILES := DbgStartOS.HC DbgMakeAdam.HC DbgMount.HC
DEBUG_DISTRO_SRC := $(filter %.HH,$(HOLYC_HEADERS)) $(filter Kernel/BlkDev/%,$(HOLYC_PROJECTS))
DEBUG_DISTRO_ADAM := $(addprefix Adam/,AExts.HC AMath.HC Training.HC AMem.HC TaskRep.HC)
DEBUG_DISTRO_DVD := $(BUILD)/Kernel/DebugDVD.BIN.C
DEBUG_DISTRO_RAM := $(BUILD)/Kernel/DebugRAM.BIN.C
$(DEBUG_DISTRO_DVD) $(DEBUG_DISTRO_RAM) &: $(DEBUG_DISTRO_TOOL) $(KERNEL)
	$(DEBUG_DISTRO_TOOL) --warm $(KERNEL) $(DEBUG_DISTRO_DVD) $(DEBUG_DISTRO_RAM)

DEBUG_DISTRO_INPUTS := $(COMPILER_MODULE) $(HEAP_HEADER) \
		$(COMPILER_RESOURCE) $(addprefix $(DOC_LINK_ROOT),$(DEBUG_DISTRO_SRC)) $(DEBUG_DISTRO_ADAM) \
		$(addprefix $(DEBUG_DISTRO_ROOT)/,$(DEBUG_DISTRO_FILES)) Linux/MakeDistroTests.mk
DEBUG_DISTRO_ARGS := --compress-at Compiler/Compiler.BIN.Z $(COMPILER_MODULE) \
		--compress-at $(COMPILER_RESOURCE).Z $(COMPILER_RESOURCE) \
		$(foreach path,$(DEBUG_DISTRO_SRC),--compress-at $(path).Z $(call guest_header,$(path))) \
		$(foreach path,$(DEBUG_DISTRO_ADAM),--compress-at $(path).Z $(path))
$(DEBUG_DISTRO_ISO): $(DEBUG_DISTRO_DVD) $(DEBUG_DISTRO_RAM) $(LOADER) $(ISO_TOOL) \
		$(DEBUG_DISTRO_INPUTS) Linux/Fixtures/DebugDistroBoot.HC
	$(ISO_TOOL) $(LOADER) $(DEBUG_DISTRO_DVD) $@ --file-at Debug.BIN.C $(DEBUG_DISTRO_RAM) \
		--file-at StartOS.HC Linux/Fixtures/DebugDistroBoot.HC $(DEBUG_DISTRO_ARGS) \
		$(foreach name,$(DEBUG_DISTRO_FILES),--compress-at Sup1Distro/$(name).Z $(DEBUG_DISTRO_ROOT)/$(name))

$(BUILD)/Kernel/DbgDistro.BIN: $(DEBUG_DISTRO_INPUTS) $(ISO_TOOL)
	@mkdir -p $(@D)
	$(ISO_TOOL) --ram-drive 4096 $@ $(DEBUG_DISTRO_ARGS) \
		--compress-at StartOS.HC.Z $(DEBUG_DISTRO_ROOT)/DbgStartOS.HC \
		--compress-at Adam/MakeAdam.HC.Z $(DEBUG_DISTRO_ROOT)/DbgMakeAdam.HC \
		--compress-at Adam/DbgMount.HC.Z $(DEBUG_DISTRO_ROOT)/DbgMount.HC

$(BUILD)/Kernel/DebugEmbedded.BIN.C: $(KERNEL) $(BUILD)/Kernel/DbgDistro.BIN $(DEBUG_DISTRO_TOOL)
	$(DEBUG_DISTRO_TOOL) --embed $< $(BUILD)/Kernel/DbgDistro.BIN $@

$(BUILD)/debug-distro.iso: $(BUILD)/Kernel/DebugEmbedded.BIN.C $(LOADER) $(ISO_TOOL)
	$(ISO_TOOL) $(LOADER) $< $@

.PHONY: debug-distro test-debug-distro
debug-distro: $(BUILD)/debug-distro.iso
test-debug-distro: $(DEBUG_DISTRO_ISO) $(BOOT_TEST) $(BUILD)/debug-distro.iso
	$(BOOT_TEST) --debug-distro "$(QEMU)" $< $(BUILD)/debug-distro
	$(BOOT_TEST) --debug-embedded "$(QEMU)" $(BUILD)/debug-distro.iso $(BUILD)/debug-embedded

.PHONY: test-digital-logic
test-digital-logic: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --digital-logic "$(QEMU)" $(ISO) $(BUILD)/digital-logic

# TimeClock runs on the rebuilt DVD. Vocabulary runs with the word searches.
.PHONY: test-original-apps
test-original-apps: test-boot-startup-512 test-search-demos test-digital-logic \
	test-gr-models test-span test-to-the-front test-keep-away test-titanium \
	test-x-caliber test-strut test-budget test-psalmody

DISTRO_APP_TESTS := test-raindrops test-mass-spring test-window-zbuf test-gr-models test-pan-text test-palette-demo test-grid-demo test-lines-demo test-raw-graphics-demos test-shadow-demo test-char-animation
DISTRO_APP_TESTS += test-span
DISTRO_APP_TESTS += test-sprite-plot-3d test-sprite-raw test-speedline-demo test-wait-cursor test-font-editor test-zoom-planes test-text-foreground
DISTRO_APP_TESTS += test-screen-overlay
DISTRO_APP_TESTS += test-game-template test-circle-trace test-void-args test-to-the-front
DISTRO_APP_TESTS += test-keep-away test-titanium test-x-caliber
DISTRO_APP_TESTS += test-screen-compose
DISTRO_APP_TESTS += test-horizontal-lines
DISTRO_APP_TESTS += test-bitmap-points
DISTRO_APP_TESTS += test-window-points
DISTRO_APP_TESTS += test-bmp-codecs
DISTRO_APP_TESTS += test-bitmap-transform
DISTRO_APP_TESTS += test-dc-callback-identity
DISTRO_APP_TESTS += test-flood-spans
DISTRO_APP_TESTS += test-sprite-collision
DISTRO_APP_TESTS += test-sprite-outline
DISTRO_APP_TESTS += test-lattice
DISTRO_APP_TESTS += test-pick-demo test-pick-3d test-light-table test-low-pass-filter test-bounce test-scroll-bars test-rotate-tank
DISTRO_APP_TESTS += test-net-of-dots test-budget test-psalmody test-window-grab test-ring3-demo test-stack-grow-demo
DISTRO_APP_TESTS += test-wallpaper-fish test-wallpaper-ctrl test-slider-demo test-drive-reports
DISTRO_APP_TESTS += test-cartesian test-doc-list test-click-callback test-doc-display
# Give each link scan its own guest. The combined TestBoot modes still run
# the checks in one session for anyone tracing state between probes.
DOLDOC_DVD_TESTS := test-doldoc-search test-doldoc-manuals-1 test-doldoc-manuals-2 \
                    test-doldoc-files-1 test-doldoc-files-2 test-doldoc-index test-doldoc-editor \
                    test-doldoc-sources test-doldoc-guides
DISTRO_APP_TESTS += $(DOLDOC_DVD_TESTS)
.PHONY: test-doldoc-help test-doldoc-manuals test-doldoc-files
test-doldoc-help: $(DOLDOC_DVD_TESTS)
test-doldoc-manuals: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doldoc-manuals "$(QEMU)" $< $(BUILD)/doldoc-manuals
test-doldoc-files: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doldoc-files "$(QEMU)" $< $(BUILD)/doldoc-files
DISTRO_APP_TESTS += test-adam-help
DISTRO_APP_TESTS += test-life-demo test-life-aot
DISTRO_APP_TESTS += test-hanoi test-mouse-demo
DISTRO_APP_TESTS += test-math-audio-demo test-keyboard-sound-demos
DISTRO_APP_TESTS += test-game-collision test-whap
DISTRO_APP_TESTS += test-halogen test-the-dead
DISTRO_APP_TESTS += test-big-guns test-tree-checkers test-flap-bat
DISTRO_APP_TESTS += test-dun-gen test-castle-frankenstein test-black-diamond
DISTRO_APP_TESTS += test-strut test-zing test-elephant-walk
SUP1_GAME_TESTS := test-sup1-b17 test-sup1-coach test-sup1-flappy \
                   test-sup1-missile-defense test-sup1-rocks test-sup1-chess \
                   test-sup1-dining-stars test-sup1-pilgrims test-sup1-after-egypt \
                   test-sup1-chess-include test-sup1-missile-defense-include \
                   test-sup1-rocks-include test-sup1-pilgrims-include
DISTRO_APP_TESTS += $(SUP1_GAME_TESTS) test-bling-include
DISTRO_APP_TESTS += test-supplemental-binrep
DISTRO_APP_TESTS += test-supplemental-words
DISTRO_APP_TESTS += test-compiler-headers
DISTRO_APP_TESTS += test-tour-programs test-tour-macros test-tour-source
DISTRO_APP_TESTS += test-tour-search test-tour-masks test-tour-filter
DISTRO_APP_TESTS += test-tour-debugging test-tour-type test-tour-suite
DISTRO_APP_TESTS += test-supplemental-runtime
DISTRO_APP_TESTS += test-supplemental-editing
DISTRO_APP_TESTS += test-supplemental-cyrillic-font
DISTRO_APP_TESTS += test-supplemental-movie-bmp
DISTRO_APP_TESTS += test-supplemental-bmp-view test-supplemental-theme
DISTRO_APP_TESTS += test-supplemental-hymns test-supplemental-awake
DISTRO_APP_TESTS += test-supplemental-hymn-interpolation
DISTRO_APP_TESTS += test-fill-tri test-float-branches
DISTRO_APP_TESTS += test-adam-math-native test-ode-steps
DISTRO_APP_TESTS += test-training-native
DISTRO_APP_TESTS += test-matrix-native test-curve-native test-dc-native
DISTRO_APP_TESTS += test-face-native test-ink-native test-cells-native
DISTRO_APP_TESTS += test-shape-native
DISTRO_APP_TESTS += test-bitmap-native
DISTRO_APP_TESTS += test-sprite-records
DISTRO_APP_TESTS += test-sprite-native
DISTRO_APP_TESTS += test-sprite-codec
DISTRO_APP_TESTS += test-mesh-native
DISTRO_APP_TESTS += test-bitmap-editor
DISTRO_APP_TESTS += test-sprite-sidebar
DISTRO_APP_TESTS += test-sprite-transform
DISTRO_APP_TESTS += test-sprite-control
DISTRO_APP_TESTS += test-sprite-main
DISTRO_APP_TESTS += test-adam-heap
DISTRO_APP_TESTS += test-supplemental-debug-adam
DISTRO_APP_TESTS += test-supplemental-reindent
DISTRO_APP_TESTS += test-supplemental-sprite-conversion
DISTRO_APP_TESTS += test-supplemental-processor-defines
DISTRO_APP_TESTS += test-supplemental-point-records
DISTRO_APP_TESTS += test-supplemental-key-help
DISTRO_APP_TESTS += test-supplemental-hd-compile test-supplemental-synth
DISTRO_APP_TESTS += test-sun-moon test-vga-sprite-animations
DISTRO_APP_TESTS += test-compiler-lectures test-mini-compiler test-fixed-point-lecture
DISTRO_APP_TESTS += test-assembler-demos test-supplemental-boot
DISTRO_APP_TESTS += test-infile-demos
DISTRO_APP_TESTS += test-f64-file-demos
DISTRO_APP_TESTS += test-carry-demo
DISTRO_APP_TESTS += test-time-ins
DISTRO_APP_TESTS += test-interrupt-demo
DISTRO_APP_TESTS += test-doldoc-conversion
DISTRO_APP_TESTS += test-doldoc-demos
DISTRO_APP_TESTS += test-doldoc-sprite-menu
DISTRO_APP_TESTS += test-disk-demos
DISTRO_APP_TESTS += test-file-templates
DISTRO_APP_TESTS += test-language-templates
DISTRO_APP_TESTS += test-search-demos
DISTRO_APP_TESTS += test-web-log-demos
DISTRO_APP_TESTS += test-debugger-demos
DISTRO_APP_TESTS += test-dictionary-marker
DISTRO_APP_TESTS += test-autocomplete-reset
DISTRO_APP_TESTS += test-statement-diagnostics test-core-language-demos test-keyboard-lookup
DISTRO_APP_TESTS += test-global-initializers
DISTRO_APP_TESTS += test-word-defaults
DISTRO_APP_TESTS += test-static-initializers
DISTRO_APP_TESTS += test-aot-module-order
DISTRO_APP_TESTS += test-aot-import-calls
DISTRO_APP_TESTS += test-aot-import-data
DISTRO_APP_TESTS += test-aot-import-power
DISTRO_APP_TESTS += test-aot-asm-import-expr
DISTRO_APP_TESTS += test-aot-typed-asm-import
DISTRO_APP_TESTS += test-aot-asm-label-distances
DISTRO_APP_TESTS += test-asm-label-sums
DISTRO_APP_TESTS += test-asm-label-chains
DISTRO_APP_TESTS += test-asm-label-products
DISTRO_APP_TESTS += test-asm-label-layout
DISTRO_APP_TESTS += test-pointer-right
DISTRO_APP_TESTS += test-assignment-address test-register-arithmetic test-bling
DISTRO_APP_TESTS += test-home-snippets test-help-symbols
DISTRO_APP_TESTS += test-float-equality
DISTRO_APP_TESTS += test-ostest-build test-ostest-prefix-titanium test-ostest-apps test-ostest-games
.PHONY: test-flood-spans-4
test-flood-spans-4: $(DISTRO_PROBE_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --flood-spans "$(QEMU)" $(DISTRO_PROBE_ISO) $(BUILD)/flood-spans-4 4

test: test-flood-spans-4

PRIMES_TESTS := test-primes-1 test-primes-4
.PHONY: test-primes $(PRIMES_TESTS)
test-primes: $(PRIMES_TESTS)

$(PRIMES_TESTS): test-primes-%: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --primes "$(QEMU)" $(ISO) $(BUILD)/primes-$* $*

test: $(PRIMES_TESTS)

MULTICORE_DEMO_TESTS := test-multicore-demos-1 test-multicore-demos-4
.PHONY: $(MULTICORE_DEMO_TESTS)
$(MULTICORE_DEMO_TESTS): test-multicore-demos-%: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --multicore-demos "$(QEMU)" $(ISO) $(BUILD)/multicore-demos-$* $*

.PHONY: test-multicore-load
test-multicore-load: $(HDD_IMAGE) $(BOOT_TEST)
	$(BOOT_TEST) --multicore-load "$(QEMU)" $(HDD_IMAGE) $(BUILD)/multicore-load

.PHONY: test-ostest-disk
test-ostest-disk: $(HDD_IMAGE) $(BOOT_TEST)
	$(BOOT_TEST) --ostest-disk "$(QEMU)" $(HDD_IMAGE) $(BUILD)/ostest-disk

.PHONY: test-ostest-multicore
test-ostest-multicore: $(HDD_IMAGE) $(BOOT_TEST)
	$(BOOT_TEST) --ostest-multicore "$(QEMU)" $(HDD_IMAGE) $(BUILD)/ostest-multicore

test: $(MULTICORE_DEMO_TESTS) test-multicore-load test-ostest-multicore

TASK_CLEANUP_TESTS := test-task-cleanup-1 test-task-cleanup-2
.PHONY: $(TASK_CLEANUP_TESTS)
$(TASK_CLEANUP_TESTS): test-task-cleanup-%: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --task-cleanup "$(QEMU)" $(ISO) $(BUILD)/task-cleanup-$* $*

test: $(TASK_CLEANUP_TESTS)

RANGE_DEMO_TESTS := test-range-demos-1 test-range-demos-4
.PHONY: $(RANGE_DEMO_TESTS)
$(RANGE_DEMO_TESTS): test-range-demos-%: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --range-demos "$(QEMU)" $(ISO) $(BUILD)/range-demos-$* $*

test: $(RANGE_DEMO_TESTS)

PCI_INTERRUPT_TESTS := test-pci-interrupts-1 test-pci-interrupts-4
.PHONY: $(PCI_INTERRUPT_TESTS)
$(PCI_INTERRUPT_TESTS): test-pci-interrupts-%: $(DISTRO_PROBE_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --pci-interrupts "$(QEMU)" $(DISTRO_PROBE_ISO) $(BUILD)/pci-interrupts-$* $*

test: $(PCI_INTERRUPT_TESTS)

.PHONY: test-mp-radix
test-mp-radix: $(MP_RADIX_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --mp-radix "$(QEMU)" $(MP_RADIX_TEST_ISO) $(BUILD)/mp-radix 4

test: test-mp-radix

DISTRO_PROBE_TESTS := test-lines-demo test-void-args test-screen-compose test-horizontal-lines \
	test-bitmap-transform test-flood-spans test-supplemental-binrep test-supplemental-runtime \
	test-supplemental-editing test-supplemental-movie-bmp test-supplemental-reindent \
	test-supplemental-sprite-conversion test-supplemental-key-help test-disk-demos \
	test-file-templates test-language-templates test-search-demos test-web-log-demos \
	test-dictionary-marker test-word-defaults test-float-equality
ifneq ($(strip $(SCHEDULED_FRAMES) $(SCHEDULED_PROFILE) $(SCHEDULED_LOS)),)
DISTRO_PROBE_TESTS += test-big-guns test-tree-checkers test-to-the-front test-dun-gen test-black-diamond
endif

.PHONY: $(DISTRO_APP_TESTS) test-ostest-prefix test-ostest-games-fresh
$(DISTRO_PROBE_TESTS): test-%: $(DISTRO_PROBE_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --$* "$(QEMU)" $< $(BUILD)/$*

$(BUILD)/Linux/TestACWord: Linux/Fixtures/ACWordProbe.cpp $(BUILD)/Adam/AutoComplete/ACFill.o $(KERNEL_A_HEADERS) Kernel/KernelB.UHPP Adam/AutoComplete/AutoComplete.UHPP
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -fno-pie -no-pie -Wl,--gc-sections -o $@ $(filter %.cpp %.o,$^)

$(BUILD)/Linux/ACWords.DATA: $(DISTRO_AC_WORDS) $(EXPAND_ARCHIVE)
	mkdir -p $(@D)
	$(EXPAND_ARCHIVE) $< $@.tmp
	mv $@.tmp $@

.PHONY: test-ac-word
test-ac-word: $(BUILD)/Linux/TestACWord $(AC_WORDS) $(BUILD)/Linux/ACWords.DATA
	$< $(AC_WORDS)
	$< $(BUILD)/Linux/ACWords.DATA

test-dictionary-marker: test-ac-word

# Keep the host check and its guest in one Make job. A separate phony
# prerequisite can leave a long scan waiting behind the rest of the shard.
$(filter-out $(DISTRO_PROBE_TESTS),$(DISTRO_APP_TESTS)) test-ostest-prefix test-ostest-games-fresh: test-%: $(ISO) $(BOOT_TEST)
	$(filter $(BUILD)/Linux/TestDocSourceState $(BUILD)/Linux/TestSpriteBounds,$^)
	$(DISTRO_TEST_ENV) $(BOOT_TEST) --$* "$(QEMU)" $< $(BUILD)/$*

test: test-debug-distro test-digital-logic $(DISTRO_APP_TESTS)

$(BUILD)/Linux/TestSpriteBounds: Linux/Fixtures/SpriteBounds.cpp $(BUILD)/Adam/Gr/SpriteNew.o Adam/Gr/Gr.UHPP $(KERNEL_A_HEADERS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -fno-pie -no-pie -Wl,--gc-sections -o $@ $(filter %.cpp %.o,$^)

.PHONY: test-sprite-bounds
test-sprite-bounds: $(BUILD)/Linux/TestSpriteBounds
	$<

test-sprite-records: $(BUILD)/Linux/TestSpriteBounds

$(BUILD)/Linux/TestDocSourceState: Linux/Fixtures/DocSourceState.cpp $(BUILD)/Adam/DolDoc/DocSource.o Adam/DolDoc/DocSource.UHPP Adam/DolDoc/DolDoc.UHPP $(KERNEL_A_HEADERS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -fno-pie -no-pie -Wl,--gc-sections -o $@ $(filter %.cpp %.o,$^)

.PHONY: test-doc-source-state
test-doc-source-state: $(BUILD)/Linux/TestDocSourceState
	$<

test-doldoc-sources: $(BUILD)/Linux/TestDocSourceState

.PHONY: test-thin-line3
test-thin-line3: $(DISTRO_PROBE_ISO) $(BOOT_TEST)
	THIN_LINE3_BENCH=1 $(BOOT_TEST) --horizontal-lines "$(QEMU)" $(DISTRO_PROBE_ISO) $(BUILD)/thin-line3

test: test-thin-line3

.PHONY: test-thin-plot
test-thin-plot: $(DISTRO_PROBE_ISO) $(BOOT_TEST)
	THIN_PLOT_BENCH=1 $(BOOT_TEST) --horizontal-lines "$(QEMU)" $(DISTRO_PROBE_ISO) $(BUILD)/thin-plot

test: test-thin-plot

.PHONY: test-glyphs
test-glyphs: $(DISTRO_PROBE_ISO) $(BOOT_TEST)
	GLYPH_BENCH=1 $(BOOT_TEST) --screen-compose "$(QEMU)" $(DISTRO_PROBE_ISO) $(BUILD)/glyphs

test: test-glyphs

.PHONY: test-supplemental-raw
test-supplemental-raw: $(DISTRO_PROBE_ISO) $(BOOT_TEST) $(FAT_WRITE_DISK)
	mkdir -p $(BUILD)/supplemental-raw
	cp $(FAT_WRITE_DISK) $(BUILD)/supplemental-raw/owned.img
	$(BOOT_TEST) --supplemental-raw "$(QEMU)" $(DISTRO_PROBE_ISO) $(BUILD)/supplemental-raw
	$(BOOT_TEST) --supplemental-rezip "$(QEMU)" $(DISTRO_PROBE_ISO) $(BUILD)/supplemental-rezip

test: test-supplemental-raw

.PHONY: test-supplemental-memory
test-supplemental-memory: $(DISTRO_PROBE_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --supplemental-memory "$(QEMU)" $(DISTRO_PROBE_ISO) $(BUILD)/supplemental-memory

test: test-supplemental-memory

COMM_TEST_ISO := $(BUILD)/comm-test.iso
$(COMM_TEST_ISO): $(LOADER) $(KERNEL) $(ISO_TOOL) $(DISTRO_MEDIA) $(AC_STANDBY) Linux/MakeDistro.mk Linux/Fixtures/CommProbe.HC
	$(ISO_TOOL) $(LOADER) $(KERNEL) $@ $(DISTRO_ARGS) --compress-at $(AC_STANDBY).Z $(AC_STANDBY) --file Linux/Fixtures/CommProbe.HC

.PHONY: test-comm
test-comm: $(COMM_TEST_ISO) $(ISO) $(BOOT_TEST) $(BUILD)/Linux/TestVMwareComm $(BUILD)/Linux/VMware $(BUILD)/vmware-comm.iso
	$(BOOT_TEST) --comm "$(QEMU)" $(COMM_TEST_ISO) $(BUILD)/comm
	$(BOOT_TEST) --comm-example "$(QEMU)" $(ISO) $(BUILD)/comm-example

test: test-comm

.PHONY: test-webcam-window
test-webcam-window: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --webcam-window "$(QEMU)" $(TEST_ISO) $(BUILD)/webcam-window

test: test-webcam-window

.PHONY: test-window-border-unwind
test-window-border-unwind: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --window-border-unwind "$(QEMU)" $(TEST_ISO) $(BUILD)/window-border-unwind

test: test-window-border-unwind

.PHONY: test-window-pointer
test-window-pointer: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --window-pointer "$(QEMU)" $(TEST_ISO) $(BUILD)/window-pointer

test: test-window-pointer

.PHONY: test-window-doc-release-unwind
test-window-doc-release-unwind: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --window-doc-release-unwind "$(QEMU)" $(TEST_ISO) $(BUILD)/window-doc-release-unwind

test: test-window-doc-release-unwind

.PHONY: test-window-grab-unwind
test-window-grab-unwind: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --window-grab-unwind "$(QEMU)" $(TEST_ISO) $(BUILD)/window-grab-unwind

test: test-window-grab-unwind

.PHONY: test-doc-print
test-doc-print: $(DOC_CALLBACKS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-print "$(QEMU)" $(DOC_CALLBACKS_TEST_ISO) $(BUILD)/doc-print

test: test-doc-print

.PHONY: test-ac-callbacks
test-ac-callbacks: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --ac-callbacks "$(QEMU)" $(TEST_ISO) $(BUILD)/ac-callbacks

test: test-ac-callbacks

.PHONY: test-utility-commands
test-utility-commands: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --utility-commands "$(QEMU)" $(TEST_ISO) $(BUILD)/utility-commands

test: test-utility-commands

.PHONY: test-doc-bin-commands
test-doc-bin-commands: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-bin-commands "$(QEMU)" $(TEST_ISO) $(BUILD)/doc-bin-commands

test: test-doc-bin-commands

.PHONY: test-doc-recalc-entries
test-doc-recalc-entries: $(DOC_CALLBACKS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-recalc-entries "$(QEMU)" $(DOC_CALLBACKS_TEST_ISO) $(BUILD)/doc-recalc-entries

test: test-doc-recalc-entries

.PHONY: test-kernel-c
test-kernel-c: $(DOC_CALLBACKS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --kernel-c "$(QEMU)" $(DOC_CALLBACKS_TEST_ISO) $(BUILD)/kernel-c

test: test-kernel-c

.PHONY: test-compiler-trace
test-compiler-trace: $(DOC_CALLBACKS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --compiler-trace "$(QEMU)" $(DOC_CALLBACKS_TEST_ISO) $(BUILD)/compiler-trace

test: test-compiler-trace

.PHONY: test-compiler-pass-trace
test-compiler-pass-trace: $(DOC_CALLBACKS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --compiler-pass-trace "$(QEMU)" $(DOC_CALLBACKS_TEST_ISO) $(BUILD)/compiler-pass-trace

test: test-compiler-pass-trace

.PHONY: test-transform-demo
test-transform-demo: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --transform-demo "$(QEMU)" $(ISO) $(BUILD)/transform-1 1
	$(BOOT_TEST) --transform-demo "$(QEMU)" $(ISO) $(BUILD)/transform-4 4

test: test-transform-demo

.PHONY: test-task-report
test-task-report: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --task-report "$(QEMU)" $(ISO) $(BUILD)/task-report-1 1
	$(BOOT_TEST) --task-report "$(QEMU)" $(ISO) $(BUILD)/task-report-4 4

test: test-task-report

.PHONY: test-mouse-state
test-mouse-state: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --mouse-state "$(QEMU)" $(ISO) $(BUILD)/mouse-state

test: test-mouse-state

.PHONY: test-window-overlays
test-window-overlays: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --window-overlays "$(QEMU)" $(ISO) $(BUILD)/window-overlays

test: test-window-overlays

.PHONY: test-window-pump
test-window-pump: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --window-pump "$(QEMU)" $(ISO) $(BUILD)/window-pump

test: test-window-pump

.PHONY: test-window-startup
test-window-startup: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --window-startup "$(QEMU)" $(ISO) $(BUILD)/window-startup

test: test-window-startup

.PHONY: test-directory-reports
test-directory-reports: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --directory-reports "$(QEMU)" $(ISO) $(BUILD)/directory-reports

test: test-directory-reports

.PHONY: test-heap-log-native
test-heap-log-native: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --heap-log-native "$(QEMU)" $(ISO) $(BUILD)/heap-log-native-1 1
	$(BOOT_TEST) --heap-log-native "$(QEMU)" $(ISO) $(BUILD)/heap-log-native-4 4

test: test-heap-log-native

.PHONY: test-memory-report
test-memory-report: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --memory-report "$(QEMU)" $(ISO) $(BUILD)/memory-report-1 1
	$(BOOT_TEST) --memory-report "$(QEMU)" $(ISO) $(BUILD)/memory-report-4 4

test: test-memory-report

POLE_ZEROS_TESTS := test-pole-zeros-1 test-pole-zeros-4
.PHONY: test-pole-zeros $(POLE_ZEROS_TESTS)
test-pole-zeros: $(POLE_ZEROS_TESTS)

$(POLE_ZEROS_TESTS): test-pole-zeros-%: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --pole-zeros "$(QEMU)" $(ISO) $(BUILD)/pole-zeros-$* $*

test: $(POLE_ZEROS_TESTS)

PREDATOR_PREY_TESTS := test-predator-prey-1 test-predator-prey-4
.PHONY: test-predator-prey $(PREDATOR_PREY_TESTS)
test-predator-prey: $(PREDATOR_PREY_TESTS)

$(PREDATOR_PREY_TESTS): test-predator-prey-%: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --predator-prey "$(QEMU)" $(ISO) $(BUILD)/predator-prey-$* $*

test: $(PREDATOR_PREY_TESTS)

DOLDOC_HD_TESTS := test-doldoc-editor-hd test-doldoc-sources-hd test-doldoc-guides-hd
CI_TEXT_TESTS := test-task-output test-task-wait test-task-shortcuts \
                 test-compiler-defines test-string-defines test-system-defines \
                 test-internal-types test-class-records test-bit-field test-frame-ptr \
                 test-address-fold test-register-allocation test-backend test-uasm-aot \
                 test-adam-math test-adam-mem test-hash-lookup test-strings \
                 test-doc-callbacks test-storage-io test-file-bmp test-file-backed-redsea \
                 test-adam-task test-kernel-c test-compiler-init test-function-records-layout \
                 test-compiler-trace test-compiler-pass-trace test-source-directives \
                 test-lex-expression test-lex-literal test-lex-save-points test-optimizer \
                 test-zero-width test-size-offset test-computed-scalar-deref test-unary-types \
                 test-fixed-array-init test-asm-directives test-asm-calls test-asm-context \
                 test-stream-context test-launch-path test-prompt-path test-color-conversions \
                 test-doc-print test-doc-to-txt test-user-terminal \
                 test-doc-tree test-doc-find test-doc-graphics test-terminal-file-menu \
                 test-doc-undo test-asm-float test-asm-grammar test-rip-address test-uasm-jit \
                 test-uasm-funrep test-format-missing-args test-compiler-parser-warning \
                 test-extern-import-option test-aot-data-heap test-menu-diagnostic \
                 test-demo-tic-tac-toe test-reboot test-debugger test-dictionary-generator \
                 test-doc-macro test-native-source-map test-doc-border-title test-popup-menus \
                 test-waveform test-sound-effects test-doc-song test-god-input test-god-bible \
                 test-god-song test-god-vocabulary

# TestPlan reads this same list from the Make database for shard placement.
CI_KVM_TESTS := $(STARTUP_BOOT_TESTS) test-boot-case-512 test-boot-case-3072 test-boot-case-4608 \
                test-host-modules test-native-imports test-late-imports test-load-api test-load-pass2 \
                test-native-link test-native-raw-compiler test-dvd-supplementary \
                test-boot-sources-rom-yes test-boot-sources-rom-no test-boot-sources-null \
                test-hard-drive-boot test-master-boot-install test-partition-boot-install \
                test-native-install-wizard test-post-install test-supplemental-boot \
                test-staff-mode test-kernel-mp $(MULTIPROC_TESTS) \
                $(TASK_CLEANUP_TESTS) test-heap-log-native test-debugger-demos \
                test-compiler-failures-desktop test-compiler-failures-adam-core \
                test-boot-ram-dvd test-boot-ram-hd test-startos-dvd test-startos-hd \
                test-supplemental-hymns test-supplemental-hymns-hd test-doldoc-sprite-menu \
                test-window-pointer test-webcam-window test-window-border-unwind \
                test-window-pixel-bounds test-window-doc-release-unwind test-window-grab-unwind \
                test-window-grab test-window-zbuf test-tour-type \
                test-budget test-window-pump test-pan-text test-font-editor \
                test-assembler-demos test-circle-trace test-f64-file-demos test-game-template \
                test-light-table test-global-initializers test-sprite-main \
                test-sprite-sidebar test-sprite-raw test-cartesian test-fill-tri \
                test-screen-overlay test-span test-to-the-front test-bling test-bling-include \
                test-kernel-cfg-ide test-kernel-cfg-explicit-ide \
                test-sprite-drawing test-sprite-bitmap test-sprite-mesh-editor \
                test-sprite-code test-sprite-text test-sprite-geometry test-sprite-curves \
                test-sprite-interpolation test-sprite-mesh test-grab-mouse \
                test-doc-sprite-hit test-doc-sprite-mesh test-ostest-games \
                test-gr-models test-supplemental-theme \
                $(MULTICORE_DEMO_TESTS) $(RANGE_DEMO_TESTS) test-time-ins test-compiler-lectures \
                $(DOLDOC_DVD_TESTS) $(DOLDOC_HD_TESTS) \
                test-distro-dvd-boot test-distro-hd-startup test-distro-tour \
                test-fixed-point-lecture test-ostest-apps test-tour-macros \
                test-ostest-prefix-titanium test-source-map test-processor-services \
                test-function-records-source test-progress test-supplemental-runtime \
                $(PREDATOR_PREY_TESTS) $(POLE_ZEROS_TESTS) \
                test-doc-clipboard $(STOCK_ONCE_TESTS) test-tour-basics test-tour-links \
                test-file-manager test-personal-menu test-sprite-resource-actions \
                test-doc-run-key test-file-diff \
                test-doc-widget-content test-doc-widget-controls test-native-kernel-image \
                test-supplemental-memory test-storage-iso test-boot-database test-tour-search \
                test-tour-debugging test-task-report test-statement-diagnostics $(CI_TEXT_TESTS) \
                test-ostest-multicore test-memory-report $(SUP1_GAME_TESTS) test-account-home test-search-demos \
                test-infile-demos test-rotate-tank test-doc-list test-assignment-address \
                test-compiler-headers test-register-arithmetic test-array-cast \
                test-compiler-diagnostic test-compiler-warning test-top-statements \
                test-mixed-chain test-aot-asm-import-expr test-aot-asm-label-distances \
                test-aot-import-calls test-aot-import-data test-aot-import-power \
                test-aot-module-order test-aot-typed-asm-import test-asm-label-chains \
                test-asm-label-layout test-asm-label-products test-asm-label-sums
ifeq ($(CI_SHARD),1)
# The native image target delegates these boots to its prerequisites.
$(filter-out test-native-install-wizard test-bling test-bling-include,$(CI_KVM_TESTS)) \
  test-native-kernel-pack $(PACKED_KERNEL_BOOTS) $(PACKED_SIZE_BOOTS) \
  test-packed-drives test-packed-debug: \
  private export FRAME_ACCEL ?= kvm:tcg
# GNU Make 4.3 passes a private export to order-only prerequisites.
# Bling waits for the rest of the shard, so set its accelerator only
# on the actual TestBoot command. Keep explicit overrides intact.
ifeq ($(origin FRAME_ACCEL),undefined)
test-bling test-bling-include: private DISTRO_TEST_ENV := FRAME_ACCEL=kvm:tcg
endif
# Keep the wizard's two full copies on TCG. Accelerate the cold boots from C and D.
test-native-install-wizard: private export INSTALL_BOOT_ACCEL ?= $(or $(FRAME_ACCEL),kvm:tcg)
$(CI_TEXT_TESTS): private export TEXT_PROBE_ACCEL = $(FRAME_ACCEL)
# These recipes start several terminal checks on the same read-only DVD.
# Only the first prerequisite can share a boot within the recipe.
test-doc-callbacks test-boot-graphics test-doc-find test-compiler-parser-warning \
  test-dev-info test-aot-data-heap test-doc-tree test-task-output test-backend \
  test-extern-import-option test-god-input test-god-song: private export CI_TERMINAL_DVD = $<
endif

DISTRO_BOOT_TESTS := test-distro-dvd-boot test-distro-hd-startup $(DOLDOC_HD_TESTS)
.PHONY: test-distro-boot $(DISTRO_BOOT_TESTS)
test-distro-boot: $(DISTRO_BOOT_TESTS)
test-distro-dvd-boot: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --distro-boot "$(QEMU)" $(ISO) $(BUILD)/distro-dvd-boot

test-distro-hd-startup: $(HDD_IMAGE) $(BOOT_TEST)
	$(BOOT_TEST) --distro-hd-startup "$(QEMU)" $< $(BUILD)/distro-hd-boot

$(DOLDOC_HD_TESTS): test-%: $(HDD_IMAGE) $(BOOT_TEST)
	$(BOOT_TEST) --$* "$(QEMU)" $< $(BUILD)/$*

test: $(DISTRO_BOOT_TESTS)

.PHONY: test-distro-tour
test-distro-tour: $(ISO) $(HDD_IMAGE) $(BOOT_TEST)
	$(BOOT_TEST) --distro-tour "$(QEMU)" $(ISO) $(BUILD)/distro-dvd-tour
	$(BOOT_TEST) --distro-hd-tour "$(QEMU)" $(HDD_IMAGE) $(BUILD)/distro-hd-tour

test: test-distro-tour

$(BUILD)/rom-home.img: Linux/Fixtures/ROMHomeOnce.HC $(FAT_TOOL) $(HDD_KERNEL) $(HDD_LOADERS)
	$(FAT_TOOL) $@ boot C $(HDD_LOADERS) $(HDD_KERNEL) --dir Home --file-at Home/Once.HC $<

BOOT_SOURCE_TESTS := test-boot-sources-rom-yes test-boot-sources-rom-no test-boot-sources-null
.PHONY: test-boot-sources test-boot-sources-reference $(BOOT_SOURCE_TESTS)
test-boot-sources: $(BOOT_SOURCE_TESTS)
$(BOOT_SOURCE_TESTS): test-%: $(ISO) $(BUILD)/rom-home.img $(BOOT_TEST)
	$(BOOT_TEST) --$* "$(QEMU)" $(ISO) $(BUILD)/rom-home.img $(BUILD)/boot-sources

test-boot-sources-reference: $(BUILD)/rom-home.img $(BOOT_TEST)
	$(BOOT_TEST) --boot-sources-reference "$(QEMU)" "$(TEMPLEOS_REFERENCE_ISO)" $(BUILD)/rom-home.img $(BUILD)/boot-sources-reference

test: $(BOOT_SOURCE_TESTS)

.PHONY: test-neofetch test-neofetch-reference
test-neofetch: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --neofetch "$(QEMU)" $(ISO) $(BUILD)/neofetch

test-neofetch-reference: $(BOOT_TEST)
	$(BOOT_TEST) --neofetch-reference "$(QEMU)" "$(TEMPLEOS_REFERENCE_ISO)" $(BUILD)/neofetch-reference

test: test-neofetch

.PHONY: test-elijah
test-elijah: $(ISO) $(HDD_IMAGE) $(BOOT_TEST)
	$(BOOT_TEST) --elijah "$(QEMU)" $(ISO) $(BUILD)/elijah
	$(BOOT_TEST) --elijah-hd "$(QEMU)" $(HDD_IMAGE) $(BUILD)/elijah-hd

test: test-elijah

.PHONY: test-supplemental-hymns-hd
test-supplemental-hymns-hd: $(HDD_IMAGE) $(BOOT_TEST)
	$(BOOT_TEST) --supplemental-hymns-hd "$(QEMU)" $(HDD_IMAGE) $(BUILD)/supplemental-hymns-hd

test: test-supplemental-hymns-hd

.PHONY: test-dvd-volume-descriptor
test-dvd-volume-descriptor: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --dvd-volume-descriptor "$(QEMU)" $(ISO) $(BUILD)/dvd-volume-descriptor

test: test-dvd-volume-descriptor

.PHONY: test-dvd-supplementary
test-dvd-supplementary: $(ISO) $(BOOT_TEST) $(FAT_WRITE_DISK)
	$(BOOT_TEST) --dvd-supplementary "$(QEMU)" $(ISO) $(BUILD)/dvd-supplementary $(FAT_WRITE_DISK)

test: test-dvd-supplementary

.PHONY: test-dvd-loader-boundary
test-dvd-loader-boundary: $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(BOOT_TEST)
	$(BOOT_TEST) --dvd-loader-boundary "$(QEMU)" $(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $(BUILD)/dvd-loader-boundary

test: test-dvd-loader-boundary

ISO9660_TEST_ISO := $(BUILD)/iso9660-writer-test.iso
ISO9660_TEST_PROBES := Linux/Fixtures/ISO9660WriterProbe.HC Linux/Fixtures/ISO9660ReadProbe.HC \
	Linux/Fixtures/ISOMaskProbe.HC

$(ISO9660_TEST_ISO): $(KERNEL) $(LOADER) $(ISO_TOOL) $(COMPILER_RESOURCE) \
		$(COMPILER_MODULE) $(ADAM_STARTUP_SOURCES) $(ADAM_STARTUP_DOCS) $(GOD_VOCAB) \
		$(STARTUP_DOC) $(ISO9660_TEST_PROBES) Linux/MakeDistroTests.mk
	$(ISO_TOOL) $(LOADER) $< $@ $(COMPILER_ISO_ARGS) \
		--compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home \
		$(addprefix --file ,$(ISO9660_TEST_PROBES))

.PHONY: test-iso9660-writer
test-iso9660-writer: $(ISO9660_TEST_ISO) $(BOOT_TEST) $(FAT_WRITE_DISK)
	$(BOOT_TEST) --iso9660-writer "$(QEMU)" $< $(BUILD)/iso9660-writer $(FAT_WRITE_DISK)

test: test-iso9660-writer

RAM_BOOT_TEST_ISO := $(BUILD)/ram-boot-test.iso
RAM_BOOT_TEST_KERNEL := $(BUILD)/Linux/KernelRAMTest.BIN.C

$(BUILD)/Linux/BootRAMEntry.asm.o: Linux/BootRAMEntry.asm
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -f elf64 -o $@ $<

$(BUILD)/Linux/KernelRAMTest.elf: $(BUILD)/Linux/BootRAMEntry.asm.o \
		$(subst $(BUILD)/Kernel/KStart16.asm.o,$(BUILD)/Kernel/KStart16Text.asm.o,$(TEST_ASM_OBJ)) \
		$(TEST_CXX_OBJ) Kernel/Kernel.ld $(KERNEL_SOURCE_LISTS) $(BIN_TOOL) Linux/MakeDistroTests.mk
	$(LINK_KERNEL)

$(RAM_BOOT_TEST_KERNEL): $(BUILD)/Linux/KernelRAMTest.elf
	$(BIN_TOOL) --kernel-image $< $@

$(RAM_BOOT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(COMPILER_MODULE) $(COMPILER_RESOURCE) \
		$(STARTUP_DOC) $(RAM_BOOT_TEST_KERNEL) Linux/MakeDistroTests.mk
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) \
		--dir Home --file-at WarmKernel.BIN.C $(RAM_BOOT_TEST_KERNEL)

.PHONY: test-boot-ram test-boot-ram-dvd test-boot-ram-hd
test-boot-ram: test-boot-ram-dvd test-boot-ram-hd

test-boot-ram-dvd: $(RAM_BOOT_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --boot-ram-dvd "$(QEMU)" $< $(BUILD)/boot-ram-dvd

test-boot-ram-hd: $(HDD_TEST_IMAGE) $(BOOT_TEST)
	$(BOOT_TEST) --boot-ram-hd "$(QEMU)" $< $(BUILD)/boot-ram-hd

test: test-boot-ram-dvd test-boot-ram-hd

$(BUILD)/Linux/TestDiskForwarding: Linux/TestDiskForwarding.cpp $(BUILD)/Kernel/BlkDev/DskBlk.o \
		$(BUILD)/Kernel/BlkDev/DskCFile.o \
		$(BUILD)/Kernel/BlkDev/DskBlkDev.o Kernel/KernelB.UHPP $(KERNEL_A_HEADERS) Linux/MakeDistroTests.mk
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -no-pie -Wl,--gc-sections -o $@ $< $(filter %.o,$^)

.PHONY: test-disk-forwarding
test-disk-forwarding: $(BUILD)/Linux/TestDiskForwarding
	$<

.PHONY: time-disk-forwarding
time-disk-forwarding: $(BUILD)/Linux/TestDiskForwarding
	$< --timing

$(BUILD)/Linux/TestFAT32Reads: Linux/TestFAT32Reads.cpp Kernel/BlkDev/FileSysFAT.UHPP \
		Kernel/KernelB.UHPP $(KERNEL_A_HEADERS) Linux/MakeDistroTests.mk
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

.PHONY: test-fat32-reads
test-fat32-reads: $(BUILD)/Linux/TestFAT32Reads $(FAT_DISK)
	$< $(FAT_DISK)

# Each writer copies the fixture to a private disk and reboots that copy.
# Keep the files on the aggregate for TestPlan --inputs.
STORAGE_READ := $(BOOT_TEST) $(FAT_TEST_ISO) $(FAT_DISK) $(FAT_INVALID_DISK) $(ATA_TEST_ISO)
STORAGE_WRITE := $(BOOT_TEST) $(FAT_WRITE_DISK) $(FAT_WRITE_ISO) $(FAT_READONLY_ISO)
STORAGE_FORMAT := $(BOOT_TEST) $(FAT_WRITE_DISK) $(FAT_FORMAT_ISO)
STORAGE_STREAM := $(BOOT_TEST) $(FAT_WRITE_DISK) $(FAT_STREAM_ISO) $(FAT_TREE_ISO)
STORAGE_BOOTS := test-storage-format test-storage-read test-storage-stream test-storage-write

.PHONY: $(STORAGE_BOOTS)
test-boot-storage: $(STORAGE_FORMAT) $(STORAGE_READ) $(STORAGE_STREAM) $(STORAGE_WRITE) \
		$(BUILD)/Linux/TestFAT32Reads test-fat32-reads $(STORAGE_BOOTS)

test-storage-format: $(STORAGE_FORMAT)
	$(BOOT_TEST) --fat32-format "$(QEMU)" $(FAT_FORMAT_ISO) $(FAT_WRITE_DISK)

test-storage-read: $(STORAGE_READ)
	$(BOOT_TEST) --fat32 "$(QEMU)" $(FAT_TEST_ISO) $(FAT_DISK) valid
	$(BOOT_TEST) --fat32 "$(QEMU)" $(FAT_TEST_ISO) $(FAT_INVALID_DISK) invalid
	$(BOOT_TEST) --ata-write "$(QEMU)" $(ATA_TEST_ISO) $(FAT_DISK)

test-storage-stream: $(STORAGE_STREAM)
	$(BOOT_TEST) --fat32-stream "$(QEMU)" $(FAT_STREAM_ISO) $(FAT_WRITE_DISK)
	$(BOOT_TEST) --fat32-tree "$(QEMU)" $(FAT_TREE_ISO) $(FAT_WRITE_DISK)

test-storage-write: $(STORAGE_WRITE)
	$(BOOT_TEST) --fat32-write "$(QEMU)" $(FAT_WRITE_ISO) $(FAT_WRITE_DISK)
	$(BOOT_TEST) --fat32-readonly "$(QEMU)" $(FAT_READONLY_ISO) $(FAT_WRITE_DISK)

$(BUILD)/Linux/TestQemuStart: Linux/TestQemuStart.cpp Linux/TestQemuStart.hpp Linux/MakeDistroTests.mk
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

.PHONY: test-qemu-start
test-qemu-start: $(BUILD)/Linux/TestQemuStart
	$<

test: test-qemu-start

.PHONY: test-menu-diagnostic
test-menu-diagnostic: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --menu-commands "$(QEMU)" $(TEST_ISO) $(BUILD)/menu-commands
	$(BOOT_TEST) --menu-arguments "$(QEMU)" $(TEST_ISO) $(BUILD)/menu-arguments
	$(BOOT_TEST) --menu-diagnostic "$(QEMU)" $(TEST_ISO)

test: test-menu-diagnostic
