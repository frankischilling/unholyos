# One fresh VM per entry. Use -j1 for timing and -k for a coverage sweep.
CATALOG_DIR ?= $(BUILD)/catalog
CATALOG_SOURCES ?= $(wildcard Demo/Games/*.HC Demo/Graphics/*.HC) \
  Demo/Games/Stadium/Stadium.HC \
  $(addsuffix /Run.HC,$(addprefix Apps/,Titanium KeepAway X-Caliber ToTheFront Span Strut GrModels))
CATALOG_CASES := $(basename $(CATALOG_SOURCES))

.PHONY: catalog catalog-reference
catalog: $(addprefix catalog/,$(CATALOG_CASES))
catalog-reference: $(addprefix catalog-reference/,$(CATALOG_CASES))

.PHONY: $(addprefix catalog/,$(CATALOG_CASES)) $(addprefix catalog-reference/,$(CATALOG_CASES))
$(addprefix catalog/,$(CATALOG_CASES)): catalog/%: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --catalog "$(QEMU)" "$<" "$(CATALOG_DIR)/unholy/$*" "$*.HC"

$(addprefix catalog-reference/,$(CATALOG_CASES)): catalog-reference/%: $(BOOT_TEST)
	$(BOOT_TEST) --catalog-reference "$(QEMU)" "$(TEMPLEOS_REFERENCE_ISO)" "$(CATALOG_DIR)/stock/$*" "$*.HC"

$(BUILD)/Linux/CatalogReport: Linux/CatalogReport.cpp
	mkdir -p $(@D)
	$(HOSTCXX) -std=c++20 -O2 -Wall -Wextra -Werror -o $@ $<

.PHONY: catalog-report
catalog-report: $(BUILD)/Linux/CatalogReport
	$< "$(CATALOG_DIR)" $(CATALOG_SOURCES)

VMWARE_CATALOG := $(BUILD)/Linux/VMwareCatalog
$(VMWARE_CATALOG): Linux/VMwareCatalog.cpp Linux/BootMedia.hpp Linux/VMwareProbe.hpp Linux/VMwareOnce.hpp Linux/CatalogInput.hpp Linux/CatalogFrames.hpp \
                   Kernel/Compress.UHPP $(HOST_COMPRESS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $< $(HOST_COMPRESS)

.PHONY: vmware-catalog vmware-catalog-reference vmware-catalog-report
vmware-catalog: $(addprefix vmware-catalog/,$(CATALOG_CASES))
vmware-catalog-reference: $(addprefix vmware-catalog-reference/,$(CATALOG_CASES))
vmware-catalog-report: $(BUILD)/Linux/CatalogReport
	$< --vmware "$(VMWARE_DIR)/catalog" $(CATALOG_SOURCES)

# One private DVD and one Workstation guest per entry. Stop only the VM
# started on this invocation, including when its sample fails.
define run_vmware_catalog
	$(VMWARE_CATALOG) $(1) "$*.HC" "$(VMWARE_DIR)/catalog/$(2)/$*" "$(3)"
	$(VMWARE_TOOL) $(VMWARE_MACHINE_ARGS) $(1) "$(VMWARE_DIR)/catalog/$(2)/$*/case.iso" \
	  "$(VMWARE_DIR)/catalog/$(2)/$*/Guest" "" "$(VMWARE_DVD_IDE)"
	vmx="$(call vmx_path,catalog/$(2)/$*/Guest)"; \
	  "$(VMRUN)" -T ws start "$$vmx" nogui || exit 1; \
	  result=0; $(VMWARE_CATALOG) collect "$*.HC" "$(VMWARE_DIR)/catalog/$(2)/$*" || result=$$?; \
	  "$(VMRUN)" -T ws stop "$$vmx" hard || exit 1; exit $$result
endef

.PHONY: $(addprefix vmware-catalog/,$(CATALOG_CASES)) $(addprefix vmware-catalog-reference/,$(CATALOG_CASES))
$(addprefix vmware-catalog/,$(CATALOG_CASES)): vmware-catalog/%: $(VMWARE_CATALOG) $(VMWARE_TOOL) $(RUN_ISO)
	$(call run_vmware_catalog,dvd,unholy,$(RUN_ISO))
$(addprefix vmware-catalog-reference/,$(CATALOG_CASES)): vmware-catalog-reference/%: $(VMWARE_CATALOG) $(VMWARE_TOOL)
	$(call run_vmware_catalog,stock,stock,$(TEMPLEOS_REFERENCE_ISO))

# Hosted jobs boot the private DVD and fetch the same saved guest frames
# through QMP. They do not need Workstation or the stock DVD.
$(BUILD)/vmware-catalog.iso: $(VMWARE_CATALOG) $(ISO) Linux/Fixtures/VMwareCatalog.HC
	CATALOG_SECONDS=1 $< media Demo/Graphics/WallPaperCtrl.HC "$@" "$(ISO)"

.PHONY: test-vmware-catalog-media
test-vmware-catalog-media: $(BUILD)/vmware-catalog.iso $(BOOT_TEST) $(BUILD)/Linux/CatalogReport
	$(BOOT_TEST) --vmware-catalog "$(QEMU)" "$<" "$(BUILD)/vmware-catalog-ctrl"

test: test-vmware-catalog-media

$(BUILD)/Linux/TestColorPlanes: Linux/TestColorPlanes.cpp $(BUILD)/Adam/Gr/GrAsm.asm.o
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -no-pie -o $@ $^

.PHONY: test-color-planes
test-color-planes: $(BUILD)/Linux/TestColorPlanes
	$<
