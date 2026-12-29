# Keep the complete disc available for a single-session comparison.
$(STORAGE_SERVICES_TEST_ISO): private STORAGE_INPUTS := $(STORAGE_TOOL_PROBES) $(STORAGE_IO_PROBES)
$(STORAGE_SERVICES_TEST_ISO): $(STORAGE_TOOL_PROBES) $(STORAGE_IO_PROBES)
$(STORAGE_IO_TEST_ISO): private STORAGE_INPUTS := $(STORAGE_IO_PROBES)
$(STORAGE_IO_TEST_ISO): $(STORAGE_IO_PROBES)
$(STORAGE_TOOLS_TEST_ISO): private STORAGE_INPUTS := $(STORAGE_TOOL_PROBES)
$(STORAGE_TOOLS_TEST_ISO): $(STORAGE_TOOL_PROBES)
$(TREE_ERRORS_TEST_ISO): private STORAGE_INPUTS := $(TREE_ERROR_PROBES)
$(TREE_ERRORS_TEST_ISO): $(TREE_ERROR_PROBES)

$(STORAGE_SERVICES_TEST_ISO) $(STORAGE_TOOLS_TEST_ISO): $(ODE_TEMPLATE)
$(STORAGE_SERVICES_TEST_ISO) $(STORAGE_TOOLS_TEST_ISO): private ODE_ARGS := --file-at $(ODE_TEMPLATE) $(ODE_TEMPLATE)
$(STORAGE_SERVICES_TEST_ISO) $(STORAGE_IO_TEST_ISO) $(STORAGE_TOOLS_TEST_ISO) $(TREE_ERRORS_TEST_ISO): \
		$(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) $(COMPILER_MODULE) \
		Linux/MakeStorageTests.mk Linux/StorageFixtures.mk
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) \
		--dir Home $(addprefix --file ,$(STORAGE_INPUTS)) $(ODE_ARGS) $(KCFG_TEST_ARGS)

.PHONY: test-storage-services test-storage-io test-storage-tools test-tree-errors
test-storage-services: test-storage-io test-storage-tools

test-storage-io: $(STORAGE_IO_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --storage-io "$(QEMU)" $<

test-storage-tools: $(STORAGE_TOOLS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --storage-tools "$(QEMU)" $<

test-tree-errors: $(TREE_ERRORS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --tree-errors "$(QEMU)" $<
