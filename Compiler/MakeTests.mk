test-class-records: $(CLASS_RECORDS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --class-records "$(QEMU)" $(CLASS_RECORDS_TEST_ISO)
	$(BOOT_TEST) --class-returns "$(QEMU)" $(CLASS_RECORDS_TEST_ISO)

.PHONY: test-bit-field
$(BIT_FIELD_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(BIT_FIELD_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(BIT_FIELD_PROBE)

test-bit-field: $(BIT_FIELD_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --bit-field "$(QEMU)" $(BIT_FIELD_TEST_ISO)

test: test-bit-field

FUNCTION_RECORDS_TESTS := test-function-records-layout test-array-cast test-mixed-chain \
	test-compiler-init test-launch-path test-prompt-path test-stream-context test-asm-context \
	test-lex-expression test-lex-save-points test-source-directives test-fixed-array-init test-size-offset test-lex-literal test-zero-width test-unary-types test-computed-scalar-deref
.PHONY: test-function-records-source $(FUNCTION_RECORDS_TESTS)
test-function-records: test-function-records-source $(FUNCTION_RECORDS_TESTS)

test-function-records-source: $(FUNCTION_RECORDS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --function-records "$(QEMU)" $<

# Only the source test needs the full ProbeRecords.LST run before the prompt.
COMPILER_TERMINAL_FILES := $(FUNCTION_RECORD_LAYOUT_PROBE) $(ARRAY_CAST_PROBE) \
	Linux/Fixtures/CompilerInitProbe.HC Linux/Fixtures/CompilerInitModuleProbe.HC \
	$(MIXED_CHAIN_PROBE) $(TOP_STMT_PROBE) $(COMPILER_TERMINAL_EXTRA)
$(COMPILER_TERMINAL_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) \
		$(COMPILER_MODULE) $(COMPILER_TERMINAL_FILES) Compiler/MakeTests.mk
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) \
		--dir Home $(addprefix --file ,$(COMPILER_TERMINAL_FILES))

$(FUNCTION_RECORDS_TESTS): test-%: $(COMPILER_TERMINAL_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --$* "$(QEMU)" $<

.PHONY: test-top-statements
test-top-statements: $(COMPILER_TERMINAL_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --top-statements "$(QEMU)" $<

test: test-function-records-source $(FUNCTION_RECORDS_TESTS) test-top-statements
