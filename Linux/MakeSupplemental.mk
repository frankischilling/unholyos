include Linux/SupplementalFiles.mk

SUPPLEMENTAL_FILES := $(SUPPLEMENTAL_RAW) $(SUPPLEMENTAL_COMPRESSED)
SupplementalDest = Home/$(if $(filter Sup1%,$(1)),Sup1,$(if $(filter Sup2%,$(1)),Sup2,Sup3))/$(1)
SUPPLEMENTAL_ARGS := $(foreach path,$(SUPPLEMENTAL_RAW),--file-at $(call SupplementalDest,$(path)) $(path)) \
	$(foreach path,$(SUPPLEMENTAL_COMPRESSED),--compress-at $(call SupplementalDest,$(path)).Z $(path))

SUPPLEMENTAL_TOOL := $(BUILD)/Linux/SupplementalMedia
$(SUPPLEMENTAL_TOOL): Linux/SupplementalMedia.cpp Linux/BootMedia.hpp Kernel/Compress.cpp Kernel/Compress.hpp
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ Linux/SupplementalMedia.cpp Kernel/Compress.cpp

.PHONY: test-supplemental-media
test-supplemental-media: $(ISO) $(HDD_IMAGE) $(SUPPLEMENTAL_TOOL)
	$(SUPPLEMENTAL_TOOL) verify-iso $(ISO) $(SUPPLEMENTAL_ARGS)
	$(SUPPLEMENTAL_TOOL) verify-fat $(HDD_IMAGE) 0 $(SUPPLEMENTAL_ARGS)

.PHONY: test-supplemental-install
test-supplemental-install: $(ISO) $(FAT_WRITE_DISK) $(BOOT_TEST) $(SUPPLEMENTAL_TOOL)
	mkdir -p $(BUILD)/supplemental-install
	cp $(FAT_WRITE_DISK) $(BUILD)/supplemental-install/owned.img
	$(BOOT_TEST) --supplemental-install "$(QEMU)" $(ISO) $(BUILD)/supplemental-install
	$(SUPPLEMENTAL_TOOL) verify-fat $(BUILD)/supplemental-install/owned.img 0 $(SUPPLEMENTAL_ARGS)

test: test-supplemental-media test-supplemental-install
