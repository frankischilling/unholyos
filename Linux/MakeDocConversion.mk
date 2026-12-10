DOC_TO_TXT_PROBE := Linux/Fixtures/DocToTXTProbe.HC
DOC_TO_TXT_TEST_ISO := $(BUILD)/doc-to-txt-test.iso

$(DOC_TO_TXT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) \
		$(COMPILER_RESOURCE) $(COMPILER_MODULE) $(DOC_TO_TXT_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) \
		--compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(DOC_TO_TXT_PROBE)

.PHONY: test-doc-to-txt
test-doc-to-txt: $(DOC_TO_TXT_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-to-txt "$(QEMU)" $(DOC_TO_TXT_TEST_ISO)

test: test-doc-to-txt
