.PHONY: test-digital-logic
test-digital-logic: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --digital-logic "$(QEMU)" $(ISO) $(BUILD)/digital-logic

DISTRO_APP_TESTS := test-raindrops test-mass-spring test-window-zbuf test-gr-models test-pan-text test-palette-demo test-grid-demo test-lines-demo test-raw-graphics-demos test-shadow-demo test-char-animation
DISTRO_APP_TESTS += test-sprite-plot-3d test-sprite-raw test-speedline-demo test-wait-cursor test-font-editor test-zoom-planes test-text-foreground
DISTRO_APP_TESTS += test-pick-demo test-pick-3d test-light-table test-low-pass-filter test-bounce test-scroll-bars test-rotate-tank
DISTRO_APP_TESTS += test-net-of-dots test-budget test-psalmody test-window-grab test-ring3-demo test-stack-grow-demo
DISTRO_APP_TESTS += test-wallpaper-fish test-slider-demo test-drive-reports
.PHONY: $(DISTRO_APP_TESTS)
$(DISTRO_APP_TESTS): test-%: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --$* "$(QEMU)" $(ISO) $(BUILD)/$*

test: test-digital-logic $(DISTRO_APP_TESTS)

.PHONY: test-transform-demo
test-transform-demo: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --transform-demo "$(QEMU)" $(ISO) $(BUILD)/transform-1 1
	$(BOOT_TEST) --transform-demo "$(QEMU)" $(ISO) $(BUILD)/transform-4 4

test: test-transform-demo

.PHONY: test-distro-boot
test-distro-boot: $(ISO) $(HDD_IMAGE) $(BOOT_TEST)
	$(BOOT_TEST) --distro-boot "$(QEMU)" $(ISO) $(BUILD)/distro-dvd-boot
	$(BOOT_TEST) --distro-hd-boot "$(QEMU)" $(HDD_IMAGE) $(BUILD)/distro-hd-boot

test: test-distro-boot
