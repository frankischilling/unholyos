SCREEN_CAST_PROBES := $(addprefix Linux/Fixtures/,ScreenCastVideoProbe.HC \
	ScreenCastClockProbe.HC ScreenCastAudioProbe.HC ScreenCastDiffProbe.HC \
	ScreenCastCalls.HC WallPaperProbe.HC)

$(SCREEN_CAST_VIDEO_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(COMPILER_RESOURCE) \
		$(COMPILER_MODULE) $(ISO_TOOL) $(SCREEN_CAST_PROBES) Linux/MakeScreenCast.mk
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home \
		$(addprefix --file ,$(SCREEN_CAST_PROBES))

.PHONY: test-screencast-video
test-screencast-video: $(SCREEN_CAST_VIDEO_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --screencast-video "$(QEMU)" $(SCREEN_CAST_VIDEO_TEST_ISO)

test: test-screencast-video
