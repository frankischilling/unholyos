include Linux/SupplementalFiles.mk

SUPPLEMENTAL_ROOT := Home/Supplemental
SUPPLEMENTAL_FILES := $(addprefix $(SUPPLEMENTAL_ROOT)/,$(SUPPLEMENTAL_RAW) $(SUPPLEMENTAL_COMPRESSED))
SupplementalDest = Home/$(if $(filter Sup1%,$(1)),Sup1,$(if $(filter Sup2%,$(1)),Sup2,Sup3))/$(1)
SUPPLEMENTAL_ARGS := $(foreach path,$(SUPPLEMENTAL_RAW),--file-at $(call SupplementalDest,$(path)) $(SUPPLEMENTAL_ROOT)/$(path)) \
	$(foreach path,$(SUPPLEMENTAL_COMPRESSED),--compress-at $(call SupplementalDest,$(path)).Z $(SUPPLEMENTAL_ROOT)/$(path))
# The original programs use ~/Sup1, ~/Sup2 and ~/Sup3. Also install the
# complete collection under Home/Supplemental as requested for UnholyOS.
SUPPLEMENTAL_ARGS += $(foreach path,$(SUPPLEMENTAL_RAW),--file-at $(SUPPLEMENTAL_ROOT)/$(path) $(SUPPLEMENTAL_ROOT)/$(path)) \
	$(foreach path,$(SUPPLEMENTAL_COMPRESSED),--compress-at $(SUPPLEMENTAL_ROOT)/$(path).Z $(SUPPLEMENTAL_ROOT)/$(path))

SUPPLEMENTAL_TOOL := $(BUILD)/Linux/Bootstrap/SupplementalMedia
$(SUPPLEMENTAL_TOOL): Linux/Bootstrap/SupplementalMedia.cpp Linux/BootMedia.hpp Kernel/Compress.UCPP Kernel/Compress.UHPP
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ -x c++ Linux/Bootstrap/SupplementalMedia.cpp Kernel/Compress.UCPP

.PHONY: test-supplemental-media
test-supplemental-media: $(ISO) $(HDD_IMAGE) $(SUPPLEMENTAL_TOOL)
	$(SUPPLEMENTAL_TOOL) verify-hd $(ISO) $(HDD_IMAGE) $(HDD_KERNEL) $(HDD_KERNEL_MAP)
	$(SUPPLEMENTAL_TOOL) verify-iso $(ISO) $(SUPPLEMENTAL_ARGS)
	$(SUPPLEMENTAL_TOOL) verify-fat $(HDD_IMAGE) 0 $(SUPPLEMENTAL_ARGS)

.PHONY: test-supplemental-install
test-supplemental-install: $(ISO) $(FAT_WRITE_DISK) $(BOOT_TEST) $(SUPPLEMENTAL_TOOL)
	mkdir -p $(BUILD)/supplemental-install
	cp $(FAT_WRITE_DISK) $(BUILD)/supplemental-install/owned.img
	$(BOOT_TEST) --supplemental-install "$(QEMU)" $(ISO) $(BUILD)/supplemental-install
	$(SUPPLEMENTAL_TOOL) verify-copy $(ISO) $(BUILD)/supplemental-install/owned.img
	$(SUPPLEMENTAL_TOOL) verify-fat $(BUILD)/supplemental-install/owned.img 0 $(SUPPLEMENTAL_ARGS)

test: test-supplemental-media test-supplemental-install
