include Linux/SupplementalFiles.mk

SUPPLEMENTAL_ROOT := Home/Supplemental
SUPPLEMENTAL_FILES := $(addprefix $(SUPPLEMENTAL_ROOT)/,$(SUPPLEMENTAL_RAW) $(SUPPLEMENTAL_COMPRESSED))
SUPPLEMENTAL_SOURCE_ARGS := $(foreach path,$(SUPPLEMENTAL_RAW),--file-at $(path) $(SUPPLEMENTAL_ROOT)/$(path)) \
	$(foreach path,$(SUPPLEMENTAL_COMPRESSED),--compress-at $(path).Z $(SUPPLEMENTAL_ROOT)/$(path))
SupplementalDest = Home/$(if $(filter Sup1%,$(1)),Sup1,$(if $(filter Sup2%,$(1)),Sup2,Sup3))/$(1)
SUPPLEMENTAL_ARGS := $(foreach path,$(SUPPLEMENTAL_RAW),--file-at $(call SupplementalDest,$(path)) $(SUPPLEMENTAL_ROOT)/$(path)) \
	$(foreach path,$(SUPPLEMENTAL_COMPRESSED),--compress-at $(call SupplementalDest,$(path)).Z $(SUPPLEMENTAL_ROOT)/$(path))
# The original programs use ~/Sup1, ~/Sup2 and ~/Sup3. Also install the
# complete collection under Home/Supplemental as requested for UnholyOS.
SUPPLEMENTAL_ARGS += $(foreach path,$(SUPPLEMENTAL_RAW),--file-at $(SUPPLEMENTAL_ROOT)/$(path) $(SUPPLEMENTAL_ROOT)/$(path)) \
	$(foreach path,$(SUPPLEMENTAL_COMPRESSED),--compress-at $(SUPPLEMENTAL_ROOT)/$(path).Z $(SUPPLEMENTAL_ROOT)/$(path))

.PHONY: test-supplemental-originals
test-supplemental-originals: $(SUPPLEMENTAL_TOOL)
	$(SUPPLEMENTAL_TOOL) verify-originals "$(UNHOLYOS_SUPPLEMENTAL_MEDIA)" $(SUPPLEMENTAL_SOURCE_ARGS)

.PHONY: test-program-originals
test-program-originals: $(ISO) $(SUPPLEMENTAL_TOOL)
	$(SUPPLEMENTAL_TOOL) verify-programs $(ISO) "$(TEMPLEOS_REFERENCE_DIR)" "$(TEMPLEOS_REFERENCE_ISO)"

NM ?= nm
REFERENCE_CODE := $(BUILD)/Kernel/Kernel.elf $(BUILD)/Kernel/KCfg.o $(COMPILER_OBJECT)

.PHONY: test-reference-routines
test-reference-routines: $(REFERENCE_CODE_TOOL) $(DOC_LINK_SYMBOLS) $(REFERENCE_CODE)
	LC_ALL=C $(NM) -C --defined-only $(REFERENCE_CODE) > $(HOST_BOOT)/ReferenceCode.nm
	$(REFERENCE_CODE_TOOL) "$(TEMPLEOS_REFERENCE_DIR)" $(DOC_LINK_SYMBOLS) $(HOST_BOOT)/ReferenceCode.nm

.PHONY: test-reference-files
test-reference-files: $(ISO) $(SUPPLEMENTAL_TOOL) test-reference-routines
	$(SUPPLEMENTAL_TOOL) verify-reference $(ISO) "$(TEMPLEOS_REFERENCE_DIR)" "$(TEMPLEOS_REFERENCE_ISO)"

.PHONY: test-supplemental-media
test-supplemental-media: $(ISO) $(HDD_IMAGE) $(SUPPLEMENTAL_TOOL)
	$(SUPPLEMENTAL_TOOL) verify-hd $(ISO) $(HDD_IMAGE) $(HDD_KERNEL) $(HDD_KERNEL_MAP)
	$(SUPPLEMENTAL_TOOL) verify-iso $(ISO) $(SUPPLEMENTAL_ARGS)
	$(SUPPLEMENTAL_TOOL) verify-fat $(HDD_IMAGE) 0 $(SUPPLEMENTAL_ARGS)

.PHONY: test-supplemental-install
test-supplemental-install: $(ISO) $(FAT_TOOL) $(BOOT_TEST) $(SUPPLEMENTAL_TOOL)
	mkdir -p $(BUILD)/supplemental-install
	$(FAT_TOOL) $(BUILD)/supplemental-install/owned.img install-target
	$(BOOT_TEST) --supplemental-install "$(QEMU)" $(ISO) $(BUILD)/supplemental-install
	$(SUPPLEMENTAL_TOOL) verify-copy $(ISO) $(BUILD)/supplemental-install/owned.img
	$(SUPPLEMENTAL_TOOL) verify-fat $(BUILD)/supplemental-install/owned.img 0 $(SUPPLEMENTAL_ARGS)

test: test-supplemental-media test-supplemental-install
