# Keep the complete disc available for a single-session comparison.
$(STORAGE_SERVICES_TEST_ISO): private STORAGE_INPUTS := $(STORAGE_TOOL_PROBES) $(STORAGE_IO_PROBES)
$(STORAGE_SERVICES_TEST_ISO): $(STORAGE_TOOL_PROBES) $(STORAGE_IO_PROBES)
$(STORAGE_IO_TEST_ISO): private STORAGE_INPUTS := $(STORAGE_IO_PROBES)
$(STORAGE_IO_TEST_ISO): $(STORAGE_IO_PROBES)
$(STORAGE_TOOLS_TEST_ISO): private STORAGE_INPUTS := $(STORAGE_TOOL_PROBES)
$(STORAGE_TOOLS_TEST_ISO): $(STORAGE_TOOL_PROBES)
$(STORAGE_FILES_TEST_ISO): private STORAGE_INPUTS := $(STORAGE_FILE_PROBES)
$(STORAGE_FILES_TEST_ISO): $(STORAGE_FILE_PROBES)
$(STORAGE_ISO_TEST_ISO): private STORAGE_INPUTS := $(STORAGE_ISO_PROBES)
$(STORAGE_ISO_TEST_ISO): $(STORAGE_ISO_PROBES)
$(TREE_ERRORS_TEST_ISO): private STORAGE_INPUTS := $(TREE_ERROR_PROBES)
$(TREE_ERRORS_TEST_ISO): $(TREE_ERROR_PROBES)

STORAGE_ODE_MEDIA := $(STORAGE_SERVICES_TEST_ISO) $(STORAGE_TOOLS_TEST_ISO) $(STORAGE_FILES_TEST_ISO)
$(STORAGE_ODE_MEDIA): $(ODE_TEMPLATE)
$(STORAGE_ODE_MEDIA): private ODE_ARGS := --file-at $(ODE_TEMPLATE) $(ODE_TEMPLATE)
$(STORAGE_ODE_MEDIA) $(STORAGE_IO_TEST_ISO) $(STORAGE_ISO_TEST_ISO) $(TREE_ERRORS_TEST_ISO): \
		$(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) $(COMPILER_MODULE) \
		Linux/MakeStorageTests.mk Linux/StorageFixtures.mk
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) \
		--dir Home $(addprefix --file ,$(STORAGE_INPUTS)) $(ODE_ARGS) $(KCFG_TEST_ARGS)

.PHONY: test-storage-services test-storage-io test-storage-tools test-tree-errors
.PHONY: test-storage-files test-storage-iso
test-storage-services: test-storage-io test-storage-tools
test-storage-tools: test-storage-files test-storage-iso

test-storage-io: $(STORAGE_IO_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --storage-io "$(QEMU)" $<

test-storage-files: $(STORAGE_FILES_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --storage-files "$(QEMU)" $<

test-storage-iso: $(STORAGE_ISO_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --storage-iso "$(QEMU)" $<

test-tree-errors: $(TREE_ERRORS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --tree-errors "$(QEMU)" $<

.PHONY: test-disk-cache test-disk-cache-single test-disk-cache-smp
test-disk-cache: test-disk-cache-single test-disk-cache-smp

test-disk-cache-single: $(DISK_CACHE_TEST_ISO) $(BOOT_TEST) $(BUILD)/Linux/TestDiskForwarding
	$(BUILD)/Linux/TestDiskForwarding
	$(BOOT_TEST) --disk-cache "$(QEMU)" $<

test-disk-cache-smp: $(DISK_CACHE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --disk-cache-smp "$(QEMU)" $<
