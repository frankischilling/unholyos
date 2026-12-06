test-class-records: $(CLASS_RECORDS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --class-records "$(QEMU)" $(CLASS_RECORDS_TEST_ISO)
	$(BOOT_TEST) --class-returns "$(QEMU)" $(CLASS_RECORDS_TEST_ISO)

.PHONY: test-bit-field
$(BIT_FIELD_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(BIT_FIELD_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(BIT_FIELD_PROBE)

test-bit-field: $(BIT_FIELD_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --bit-field "$(QEMU)" $(BIT_FIELD_TEST_ISO)

test: test-bit-field

test-function-records: $(FUNCTION_RECORDS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --function-records "$(QEMU)" $(FUNCTION_RECORDS_TEST_ISO)
	$(BOOT_TEST) --function-records-layout "$(QEMU)" $(FUNCTION_RECORDS_TEST_ISO)
	$(BOOT_TEST) --array-cast "$(QEMU)" $(FUNCTION_RECORDS_TEST_ISO)
	$(BOOT_TEST) --mixed-chain "$(QEMU)" $(FUNCTION_RECORDS_TEST_ISO)
	$(BOOT_TEST) --lex-expression "$(QEMU)" $(FUNCTION_RECORDS_TEST_ISO)
	$(BOOT_TEST) --lex-save-points "$(QEMU)" $(FUNCTION_RECORDS_TEST_ISO)
	$(BOOT_TEST) --source-directives "$(QEMU)" $(FUNCTION_RECORDS_TEST_ISO)
	$(BOOT_TEST) --fixed-array-init "$(QEMU)" $(FUNCTION_RECORDS_TEST_ISO)

.PHONY: test-top-statements
test-top-statements: $(FUNCTION_RECORDS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --top-statements "$(QEMU)" $(FUNCTION_RECORDS_TEST_ISO)

test: test-function-records test-top-statements
